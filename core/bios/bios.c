#include "bios/bios.h"

#include <string.h>

void nds_bios_reset(nds_bios_t *bios)
{
    if (bios == NULL) {
        return;
    }
    memset(bios, 0, sizeof(*bios));
}
