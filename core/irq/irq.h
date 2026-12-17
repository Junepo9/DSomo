#ifndef DSOMO_IRQ_H
#define DSOMO_IRQ_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* DS interrupt source bits (IE/IF). */
#define NDS_IRQ_VBLANK      (UINT32_C(1) << 0)
#define NDS_IRQ_HBLANK      (UINT32_C(1) << 1)
#define NDS_IRQ_VCOUNT      (UINT32_C(1) << 2)
#define NDS_IRQ_TIMER(n)    (UINT32_C(1) << (3u + (n)))
#define NDS_IRQ_DMA(n)      (UINT32_C(1) << (8u + (n)))
#define NDS_IRQ_KEYPAD      (UINT32_C(1) << 12)
#define NDS_IRQ_IPC_SYNC    (UINT32_C(1) << 16)
#define NDS_IRQ_IPC_SEND    (UINT32_C(1) << 17)
#define NDS_IRQ_IPC_RECV    (UINT32_C(1) << 18)

typedef struct nds_irq_t {
    uint32_t ie;
    uint32_t iflag;
    uint16_t ime;
} nds_irq_t;

void nds_irq_reset(nds_irq_t *irq);
void nds_irq_raise(nds_irq_t *irq, uint32_t bit);
uint32_t nds_irq_pending_bits(const nds_irq_t *irq);
int nds_irq_pending(const nds_irq_t *irq);


#ifdef __cplusplus
}
#endif
#endif
