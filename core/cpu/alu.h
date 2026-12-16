#ifndef DSOMO_ALU_H
#define DSOMO_ALU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cpu/cpu.h"

uint32_t nds_ror(uint32_t value, unsigned amount);
uint32_t nds_shift_imm(uint32_t value, unsigned type, unsigned amount,
                       uint32_t carry_in, uint32_t *carry_out);
uint32_t nds_shift_reg(uint32_t value, unsigned type, uint32_t amount,
                       uint32_t carry_in, uint32_t *carry_out);
uint32_t nds_add_flags(uint32_t a, uint32_t b, uint32_t carry_in,
                       uint32_t *carry_out, uint32_t *overflow_out);
uint32_t nds_sub_flags(uint32_t a, uint32_t b, uint32_t carry_in,
                       uint32_t *carry_out, uint32_t *overflow_out);
void nds_set_nz(nds_cpu_t *cpu, uint32_t result);
void nds_set_nzc(nds_cpu_t *cpu, uint32_t result, uint32_t carry);
void nds_set_nzcv(nds_cpu_t *cpu, uint32_t result, uint32_t carry,
                  uint32_t overflow);
void nds_set_q(nds_cpu_t *cpu);
int nds_cond_passed(const nds_cpu_t *cpu, unsigned cond);
uint32_t nds_sign_extend(uint32_t value, unsigned bits);


#ifdef __cplusplus
}
#endif
#endif
