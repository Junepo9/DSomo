#include "mmu/mmu.h"

#include "bus/bus.h"
#include "nds/nds.h"

/* ARM946E-S fault status values (DFSR/IFSR status field). */
#define FAULT_SECTION_TRANSLATION 0x5u
#define FAULT_PAGE_TRANSLATION    0x7u
#define FAULT_SECTION_DOMAIN      0x9u
#define FAULT_PAGE_DOMAIN         0xBu
#define FAULT_SECTION_PERMISSION  0xDu
#define FAULT_PAGE_PERMISSION     0xFu

static void mmu_fault(nds_mmu_t *mmu, uint32_t va, uint32_t status)
{
    mmu->cp15[5] = status & 0xFu;
    mmu->cp15[6] = va;
}

static int ap_allows(unsigned ap, unsigned access)
{
    const int user = (access & NDS_MMU_USER) != 0u;
    const int write = (access & NDS_MMU_WRITE) != 0u;

    switch (ap & 3u) {
    case 0u:
        return 0;
    case 1u:
        return user == 0;
    case 2u:
        return !(user != 0 && write != 0);
    default:
        return 1;
    }
}

static int domain_allows(const nds_mmu_t *mmu, unsigned domain,
                         unsigned ap, unsigned access)
{
    const unsigned c = (mmu->cp15[3] >> (domain * 2u)) & 3u;

    if (c == 0u) {
        return 0; /* domain: no access */
    }
    if (c == 3u) {
        return 1; /* domain: manager, AP ignored */
    }
    if (c == 1u) {
        return ap_allows(ap, access);
    }
    return 0; /* reserved encoding */
}

static int translate_section(nds_mmu_t *mmu, uint32_t desc, uint32_t va,
                             unsigned access, uint32_t *pa)
{
    const unsigned domain = (desc >> 5) & 15u;
    const unsigned ap = (desc >> 10) & 3u;
    uint32_t physical;

    if ((desc & (UINT32_C(1) << 18)) != 0u) {
        physical = (desc & UINT32_C(0xFF000000)) | (va & UINT32_C(0x00FFFFFF));
    } else {
        physical = (desc & UINT32_C(0xFFF00000)) | (va & UINT32_C(0x000FFFFF));
    }
    if ((mmu->cp15[3] >> (domain * 2u) & 3u) == 0u) {
        mmu_fault(mmu, va, FAULT_SECTION_DOMAIN);
        return 0;
    }
    if (domain_allows(mmu, domain, ap, access) == 0) {
        mmu_fault(mmu, va, FAULT_SECTION_PERMISSION);
        return 0;
    }
    *pa = physical;
    return 1;
}

static int translate_coarse(nds_t *nds, uint32_t desc, uint32_t va,
                            unsigned access, uint32_t *pa)
{
    nds_mmu_t *mmu = &nds->arm9.mmu;
    const unsigned domain = (desc >> 5) & 15u;
    const uint32_t table = desc & UINT32_C(0xFFFFFC00);
    const uint32_t entry =
        nds_bus_phys_read32(nds, 1, table + (((va >> 12) & 0xFFu) * 4u));
    unsigned ap;
    uint32_t physical;

    if ((mmu->cp15[3] >> (domain * 2u) & 3u) == 0u) {
        mmu_fault(mmu, va, FAULT_PAGE_DOMAIN);
        return 0;
    }
    switch (entry & 3u) {
    case 1u: /* 64 KB large page */
        physical = (entry & UINT32_C(0xFFFF0000)) | (va & UINT32_C(0xFFFF));
        ap = (entry >> 10) & 3u;
        break;
    case 2u: /* 4 KB small page */
        physical = (entry & UINT32_C(0xFFFFF000)) | (va & UINT32_C(0xFFF));
        ap = (entry >> 10) & 3u;
        break;
    case 3u: /* 1 KB tiny page (ARMv5) */
        physical = (entry & UINT32_C(0xFFFFFC00)) | (va & UINT32_C(0x3FF));
        ap = (entry >> 10) & 3u;
        break;
    default:
        mmu_fault(mmu, va, FAULT_PAGE_TRANSLATION);
        return 0;
    }
    if (domain_allows(mmu, domain, ap, access) == 0) {
        mmu_fault(mmu, va, FAULT_PAGE_PERMISSION);
        return 0;
    }
    *pa = physical;
    return 1;
}

static int translate_fine(nds_t *nds, uint32_t desc, uint32_t va,
                          unsigned access, uint32_t *pa)
{
    nds_mmu_t *mmu = &nds->arm9.mmu;
    const unsigned domain = (desc >> 5) & 15u;
    const uint32_t table = desc & UINT32_C(0xFFFFFC00);
    const uint32_t entry =
        nds_bus_phys_read32(nds, 1, table + (((va >> 10) & 0x3FFu) * 4u));
    const unsigned type = entry & 3u;
    const unsigned ap =
        type == 1u ? ((entry >> 8) & 3u) : ((entry >> 10) & 3u);

    if ((mmu->cp15[3] >> (domain * 2u) & 3u) == 0u) {
        mmu_fault(mmu, va, FAULT_PAGE_DOMAIN);
        return 0;
    }
    if (type == 0u) {
        mmu_fault(mmu, va, FAULT_PAGE_TRANSLATION);
        return 0;
    }
    if (domain_allows(mmu, domain, ap, access) == 0) {
        mmu_fault(mmu, va, FAULT_PAGE_PERMISSION);
        return 0;
    }
    *pa = (entry & UINT32_C(0xFFFFFC00)) | (va & UINT32_C(0x3FF));
    return 1;
}

int nds_mmu_translation_active(const nds_mmu_t *mmu)
{
    if (mmu == NULL) {
        return 0;
    }
    return (mmu->cp15[1] & 1u) != 0u &&
           (mmu->cp15[2] & UINT32_C(0xFFFFC000)) != 0u;
}

int nds_mmu_translate(nds_t *nds, uint32_t va, unsigned access, uint32_t *pa)
{
    nds_mmu_t *mmu;
    uint32_t desc;

    if (nds == NULL || pa == NULL) {
        return 0;
    }
    mmu = &nds->arm9.mmu;
    if (nds_mmu_translation_active(mmu) == 0) {
        *pa = va;
        return 1;
    }
    desc = nds_bus_phys_read32(
        nds, 1, (mmu->cp15[2] & UINT32_C(0xFFFFC000)) +
                    (((va >> 20) & 0xFFFu) * 4u));
    switch (desc & 3u) {
    case 2u:
        return translate_section(mmu, desc, va, access, pa);
    case 1u:
        return translate_coarse(nds, desc, va, access, pa);
    case 3u:
        return translate_fine(nds, desc, va, access, pa);
    default:
        mmu_fault(mmu, va, FAULT_SECTION_TRANSLATION);
        return 0;
    }
}
