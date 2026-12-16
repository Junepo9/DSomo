#include "cpu/arm_internal.h"

#include "cpu/alu.h"
#include "nds/nds.h"

static void mul_write(nds_cpu_t *cpu, unsigned reg, uint32_t value)
{
    if (reg == 15u) {
        nds_cpu_branch(cpu, value);
    } else {
        cpu->r[reg] = value;
    }
}

static int32_t signed_half(uint32_t value, unsigned high)
{
    return (int32_t)(int16_t)(value >> (high != 0u ? 16u : 0u));
}

static int32_t saturate32(int64_t value, uint32_t *q)
{
    if (value > INT32_MAX) {
        *q = 1u;
        return INT32_MAX;
    }
    if (value < INT32_MIN) {
        *q = 1u;
        return INT32_MIN;
    }
    return (int32_t)value;
}

static int exec_qadd(nds_cpu_t *cpu, uint32_t insn)
{
    const unsigned op = (insn >> 20) & 15u;
    const uint32_t rm = cpu->r[insn & 15u];
    const uint32_t rn = cpu->r[(insn >> 16) & 15u];
    int64_t a = (int64_t)(int32_t)rm;
    int64_t b = (int64_t)(int32_t)rn;
    int64_t result;
    uint32_t q = 0u;

    if (op != 0u && op != 2u && op != 4u && op != 6u) {
        return 0;
    }
    if (op == 4u || op == 6u) {
        b = saturate32(b * 2, &q);
    }
    result = (op == 0u || op == 4u) ? a + b : a - b;
    mul_write(cpu, (insn >> 12) & 15u, (uint32_t)saturate32(result, &q));
    if (q != 0u) {
        nds_set_q(cpu);
    }
    cpu->last_cycles = 1u;
    return 1;
}

static int exec_halfword_mul(nds_cpu_t *cpu, uint32_t insn)
{
    const unsigned op = (insn >> 21) & 15u;
    const unsigned rd_hi = (insn >> 16) & 15u;
    const unsigned rn_lo = (insn >> 12) & 15u;
    const unsigned rs = (insn >> 8) & 15u;
    const unsigned y = (insn >> 6) & 1u;
    const unsigned x = (insn >> 5) & 1u;
    const unsigned rm = insn & 15u;
    const int32_t product = signed_half(cpu->r[rm], x) *
                            signed_half(cpu->r[rs], y);
    int64_t wide;

    if (op == 8u) { /* SMLAxy */
        wide = (int64_t)product + (int64_t)(int32_t)cpu->r[rn_lo];
        if (wide > INT32_MAX || wide < INT32_MIN) {
            nds_set_q(cpu);
        }
        mul_write(cpu, rd_hi, (uint32_t)product + cpu->r[rn_lo]);
    } else if (op == 9u) { /* SMLAWy / SMULWy */
        const int64_t full = (int64_t)(int32_t)cpu->r[rm] *
                             (int64_t)signed_half(cpu->r[rs], y);
        wide = full >> 16;
        if (x == 0u) {
            wide += (int64_t)(int32_t)cpu->r[rn_lo];
            if (wide > INT32_MAX || wide < INT32_MIN) {
                nds_set_q(cpu);
            }
        }
        mul_write(cpu, rd_hi, (uint32_t)(int32_t)wide);
    } else if (op == 10u) { /* SMLALxy */
        const uint64_t acc = ((uint64_t)cpu->r[rd_hi] << 32) |
                             (uint64_t)cpu->r[rn_lo];
        const uint64_t result = acc + (uint64_t)(int64_t)product;
        mul_write(cpu, rn_lo, (uint32_t)result);
        mul_write(cpu, rd_hi, (uint32_t)(result >> 32));
    } else if (op == 11u) { /* SMULxy */
        mul_write(cpu, rd_hi, (uint32_t)product);
    } else {
        return 0;
    }
    cpu->last_cycles = 2u;
    return 1;
}

void nds_arm_exec_mul(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                      uint32_t pc, int *handled)
{
    const unsigned rd = (insn >> 16) & 15u;
    const unsigned rn = (insn >> 12) & 15u;
    const unsigned rs = (insn >> 8) & 15u;
    const unsigned rm = insn & 15u;

    (void)nds;
    (void)pc;
    *handled = 0;

    /* MUL / MLA */
    if ((insn & 0x0FC000F0u) == 0x00000090u) {
        uint32_t result = cpu->r[rm] * cpu->r[rs];
        if ((insn & 0x00200000u) != 0u) {
            result += cpu->r[rn];
        }
        if ((insn & 0x00100000u) != 0u) {
            nds_set_nz(cpu, result);
        }
        mul_write(cpu, rd, result);
        cpu->last_cycles = 2u;
        *handled = 1;
        return;
    }
    /* UMULL / UMLAL / SMULL / SMLAL */
    if ((insn & 0x0F8000F0u) == 0x00800090u) {
        const unsigned op = (insn >> 21) & 3u;
        uint64_t result;
        if ((op & 2u) != 0u) {
            const int64_t product = (int64_t)(int32_t)cpu->r[rm] *
                                    (int64_t)(int32_t)cpu->r[rs];
            result = (uint64_t)product;
        } else {
            result = (uint64_t)cpu->r[rm] * cpu->r[rs];
        }
        if ((op & 1u) != 0u) {
            result += ((uint64_t)cpu->r[rd] << 32) | cpu->r[rn];
        }
        if ((insn & 0x00100000u) != 0u) {
            cpu->cpsr &= ~(NDS_PSR_N | NDS_PSR_Z);
            cpu->cpsr |= ((result >> 63) & 1u) != 0u ? NDS_PSR_N : 0u;
            cpu->cpsr |= result == 0u ? NDS_PSR_Z : 0u;
        }
        mul_write(cpu, rn, (uint32_t)result);
        mul_write(cpu, rd, (uint32_t)(result >> 32));
        cpu->last_cycles = 4u;
        *handled = 1;
        return;
    }
    if (cpu->is_v5te == 0u) {
        return;
    }
    if ((insn & 0x0F800FF0u) == 0x01000050u) {
        *handled = (uint8_t)exec_qadd(cpu, insn);
        return;
    }
    if ((insn & 0x0F800090u) == 0x01000080u) {
        *handled = (uint8_t)exec_halfword_mul(cpu, insn);
        return;
    }
}
