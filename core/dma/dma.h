#ifndef DSOMO_DMA_H
#define DSOMO_DMA_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

struct nds_t;

typedef struct nds_dma_channel_t {
    uint32_t sad;
    uint32_t dad;
    uint32_t cnt;
    uint32_t sad_reload;
    uint32_t dad_reload;
    uint32_t count_reload;
} nds_dma_channel_t;

typedef struct nds_dma_unit_t {
    nds_dma_channel_t channel[4];
} nds_dma_unit_t;

void nds_dma_reset(nds_dma_unit_t *unit);
uint32_t nds_dma_read(const nds_dma_unit_t *unit, unsigned channel,
                      unsigned reg);
void nds_dma_write(struct nds_t *nds, int cpu_id, unsigned channel,
                   unsigned reg, uint32_t value, unsigned size,
                   unsigned byte_offset);
void nds_dma_trigger(struct nds_t *nds, int cpu_id, unsigned timing);


#ifdef __cplusplus
}
#endif
#endif
