#include "cpu/arm_internal.h"

#include "bus/bus.h"
#include "nds/nds.h"

static int arm9_cpu(const nds_cpu_t *cpu)
{
    return cpu->cpu_id == NDS_CPU_ARM9;
}

static void extra_write(nds_cpu_t *cpu, unsigned reg, uint32_t value)
{
    if (reg == 15u) {
        if (cpu->is_v5te != 0u) {
            nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                                  ((value & 1u) != 0u ? NDS_PSR_T : 0u));
        }
        nds_cpu_branch(cpu, value);
    } else {
        cpu->r[reg] = value;
    }
}

void nds_arm_exec_extra(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                        int *handled)
{
    const unsigned rn = (insn >> 16) & 15u;
    const unsigned rd = (insn >> 12) & 15u;
    const int pre = (insn & 0x01000000u) != 0u;
    const int up = (insn & 0x00800000u) != 0u;
    const int immediate = (insn & 0x00400000u) != 0u;
    const int wb = (insn & 0x00200000u) != 0u;
    const int is_load = (insn & 0x00100000u) != 0u;
    const unsigned sh = (insn >> 5) & 3u;
    const int arm9 = arm9_cpu(cpu);
    const int is_double = (sh == 2u || sh == 3u) && is_load == 0;
    uint32_t offset;
    uint32_t base;
    uint32_t addressed;
    uint32_t address;
    uint32_t low_value = 0u;
    uint32_t high_value = 0u;

    (void)nds;
    *handled = 0;
    if (sh == 0u) {
        return;
    }
    if (is_double != 0 && cpu->is_v5te == 0u) {
        return;
    }
    if (immediate != 0) {
        offset = (((insn >> 8) & 15u) << 4) | (insn & 15u);
    } else {
        offset = cpu->r[insn & 15u];
    }
    base = cpu->r[rn];
    addressed = up != 0 ? base + offset : base - offset;
    address = pre != 0 ? addressed : base;
    if (is_double != 0) {
        low_value = cpu->r[rd];
        high_value = rd < 15u ? cpu->r[rd + 1u] : cpu->r[15];
        address &= ~3u;
    }
    if ((pre == 0 || wb != 0) && rn != 15u) {
        cpu->r[rn] = addressed;
    }
    if (sh == 1u) { /* LDRH / STRH */
        if (is_load != 0) {
            extra_write(cpu, rd,
                        nds_bus_read16(nds, arm9, address & ~1u));
        } else {
            nds_bus_write16(nds, arm9, address & ~1u,
                            (uint16_t)cpu->r[rd]);
        }
        cpu->last_cycles = 3u;
    } else if (sh == 2u && is_load != 0) { /* LDRSB */
        const uint32_t value = nds_bus_read8(nds, arm9, address);
        extra_write(cpu, rd, (uint32_t)(int32_t)(int8_t)value);
        cpu->last_cycles = 3u;
    } else if (sh == 3u && is_load != 0) { /* LDRSH */
        const uint32_t value = nds_bus_read16(nds, arm9, address & ~1u);
        extra_write(cpu, rd, (uint32_t)(int32_t)(int16_t)value);
        cpu->last_cycles = 3u;
    } else if (sh == 2u) { /* LDRD */
        if (rd < 15u) {
            cpu->r[rd] = nds_bus_read32(nds, arm9, address);
        }
        if (rd < 15u) {
            cpu->r[rd + 1u] = nds_bus_read32(nds, arm9, address + 4u);
        }
        cpu->last_cycles = 4u;
    } else { /* STRD */
        nds_bus_write32(nds, arm9, address, low_value);
        nds_bus_write32(nds, arm9, address + 4u, high_value);
        cpu->last_cycles = 4u;
    }
    *handled = 1;
}
