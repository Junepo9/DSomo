#ifndef DSOMO_MMU_H
#define DSOMO_MMU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/*
 * CP15 / protection-unit and TCM configuration state for the ARM946E-S.
 * The TCM backing stores (32 KB ITCM, 16 KB DTCM) are owned by the bus;
 * this structure holds control state and decoded TCM geometry.
 */
struct nds_t;

typedef struct nds_mmu_t {
    uint32_t cp15[16];
    uint32_t tcm_reg[2]; /* [0]=DTCM (c9,c1,0), [1]=ITCM (c9,c1,1) */
    uint32_t itcm_size;
    uint32_t dtcm_size;
    uint32_t dtcm_base;
    uint8_t enabled;
} nds_mmu_t;

/* Access flags for nds_mmu_translate(). */
#define NDS_MMU_USER  1u
#define NDS_MMU_WRITE 2u
#define NDS_MMU_FETCH 4u

void nds_mmu_reset(nds_mmu_t *mmu);
uint32_t nds_mmu_cp15_read(const nds_mmu_t *mmu, unsigned op1,
                           unsigned crn, unsigned crm, unsigned op2);
void nds_mmu_cp15_write(nds_mmu_t *mmu, unsigned op1, unsigned crn,
                        unsigned crm, unsigned op2, uint32_t value);

/*
 * Translate an ARM9 virtual address through the c2 translation table.
 * Returns 1 and writes *pa on success, 0 on fault. Fault status/address are
 * latched in c5/c6. Translation is bypassed (identity map) while c1.M is
 * clear or c2 has no table base, preserving the Phase 1 direct map until the
 * guest installs a table.
 */
int nds_mmu_translate(struct nds_t *nds, uint32_t va, unsigned access,
                      uint32_t *pa);
int nds_mmu_translation_active(const nds_mmu_t *mmu);


#ifdef __cplusplus
}
#endif
#endif
