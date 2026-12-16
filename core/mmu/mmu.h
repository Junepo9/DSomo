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
typedef struct nds_mmu_t {
    uint32_t cp15[16];
    uint32_t tcm_reg[2]; /* [0]=DTCM (c9,c1,0), [1]=ITCM (c9,c1,1) */
    uint32_t itcm_size;
    uint32_t dtcm_size;
    uint32_t dtcm_base;
    uint8_t enabled;
} nds_mmu_t;

void nds_mmu_reset(nds_mmu_t *mmu);
uint32_t nds_mmu_cp15_read(const nds_mmu_t *mmu, unsigned op1,
                           unsigned crn, unsigned crm, unsigned op2);
void nds_mmu_cp15_write(nds_mmu_t *mmu, unsigned op1, unsigned crn,
                        unsigned crm, unsigned op2, uint32_t value);


#ifdef __cplusplus
}
#endif
#endif
