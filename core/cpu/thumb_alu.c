#include "cpu/arm_internal.h"

#include "cpu/alu.h"
#include "nds/nds.h"

static void thumb_add_sub_reg(nds_cpu_t *cpu, uint16_t insn)
{
    const unsigned rd = insn & 7u;
    const unsigned rs = (insn >> 3) & 7u;
    const unsigned operand = (insn & 0x0400u) == 0u
                                 ? cpu->r[(insn >> 6) & 7u]
                                 : (uint32_t)((insn >> 6) & 7u);
    uint32_t carry = 0u;
    uint32_t overflow = 0u;
    uint32_t result;

    if ((insn & 0x0200u) == 0u) {
        result = nds_add_flags(cpu->r[rs], operand, 0u, &carry, &overflow);
    } else {
        result = nds_sub_flags(cpu->r[rs], operand, 1u, &carry, &overflow);
    }
    cpu->r[rd] = result;
    nds_set_nzcv(cpu, result, carry, overflow);
}

static void thumb_alu_fmt4(nds_cpu_t *cpu, uint16_t insn)
{
    const unsigned op = (insn >> 6) & 15u;
    const unsigned rs = (insn >> 3) & 7u;
    const unsigned rd = insn & 7u;
    const uint32_t a = cpu->r[rd];
    const uint32_t b = cpu->r[rs];
    const uint32_t carry_in = (cpu->cpsr & NDS_PSR_C) != 0u ? 1u : 0u;
    uint32_t carry = carry_in;
    uint32_t overflow = 0u;
    uint32_t result;

    switch (op) {
    case 0u: cpu->r[rd] = a & b; nds_set_nz(cpu, a & b); break;
    case 1u: cpu->r[rd] = a ^ b; nds_set_nz(cpu, a ^ b); break;
    case 2u:
    case 3u:
    case 4u:
    case 7u: {
        const unsigned type = op == 2u ? 0u : op == 3u ? 1u
                                                    : op == 4u ? 2u : 3u;
        result = nds_shift_reg(a, type, b, carry_in, &carry);
        cpu->r[rd] = result;
        nds_set_nzc(cpu, result, carry);
        break;
    }
    case 5u:
        result = nds_add_flags(a, b, carry_in, &carry, &overflow);
        cpu->r[rd] = result;
        nds_set_nzcv(cpu, result, carry, overflow);
        break;
    case 6u:
        result = nds_sub_flags(a, b, carry_in, &carry, &overflow);
        cpu->r[rd] = result;
        nds_set_nzcv(cpu, result, carry, overflow);
        break;
    case 8u: nds_set_nz(cpu, a & b); break;
    case 9u:
        result = nds_sub_flags(0u, b, 1u, &carry, &overflow);
        cpu->r[rd] = result;
        nds_set_nzcv(cpu, result, carry, overflow);
        break;
    case 10u:
        result = nds_sub_flags(a, b, 1u, &carry, &overflow);
        nds_set_nzcv(cpu, result, carry, overflow);
        break;
    case 11u:
        result = nds_add_flags(a, b, 0u, &carry, &overflow);
        nds_set_nzcv(cpu, result, carry, overflow);
        break;
    case 12u: cpu->r[rd] = a | b; nds_set_nz(cpu, a | b); break;
    case 13u:
        result = a * b;
        cpu->r[rd] = result;
        nds_set_nz(cpu, result);
        if (cpu->is_v5te != 0u) {
            cpu->last_cycles = 4u;
        }
        break;
    case 14u: cpu->r[rd] = a & ~b; nds_set_nz(cpu, a & ~b); break;
    default: cpu->r[rd] = ~b; nds_set_nz(cpu, ~b); break;
    }
}

void nds_thumb_alu(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                   uint32_t pc, uint32_t *next_pc, int *handled)
{
    (void)nds;
    (void)pc;
    (void)next_pc;
    *handled = 1;
    if ((insn & 0xE000u) == 0u && (insn & 0x1800u) != 0x1800u) {
        const unsigned type = (insn >> 11) & 3u;
        const unsigned rs = (insn >> 3) & 7u;
        const unsigned rd = insn & 7u;
        const uint32_t carry_in = (cpu->cpsr & NDS_PSR_C) != 0u ? 1u : 0u;
        uint32_t carry = carry_in;
        const uint32_t result =
            nds_shift_imm(cpu->r[rs], type, (insn >> 6) & 31u,
                          carry_in, &carry);
        cpu->r[rd] = result;
        nds_set_nzc(cpu, result, carry);
        return;
    }
    if ((insn & 0xF800u) == 0x1800u) {
        thumb_add_sub_reg(cpu, insn);
        return;
    }
    if ((insn & 0xE000u) == 0x2000u) {
        const unsigned op = (insn >> 11) & 3u;
        const unsigned rd = (insn >> 8) & 7u;
        const uint32_t imm = insn & 0xFFu;
        uint32_t carry = 0u;
        uint32_t overflow = 0u;
        uint32_t result;

        if (op == 0u) {
            cpu->r[rd] = imm;
            nds_set_nz(cpu, imm);
        } else if (op == 1u) {
            result = nds_sub_flags(cpu->r[rd], imm, 1u, &carry, &overflow);
            nds_set_nzcv(cpu, result, carry, overflow);
        } else if (op == 2u) {
            result = nds_add_flags(cpu->r[rd], imm, 0u, &carry, &overflow);
            cpu->r[rd] = result;
            nds_set_nzcv(cpu, result, carry, overflow);
        } else {
            result = nds_sub_flags(cpu->r[rd], imm, 1u, &carry, &overflow);
            cpu->r[rd] = result;
            nds_set_nzcv(cpu, result, carry, overflow);
        }
        return;
    }
    if ((insn & 0xFC00u) == 0x4000u) {
        thumb_alu_fmt4(cpu, insn);
        return;
    }
    *handled = 0;
}
