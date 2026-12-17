#ifndef DSOMO_RTC_H
#define DSOMO_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Real-time clock state. Register interface and host clock sync: Phase 5. */
typedef struct nds_rtc_t {
    uint64_t epoch_seconds;
    uint32_t subsecond_counter;
    uint8_t irq_enabled;
    uint8_t status;
} nds_rtc_t;

void nds_rtc_reset(nds_rtc_t *rtc);


#ifdef __cplusplus
}
#endif
#endif
