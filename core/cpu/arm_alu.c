#include "cpu/arm_internal.h"

#include "cpu/alu.h"
#include "nds/nds.h"

static void arm_alu_write(nds_cpu_t *cpu, unsigned reg, uint32_t value,
                          int restore_psr)
{
    if (reg == 15u) {
        if (restore_psr != 0) {
            const uint32_t spsr = nds_cpu_get_spsr(cpu);
            nds_cpu_set_cpsr(cpu, spsr);
        }
        nds_cpu_branch(cpu, value);
    } else {
        cpu->r[reg] = value;
    }
}

static uint32_t arm_operand2(nds_cpu_t *cpu, uint32_t insn,
                             uint32_t carry_in, uint32_t *carry_out)
{
    if ((insn & 0x02000000u) != 0u) {
        const uint32_t imm = insn & 0xFFu;
        const unsigned rotate = ((insn >> 8) & 15u) * 2u;
        if (rotate == 0u) {
            *carry_out = carry_in;
            return imm;
        }
        {
            const uint32_t value = nds_ror(imm, rotate);
            *carry_out = (value >> 31) & 1u;
            return value;
        }
    }
    if ((insn & 0x10u) != 0u) {
        const unsigned rs = (insn >> 8) & 15u;
        const unsigned type = (insn >> 5) & 3u;
        uint32_t rm = cpu->r[insn & 15u];
        if ((insn & 15u) == 15u) {
            rm += 4u; /* register-shifted Rm reads PC+12 */
        }
        return nds_shift_reg(rm, type, cpu->r[rs], carry_in, carry_out);
    }
    return nds_shift_imm(cpu->r[insn & 15u], (insn >> 5) & 3u,
                         (insn >> 7) & 31u, carry_in, carry_out);
}

static uint32_t arm_dp_compute(unsigned opcode, uint32_t a, uint32_t b,
                               uint32_t carry_in, uint32_t *carry_out,
                               uint32_t *overflow_out)
{
    *overflow_out = 0u;
    switch (opcode) {
    case 2u: return nds_sub_flags(a, b, 1u, carry_out, overflow_out);
    case 3u: return nds_sub_flags(b, a, 1u, carry_out, overflow_out);
    case 4u: return nds_add_flags(a, b, 0u, carry_out, overflow_out);
    case 5u: return nds_add_flags(a, b, carry_in, carry_out, overflow_out);
    case 6u: return nds_sub_flags(a, b, carry_in, carry_out, overflow_out);
    case 7u: return nds_sub_flags(b, a, carry_in, carry_out, overflow_out);
    case 10u: return nds_sub_flags(a, b, 1u, carry_out, overflow_out);
    case 11u: return nds_add_flags(a, b, 0u, carry_out, overflow_out);
    default: break;
    }
    *carry_out = 0u;
    switch (opcode) {
    case 0u: return a & b;
    case 1u: return a ^ b;
    case 8u: return a & b;
    case 9u: return a ^ b;
    case 12u: return a | b;
    case 13u: return b;
    case 14u: return a & ~b;
    default: return ~b;
    }
}

int nds_arm_exec_alu(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                     uint32_t pc, uint32_t *next_pc)
{
    const unsigned opcode = (insn >> 21) & 15u;
    const unsigned rn = (insn >> 16) & 15u;
    const unsigned rd = (insn >> 12) & 15u;
    const int test_only = opcode >= 8u && opcode <= 11u;
    const int arithmetic = (opcode >= 2u && opcode <= 7u) ||
                           opcode == 10u || opcode == 11u;
    int set_flags;
    uint32_t carry_in;
    uint32_t shift_carry;
    uint32_t carry_out = 0u;
    uint32_t overflow = 0u;
    uint32_t op2;
    uint32_t result;

    (void)nds;
    (void)pc;
    (void)next_pc;
    if ((insn & 0x0C000000u) != 0u) {
        return 0;
    }
    if ((insn & 0x0F800FF0u) == 0x01000050u ||
        (insn & 0x0F800090u) == 0x01000080u ||
        (insn & 0x0FFF00F0u) == 0x01200070u) {
        return 0; /* ARMv5-only/undefined encodings not handled above */
    }
    {
        const int psr = nds_arm_exec_psr(cpu, insn);
        if (psr < 0) {
            return 0;
        }
        if (psr > 0) {
            cpu->last_cycles = 1u;
            return 1;
        }
    }
    /* Bit 25=0, bit 7=1 and bit 4=1 belong to mul/extra/swap. */
    if ((insn & 0x02000090u) == 0x00000090u) {
        return 0;
    }
    set_flags = (insn & 0x00100000u) != 0u || test_only != 0;
    carry_in = (cpu->cpsr & NDS_PSR_C) != 0u ? 1u : 0u;
    shift_carry = carry_in;
    op2 = arm_operand2(cpu, insn, carry_in, &shift_carry);
    result = arm_dp_compute(opcode, cpu->r[rn], op2, carry_in,
                            &carry_out, &overflow);
    if (set_flags != 0) {
        if (arithmetic != 0) {
            nds_set_nzcv(cpu, result, carry_out, overflow);
        } else {
            nds_set_nzc(cpu, result, shift_carry);
        }
    }
    if (test_only == 0) {
        arm_alu_write(cpu, rd, result, rd == 15u && set_flags != 0);
    }
    cpu->last_cycles = 1u;
    return 1;
}
