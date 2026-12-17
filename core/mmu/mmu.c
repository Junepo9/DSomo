#include "mmu/mmu.h"

#include <string.h>

#define MMU_MAIN_ID    UINT32_C(0x41059461)
#define MMU_CACHE_TYPE UINT32_C(0x0F0D2112)
#define MMU_TCM_STATUS UINT32_C(0x00140180)

static void mmu_decode_tcm(nds_mmu_t *mmu)
{
    const uint32_t d = mmu->tcm_reg[0];
    const uint32_t i = mmu->tcm_reg[1];
    const uint32_t dn = (d >> 1) & 15u;
    const uint32_t in = (i >> 1) & 15u;

    mmu->dtcm_base = d & 0xFFFFF000u;
    mmu->dtcm_size = dn == 0u ? 0u : (512u << dn);
    if (mmu->dtcm_size > (16u * 1024u)) {
        mmu->dtcm_size = 16u * 1024u;
    }
    mmu->itcm_size = in == 0u ? (32u * 1024u) : (512u << in);
    if (mmu->itcm_size > (32u * 1024u)) {
        mmu->itcm_size = 32u * 1024u;
    }
}

void nds_mmu_reset(nds_mmu_t *mmu)
{
    if (mmu == NULL) {
        return;
    }
    memset(mmu, 0, sizeof(*mmu));
    mmu->cp15[0] = MMU_MAIN_ID;
    mmu->cp15[1] = 0x0005007Du;
    mmu->enabled = 1u;
    mmu->tcm_reg[0] = UINT32_C(0x027C0000) | (5u << 1); /* 16 KB DTCM */
    mmu->tcm_reg[1] = (6u << 1);                       /* 32 KB ITCM */
    mmu_decode_tcm(mmu);
}

uint32_t nds_mmu_cp15_read(const nds_mmu_t *mmu, unsigned op1,
                           unsigned crn, unsigned crm, unsigned op2)
{
    if (mmu == NULL) {
        return 0u;
    }
    (void)crm;
    switch (crn) {
    case 0u:
        if (op2 == 0u) {
            return MMU_MAIN_ID;
        }
        if (op2 == 1u) {
            return MMU_CACHE_TYPE;
        }
        if (op2 == 2u) {
            return MMU_TCM_STATUS;
        }
        return 0u;
    case 1u:
        return mmu->cp15[1];
    case 2u:
    case 3u:
    case 5u:
    case 6u:
    case 13u:
        return mmu->cp15[crn];
    case 9u:
        if (crm == 1u && (op2 == 0u || op2 == 1u)) {
            return mmu->tcm_reg[op2];
        }
        return 0u;
    default:
        (void)op1;
        return mmu->cp15[crn & 15u];
    }
}

void nds_mmu_cp15_write(nds_mmu_t *mmu, unsigned op1, unsigned crn,
                        unsigned crm, unsigned op2, uint32_t value)
{
    if (mmu == NULL) {
        return;
    }
    (void)op1;
    switch (crn) {
    case 1u:
        mmu->cp15[1] = value;
        mmu->enabled = (value & 1u) != 0u ? 1u : 0u;
        break;
    case 2u:
        /* Translation table base is aligned to 16 KB. */
        mmu->cp15[2] = value & UINT32_C(0xFFFFC000);
        break;
    case 3u:
        mmu->cp15[3] = value;
        break;
    case 5u:
        mmu->cp15[5] = value & 0xFu;
        break;
    case 6u:
        /* Fault address is read-only on hardware; keep the last value. */
        break;
    case 13u:
        mmu->cp15[13] = value;
        break;
    case 7u:
    case 8u:
        break; /* cache/write-buffer maintenance: no cached state */
    case 9u:
        if (crm == 1u && (op2 == 0u || op2 == 1u)) {
            mmu->tcm_reg[op2] = value;
            mmu_decode_tcm(mmu);
        }
        break;
    default:
        mmu->cp15[crn & 15u] = value;
        break;
    }
}
