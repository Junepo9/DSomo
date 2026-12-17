#ifndef DSOMO_IPC_H
#define DSOMO_IPC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

struct nds_t;

typedef struct nds_ipc_t {
    uint8_t sync_out[2];
    uint8_t sync_irq_en[2];
    uint16_t fifo_ctrl[2];
    uint8_t error[2];
    uint32_t fifo[2][16];
    uint8_t head[2];
    uint8_t count[2];
    uint32_t last_recv[2];
} nds_ipc_t;

void nds_ipc_reset(nds_ipc_t *ipc);
uint16_t nds_ipc_read_sync(const nds_ipc_t *ipc, int cpu);
void nds_ipc_write_sync(struct nds_t *nds, int cpu, uint16_t value);
uint16_t nds_ipc_read_cnt(const nds_ipc_t *ipc, int cpu);
void nds_ipc_write_cnt(struct nds_t *nds, int cpu, uint16_t value);
void nds_ipc_write_send(struct nds_t *nds, int cpu, uint32_t value);
uint32_t nds_ipc_read_recv(struct nds_t *nds, int cpu);


#ifdef __cplusplus
}
#endif
#endif
