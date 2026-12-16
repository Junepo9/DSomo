#ifndef DSOMO_TIMER_H
#define DSOMO_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

struct nds_t;

typedef struct nds_timer_t {
    uint16_t reload;
    uint16_t counter;
    uint16_t control;
    uint32_t prescale_acc;
} nds_timer_t;

typedef struct nds_timer_unit_t {
    nds_timer_t timer[4];
    uint32_t clock_acc;
} nds_timer_unit_t;

void nds_timer_reset(nds_timer_unit_t *unit);
void nds_timer_tick(struct nds_t *nds, int cpu_id, uint32_t cycles);


#ifdef __cplusplus
}
#endif
#endif
