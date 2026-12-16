#ifndef DSOMO_CPU_H
#define DSOMO_CPU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

struct nds_t;
struct nds_mmu_t;

/* CPSR bits */
#define NDS_PSR_N (UINT32_C(1) << 31)
#define NDS_PSR_Z (UINT32_C(1) << 30)
#define NDS_PSR_C (UINT32_C(1) << 29)
#define NDS_PSR_V (UINT32_C(1) << 28)
#define NDS_PSR_Q (UINT32_C(1) << 27)
#define NDS_PSR_I (UINT32_C(1) << 7)
#define NDS_PSR_F (UINT32_C(1) << 6)
#define NDS_PSR_T (UINT32_C(1) << 5)
#define NDS_PSR_MODE_MASK UINT32_C(0x1F)
#define NDS_PSR_FLAGS_MASK UINT32_C(0xF8000000)

#define NDS_MODE_USR 0x10u
#define NDS_MODE_FIQ 0x11u
#define NDS_MODE_IRQ 0x12u
#define NDS_MODE_SVC 0x13u
#define NDS_MODE_ABT 0x17u
#define NDS_MODE_UND 0x1Bu
#define NDS_MODE_SYS 0x1Fu

#define NDS_CPU_ARM9 0u
#define NDS_CPU_ARM7 1u

/* Architectural ARM state shared by the ARM946E-S and ARM7TDMI. */
typedef struct nds_cpu_t {
    uint32_t r[16];
    uint32_t cpsr;
    uint32_t bank_r13[6];
    uint32_t bank_r14[6];
    uint32_t spsr_bank[6];
    uint32_t usr_r8_12[5];
    uint32_t fiq_r8_12[5];
    uint64_t cycles;
    uint64_t instructions;
    uint32_t last_cycles;
    uint8_t cpu_id;
    uint8_t is_v5te;
    uint8_t branched;
    uint8_t halted;
    uint8_t fault;
    uint8_t fault_type;
    uint32_t fault_addr;
    struct nds_mmu_t *mmu;
} nds_cpu_t;

void nds_cpu_reset(nds_cpu_t *cpu, uint8_t cpu_id, uint8_t is_v5te,
                   uint32_t start_pc);
int nds_cpu_step(struct nds_t *nds, nds_cpu_t *cpu);
void nds_cpu_set_cpsr(nds_cpu_t *cpu, uint32_t new_cpsr);
uint32_t nds_cpu_get_spsr(const nds_cpu_t *cpu);
void nds_cpu_set_spsr(nds_cpu_t *cpu, uint32_t value);
void nds_cpu_branch(nds_cpu_t *cpu, uint32_t target);
void nds_cpu_take_exception(nds_cpu_t *cpu, uint32_t new_mode,
                            uint32_t vector, uint32_t lr);
void nds_cpu_irq(nds_cpu_t *cpu, uint32_t return_address);
void nds_cpu_fiq(nds_cpu_t *cpu, uint32_t return_address);
void nds_cpu_swi(nds_cpu_t *cpu, uint32_t return_address);
void nds_cpu_undefined(nds_cpu_t *cpu, uint32_t return_address);
void nds_cpu_prefetch_abort(nds_cpu_t *cpu, uint32_t return_address);
void nds_cpu_data_abort(nds_cpu_t *cpu, uint32_t return_address);
int nds_cpu_thumb(const nds_cpu_t *cpu);
uint32_t nds_cpu_user_reg(const nds_cpu_t *cpu, unsigned reg);
void nds_cpu_set_user_reg(nds_cpu_t *cpu, unsigned reg, uint32_t value);


#ifdef __cplusplus
}
#endif
#endif
