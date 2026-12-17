#include "cpu/alu.h"

#include <stddef.h>

uint32_t nds_ror(uint32_t value, unsigned amount)
{
    amount &= 31u;
    return amount == 0u ? value : (value >> amount) | (value << (32u - amount));
}

uint32_t nds_shift_imm(uint32_t value, unsigned type, unsigned amount,
                       uint32_t carry_in, uint32_t *carry_out)
{
    uint32_t carry = carry_in;
    uint32_t result = value;

    switch (type & 3u) {
    case 0: /* LSL; #0 means no shift */
        if (amount != 0u) {
            carry = (value >> (32u - amount)) & 1u;
            result = value << amount;
        }
        break;
    case 1: /* LSR; #0 encodes #32 */
        if (amount == 0u) {
            amount = 32u;
        }
        if (amount < 32u) {
            carry = (value >> (amount - 1u)) & 1u;
            result = value >> amount;
        } else {
            carry = (value >> 31) & 1u;
            result = 0u;
        }
        break;
    case 2: /* ASR; #0 encodes #32 */
        if (amount == 0u) {
            amount = 32u;
        }
        if (amount < 32u) {
            carry = (value >> (amount - 1u)) & 1u;
            result = (uint32_t)((int32_t)value >> amount);
        } else {
            carry = (value >> 31) & 1u;
            result = carry != 0u ? 0xFFFFFFFFu : 0u;
        }
        break;
    default: /* ROR; #0 encodes RRX */
        if (amount == 0u) {
            carry = value & 1u;
            result = (carry_in << 31) | (value >> 1);
        } else {
            result = nds_ror(value, amount);
            carry = (result >> 31) & 1u;
        }
        break;
    }
    if (carry_out != NULL) {
        *carry_out = carry & 1u;
    }
    return result;
}

uint32_t nds_shift_reg(uint32_t value, unsigned type, uint32_t amount,
                       uint32_t carry_in, uint32_t *carry_out)
{
    const uint32_t count = amount & 0xFFu;
    uint32_t carry = carry_in;
    uint32_t result = value;

    if (count != 0u) {
        switch (type & 3u) {
        case 0:
            if (count < 32u) {
                carry = (value >> (32u - count)) & 1u;
                result = value << count;
            } else {
                carry = count == 32u ? (value & 1u) : 0u;
                result = 0u;
            }
            break;
        case 1:
            if (count < 32u) {
                carry = (value >> (count - 1u)) & 1u;
                result = value >> count;
            } else {
                carry = count == 32u ? ((value >> 31) & 1u) : 0u;
                result = 0u;
            }
            break;
        case 2:
            if (count < 32u) {
                carry = (value >> (count - 1u)) & 1u;
                result = (uint32_t)((int32_t)value >> count);
            } else {
                carry = (value >> 31) & 1u;
                result = carry != 0u ? 0xFFFFFFFFu : 0u;
            }
            break;
        default:
            result = nds_ror(value, count & 31u);
            carry = (result >> 31) & 1u;
            break;
        }
    }
    if (carry_out != NULL) {
        *carry_out = carry & 1u;
    }
    return result;
}

uint32_t nds_add_flags(uint32_t a, uint32_t b, uint32_t carry_in,
                       uint32_t *carry_out, uint32_t *overflow_out)
{
    const uint64_t sum = (uint64_t)a + (uint64_t)b + (carry_in & 1u);
    const uint32_t result = (uint32_t)sum;

    if (carry_out != NULL) {
        *carry_out = (uint32_t)((sum >> 32) & 1u);
    }
    if (overflow_out != NULL) {
        *overflow_out = ((~(a ^ b) & (a ^ result)) >> 31) & 1u;
    }
    return result;
}

uint32_t nds_sub_flags(uint32_t a, uint32_t b, uint32_t carry_in,
                       uint32_t *carry_out, uint32_t *overflow_out)
{
    const uint64_t sub = (uint64_t)b + ((carry_in & 1u) != 0u ? 0u : 1u);
    const uint32_t result = (uint32_t)((uint64_t)a - sub);

    if (carry_out != NULL) {
        *carry_out = (uint64_t)a >= sub ? 1u : 0u;
    }
    if (overflow_out != NULL) {
        *overflow_out = (((a ^ b) & (a ^ result)) >> 31) & 1u;
    }
    return result;
}

void nds_set_nz(nds_cpu_t *cpu, uint32_t result)
{
    cpu->cpsr &= ~(NDS_PSR_N | NDS_PSR_Z);
    cpu->cpsr |= (result & 0x80000000u) != 0u ? NDS_PSR_N : 0u;
    cpu->cpsr |= result == 0u ? NDS_PSR_Z : 0u;
}

void nds_set_nzc(nds_cpu_t *cpu, uint32_t result, uint32_t carry)
{
    nds_set_nz(cpu, result);
    cpu->cpsr &= ~NDS_PSR_C;
    cpu->cpsr |= (carry & 1u) != 0u ? NDS_PSR_C : 0u;
}

void nds_set_nzcv(nds_cpu_t *cpu, uint32_t result, uint32_t carry,
                  uint32_t overflow)
{
    nds_set_nzc(cpu, result, carry);
    cpu->cpsr &= ~NDS_PSR_V;
    cpu->cpsr |= (overflow & 1u) != 0u ? NDS_PSR_V : 0u;
}

void nds_set_q(nds_cpu_t *cpu)
{
    cpu->cpsr |= NDS_PSR_Q;
}

int nds_cond_passed(const nds_cpu_t *cpu, unsigned cond)
{
    const unsigned n = (cpu->cpsr & NDS_PSR_N) != 0u;
    const unsigned z = (cpu->cpsr & NDS_PSR_Z) != 0u;
    const unsigned c = (cpu->cpsr & NDS_PSR_C) != 0u;
    const unsigned v = (cpu->cpsr & NDS_PSR_V) != 0u;
    int passed;

    switch (cond >> 1) {
    case 0: passed = z != 0u; break;
    case 1: passed = c != 0u; break;
    case 2: passed = n != 0u; break;
    case 3: passed = v != 0u; break;
    case 4: passed = c != 0u && z == 0u; break;
    case 5: passed = n == v; break;
    case 6: passed = n == v && z == 0u; break;
    default: passed = 1; break;
    }
    if ((cond & 1u) != 0u && cond != 0xFu) {
        passed = !passed;
    }
    return passed;
}

uint32_t nds_sign_extend(uint32_t value, unsigned bits)
{
    const uint32_t sign = UINT32_C(1) << (bits - 1u);
    const uint32_t mask = bits == 32u ? 0xFFFFFFFFu : ((UINT32_C(1) << bits) - 1u);

    value &= mask;
    return (value ^ sign) - sign;
}
