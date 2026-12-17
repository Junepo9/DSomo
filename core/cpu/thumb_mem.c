#include "cpu/arm_internal.h"

#include "bus/bus.h"
#include "cpu/alu.h"
#include "nds/nds.h"

static int thumb_arm9(const nds_cpu_t *cpu)
{
    return cpu->cpu_id == NDS_CPU_ARM9;
}

static uint32_t thumb_word_read(struct nds_t *nds, nds_cpu_t *cpu,
                                uint32_t address)
{
    const uint32_t value =
        nds_bus_read32(nds, thumb_arm9(cpu), address & ~3u);
    return nds_ror(value, (address & 3u) * 8u);
}

static void thumb_format9(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn)
{
    const unsigned op = (insn >> 11) & 3u;
    const unsigned imm = (insn >> 6) & 31u;
    const unsigned rb = (insn >> 3) & 7u;
    const unsigned rd = insn & 7u;
    const int arm9 = thumb_arm9(cpu);
    const uint32_t address = cpu->r[rb] + ((op <= 1u) ? imm * 4u : imm);

    if (op == 0u) {
        nds_bus_write32(nds, arm9, address & ~3u, cpu->r[rd]);
    } else if (op == 1u) {
        cpu->r[rd] = thumb_word_read(nds, cpu, address);
    } else if (op == 2u) {
        nds_bus_write8(nds, arm9, address, (uint8_t)cpu->r[rd]);
    } else {
        cpu->r[rd] = nds_bus_read8(nds, arm9, address);
    }
    cpu->last_cycles = 3u;
}

static void thumb_format12(nds_cpu_t *cpu, uint16_t insn)
{
    const unsigned rd = (insn >> 8) & 7u;
    const uint32_t imm = (uint32_t)(insn & 0xFFu) << 2;
    const uint32_t base = (insn & 0x0800u) != 0u
                              ? cpu->r[13] : (cpu->r[15] & ~3u);
    cpu->r[rd] = base + imm;
}

void nds_thumb_mem(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                   uint32_t pc, uint32_t *next_pc, int *handled)
{
    const unsigned top = insn >> 12;
    const int arm9 = thumb_arm9(cpu);

    (void)pc;
    (void)next_pc;
    *handled = 1;
    if ((insn & 0xF800u) == 0x4800u) { /* LDR literal */
        const unsigned rd = (insn >> 8) & 7u;
        const uint32_t address = (cpu->r[15] & ~3u) +
                                 ((uint32_t)(insn & 0xFFu) << 2);
        cpu->r[rd] = nds_bus_read32(nds, arm9, address);
        cpu->last_cycles = 3u;
        return;
    }
    if (top == 0x5u) {
        const unsigned op = (insn >> 10) & 3u;
        const unsigned ro = (insn >> 6) & 7u;
        const unsigned rb = (insn >> 3) & 7u;
        const unsigned rd = insn & 7u;
        const uint32_t address = cpu->r[rb] + cpu->r[ro];
        if ((insn & 0x0200u) == 0u) {
            if (op == 0u) {
                nds_bus_write32(nds, arm9, address & ~3u, cpu->r[rd]);
            } else if (op == 1u) {
                nds_bus_write8(nds, arm9, address, (uint8_t)cpu->r[rd]);
            } else if (op == 2u) {
                cpu->r[rd] = thumb_word_read(nds, cpu, address);
            } else {
                cpu->r[rd] = nds_bus_read8(nds, arm9, address);
            }
        } else if (op == 0u) {
            nds_bus_write16(nds, arm9, address & ~1u, (uint16_t)cpu->r[rd]);
        } else if (op == 1u) {
            const uint32_t v = nds_bus_read8(nds, arm9, address);
            cpu->r[rd] = (uint32_t)(int32_t)(int8_t)v;
        } else if (op == 2u) {
            cpu->r[rd] = nds_bus_read16(nds, arm9, address & ~1u);
        } else {
            const uint32_t v = nds_bus_read16(nds, arm9, address & ~1u);
            cpu->r[rd] = (uint32_t)(int32_t)(int16_t)v;
        }
        cpu->last_cycles = 3u;
        return;
    }
    if (top == 0x6u || top == 0x7u) {
        thumb_format9(nds, cpu, insn);
        return;
    }
    if (top == 0x8u) { /* LDRH / STRH immediate */
        const unsigned rb = (insn >> 3) & 7u;
        const unsigned rd = insn & 7u;
        const uint32_t address = cpu->r[rb] +
                                 ((uint32_t)((insn >> 6) & 31u) << 1);
        if ((insn & 0x0800u) != 0u) {
            cpu->r[rd] = nds_bus_read16(nds, arm9, address & ~1u);
        } else {
            nds_bus_write16(nds, arm9, address & ~1u,
                            (uint16_t)cpu->r[rd]);
        }
        cpu->last_cycles = 3u;
        return;
    }
    if (top == 0x9u) { /* SP relative word */
        const unsigned rd = (insn >> 8) & 7u;
        const uint32_t address = cpu->r[13] +
                                 ((uint32_t)(insn & 0xFFu) << 2);
        if ((insn & 0x0800u) != 0u) {
            cpu->r[rd] = thumb_word_read(nds, cpu, address);
        } else {
            nds_bus_write32(nds, arm9, address & ~3u, cpu->r[rd]);
        }
        cpu->last_cycles = 3u;
        return;
    }
    if (top == 0xAu) {
        thumb_format12(cpu, insn);
        return;
    }
    if ((insn & 0xFF00u) == 0xB000u) { /* ADD/SUB SP, #imm7 */
        const uint32_t imm = (uint32_t)(insn & 0x7Fu) << 2;
        if ((insn & 0x0080u) != 0u) {
            cpu->r[13] -= imm;
        } else {
            cpu->r[13] += imm;
        }
        return;
    }
    if (top == 0xCu) { /* STMIA / LDMIA */
        const unsigned rb = (insn >> 8) & 7u;
        const unsigned rlist = insn & 0xFFu;
        const uint32_t base = cpu->r[rb];
        unsigned count = 0u;
        unsigned reg;
        for (reg = 0u; reg < 8u; ++reg) {
            if ((rlist & (1u << reg)) != 0u) {
                ++count;
            }
        }
        if ((insn & 0x0800u) == 0u) {
            uint32_t address = base;
            for (reg = 0u; reg < 8u; ++reg) {
                if ((rlist & (1u << reg)) == 0u) {
                    continue;
                }
                nds_bus_write32(nds, arm9, address, cpu->r[reg]);
                address += 4u;
            }
            cpu->r[rb] = base + count * 4u;
        } else {
            uint32_t address = base;
            int base_loaded = 0;
            for (reg = 0u; reg < 8u; ++reg) {
                if ((rlist & (1u << reg)) == 0u) {
                    continue;
                }
                cpu->r[reg] = nds_bus_read32(nds, arm9, address);
                address += 4u;
                if (reg == rb) {
                    base_loaded = 1;
                }
            }
            if (base_loaded == 0) {
                cpu->r[rb] = base + count * 4u;
            }
        }
        cpu->last_cycles = count + 2u;
        return;
    }
    *handled = 0;
}
