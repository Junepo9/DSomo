#include "ipc/ipc.h"

#include <string.h>

#include "nds/nds.h"
#include "nds/scheduler.h"

#define IPC_CTRL_SEND_IRQ  0x0004u
#define IPC_CTRL_RECV_IRQ  0x0400u
#define IPC_CTRL_ENABLE    0x8000u

void nds_ipc_reset(nds_ipc_t *ipc)
{
    if (ipc != NULL) {
        memset(ipc, 0, sizeof(*ipc));
    }
}

static int send_empty(const nds_ipc_t *ipc, int cpu)
{
    return ipc->count[cpu] == 0u;
}

static int recv_empty(const nds_ipc_t *ipc, int cpu)
{
    return ipc->count[1 - cpu] == 0u;
}

static int send_irq_cond(const nds_ipc_t *ipc, int cpu)
{
    return (ipc->fifo_ctrl[cpu] & IPC_CTRL_SEND_IRQ) != 0u &&
           send_empty(ipc, cpu);
}

static int recv_irq_cond(const nds_ipc_t *ipc, int cpu)
{
    return (ipc->fifo_ctrl[cpu] & IPC_CTRL_RECV_IRQ) != 0u &&
           !recv_empty(ipc, cpu);
}

static void update_edges(struct nds_t *nds, int cpu, int old_send,
                         int old_recv)
{
    const nds_ipc_t *ipc = &nds->bus.ipc;
    if (old_send == 0 && send_irq_cond(ipc, cpu) != 0) {
        nds_scheduler_raise_irq(nds, cpu == 0, NDS_IRQ_IPC_SEND);
    }
    if (old_recv == 0 && recv_irq_cond(ipc, cpu) != 0) {
        nds_scheduler_raise_irq(nds, cpu == 0, NDS_IRQ_IPC_RECV);
    }
}

uint16_t nds_ipc_read_sync(const nds_ipc_t *ipc, int cpu)
{
    const int other = 1 - cpu;
    return (uint16_t)(((uint16_t)ipc->sync_out[other] & 0x000Fu) |
                      (((uint16_t)ipc->sync_out[cpu] & 0x000Fu) << 8) |
                      (ipc->sync_irq_en[cpu] != 0u ? 0x4000u : 0u));
}

void nds_ipc_write_sync(struct nds_t *nds, int cpu, uint16_t value)
{
    nds_ipc_t *ipc = &nds->bus.ipc;
    const int other = 1 - cpu;

    if (nds == NULL) {
        return;
    }
    ipc->sync_out[cpu] = (uint8_t)((value >> 8) & 0x000Fu);
    ipc->sync_irq_en[cpu] = (uint8_t)((value & 0x4000u) != 0u);
    if ((value & 0x2000u) != 0u && ipc->sync_irq_en[other] != 0u) {
        nds_scheduler_raise_irq(nds, other == 0, NDS_IRQ_IPC_SYNC);
    }
}

uint16_t nds_ipc_read_cnt(const nds_ipc_t *ipc, int cpu)
{
    uint16_t value = 0u;

    if (send_empty(ipc, cpu) != 0) {
        value |= 0x0001u;
    }
    if (ipc->count[cpu] >= 16u) {
        value |= 0x0002u;
    }
    if ((ipc->fifo_ctrl[cpu] & IPC_CTRL_SEND_IRQ) != 0u) {
        value |= 0x0004u;
    }
    if (recv_empty(ipc, cpu) != 0) {
        value |= 0x0100u;
    }
    if (ipc->count[1 - cpu] >= 16u) {
        value |= 0x0200u;
    }
    if ((ipc->fifo_ctrl[cpu] & IPC_CTRL_RECV_IRQ) != 0u) {
        value |= 0x0400u;
    }
    if (ipc->error[cpu] != 0u) {
        value |= 0x4000u;
    }
    if ((ipc->fifo_ctrl[cpu] & IPC_CTRL_ENABLE) != 0u) {
        value |= 0x8000u;
    }
    return value;
}

void nds_ipc_write_cnt(struct nds_t *nds, int cpu, uint16_t value)
{
    nds_ipc_t *ipc;
    int old_send;
    int old_recv;

    if (nds == NULL) {
        return;
    }
    ipc = &nds->bus.ipc;
    old_send = send_irq_cond(ipc, cpu);
    old_recv = recv_irq_cond(ipc, cpu);
    ipc->fifo_ctrl[cpu] = (uint16_t)(value &
        (IPC_CTRL_SEND_IRQ | IPC_CTRL_RECV_IRQ | IPC_CTRL_ENABLE));
    if ((value & 0x0008u) != 0u) { /* flush send FIFO */
        ipc->head[cpu] = 0u;
        ipc->count[cpu] = 0u;
        ipc->last_recv[1 - cpu] = 0u;
    }
    if ((value & 0x4000u) != 0u) {
        ipc->error[cpu] = 0u;
    }
    update_edges(nds, cpu, old_send, old_recv);
}

void nds_ipc_write_send(struct nds_t *nds, int cpu, uint32_t value)
{
    nds_ipc_t *ipc;
    const int other = 1 - cpu;
    int old_recv;

    if (nds == NULL) {
        return;
    }
    ipc = &nds->bus.ipc;
    if ((ipc->fifo_ctrl[cpu] & IPC_CTRL_ENABLE) == 0u) {
        return;
    }
    if (ipc->count[cpu] >= 16u) {
        ipc->error[cpu] = 1u;
        return;
    }
    old_recv = recv_irq_cond(ipc, other);
    {
        const unsigned tail = (ipc->head[cpu] + ipc->count[cpu]) & 15u;
        ipc->fifo[cpu][tail] = value;
    }
    ++ipc->count[cpu];
    ipc->last_recv[other] = value;
    update_edges(nds, other, send_irq_cond(ipc, other), old_recv);
}

uint32_t nds_ipc_read_recv(struct nds_t *nds, int cpu)
{
    nds_ipc_t *ipc;
    const int sender = 1 - cpu;
    const int enabled = (nds->bus.ipc.fifo_ctrl[cpu] & IPC_CTRL_ENABLE) != 0u;
    uint32_t value;

    if (nds == NULL) {
        return 0u;
    }
    ipc = &nds->bus.ipc;
    if (ipc->count[sender] == 0u) {
        ipc->error[cpu] = 1u;
        return ipc->last_recv[cpu];
    }
    value = ipc->fifo[sender][ipc->head[sender]];
    if (enabled == 0) {
        return value;
    }
    ipc->head[sender] = (uint8_t)((ipc->head[sender] + 1u) & 15u);
    --ipc->count[sender];
    ipc->last_recv[cpu] = value;
    /* Sender empty-IRQ condition may transition 0->1 on pop. */
    if (ipc->count[sender] == 0u &&
        (ipc->fifo_ctrl[sender] & IPC_CTRL_SEND_IRQ) != 0u) {
        nds_scheduler_raise_irq(nds, sender == 0, NDS_IRQ_IPC_SEND);
    }
    return value;
}
