#include "rtc/rtc.h"

#include <string.h>

void nds_rtc_reset(nds_rtc_t *rtc)
{
    if (rtc == NULL) {
        return;
    }
    memset(rtc, 0, sizeof(*rtc));
}
