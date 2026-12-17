#ifndef DSOMO_SCHEDULER_H
#define DSOMO_SCHEDULER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cpu/cpu.h"

struct nds_t;

/* Advance timers/DMA/IRQ bookkeeping around each instruction. */
void nds_scheduler_before_instruction(struct nds_t *nds, nds_cpu_t *cpu);
void nds_scheduler_after_instruction(struct nds_t *nds, nds_cpu_t *cpu);

/* Request an IRQ source bit (NDS_IRQ_* in irq.h) for one CPU. */
void nds_scheduler_raise_irq(struct nds_t *nds, int is_arm9, uint32_t bit);


#ifdef __cplusplus
}
#endif
#endif
