#ifndef DSOMO_ARM_INTERNAL_H
#define DSOMO_ARM_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cpu/cpu.h"

struct nds_t;

void nds_arm_exec(struct nds_t *nds, nds_cpu_t *cpu, uint32_t pc,
                  uint32_t *next_pc);
void nds_thumb_exec(struct nds_t *nds, nds_cpu_t *cpu, uint32_t pc,
                    uint32_t *next_pc);

void nds_arm_exec_mul(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                      uint32_t pc, int *handled);
int nds_arm_exec_alu(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                     uint32_t pc, uint32_t *next_pc);
int nds_arm_exec_psr(nds_cpu_t *cpu, uint32_t insn);
int nds_arm_exec_mem(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                     uint32_t pc, uint32_t *next_pc);
void nds_arm_exec_block(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn);
void nds_arm_exec_swap(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn);
void nds_arm_exec_extra(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                        int *handled);
void nds_arm_cp15(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                  int *handled);

void nds_thumb_alu(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                   uint32_t pc, uint32_t *next_pc, int *handled);
void nds_thumb_mem(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                   uint32_t pc, uint32_t *next_pc, int *handled);
void nds_thumb_branch(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                      uint32_t pc, uint32_t *next_pc, int *handled);


#ifdef __cplusplus
}
#endif
#endif
