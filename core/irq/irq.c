#include "irq/irq.h"

#include <string.h>

void nds_irq_reset(nds_irq_t *irq)
{
    if (irq == NULL) {
        return;
    }
    memset(irq, 0, sizeof(*irq));
}

void nds_irq_raise(nds_irq_t *irq, uint32_t bit)
{
    if (irq != NULL) {
        irq->iflag |= bit;
    }
}

uint32_t nds_irq_pending_bits(const nds_irq_t *irq)
{
    if (irq == NULL || (irq->ime & 1u) == 0u) {
        return 0u;
    }
    return irq->ie & irq->iflag;
}

int nds_irq_pending(const nds_irq_t *irq)
{
    return nds_irq_pending_bits(irq) != 0u;
}
