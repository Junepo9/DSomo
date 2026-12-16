#include "cpu/cpu.h"

#include <string.h>

#include "cpu/arm_internal.h"
#include "irq/irq.h"
#include "mmu/mmu.h"
#include "nds/nds.h"
#include "nds/scheduler.h"

static unsigned mode_group(uint32_t mode)
{
    switch (mode & NDS_PSR_MODE_MASK) {
    case NDS_MODE_FIQ: return 1u;
    case NDS_MODE_IRQ: return 2u;
    case NDS_MODE_SVC: return 3u;
    case NDS_MODE_ABT: return 4u;
    case NDS_MODE_UND: return 5u;
    default: return 0u;
    }
}

static void copy_regs(uint32_t *dst, const uint32_t *src)
{
    unsigned i;

    for (i = 0u; i < 5u; ++i) {
        dst[i] = src[i];
    }
}

static void switch_bank(nds_cpu_t *cpu, unsigned old_group,
                        unsigned new_group)
{
    if (old_group == new_group) {
        return;
    }
    if (old_group == 1u) {
        copy_regs(cpu->fiq_r8_12, &cpu->r[8]);
        copy_regs(&cpu->r[8], cpu->usr_r8_12);
    } else if (new_group == 1u) {
        copy_regs(cpu->usr_r8_12, &cpu->r[8]);
        copy_regs(&cpu->r[8], cpu->fiq_r8_12);
    }
    cpu->bank_r13[old_group] = cpu->r[13];
    cpu->bank_r14[old_group] = cpu->r[14];
    cpu->r[13] = cpu->bank_r13[new_group];
    cpu->r[14] = cpu->bank_r14[new_group];
}

void nds_cpu_reset(nds_cpu_t *cpu, uint8_t cpu_id, uint8_t is_v5te,
                   uint32_t start_pc)
{
    nds_mmu_t *mmu;

    if (cpu == NULL) {
        return;
    }
    mmu = cpu->mmu;
    memset(cpu, 0, sizeof(*cpu));
    cpu->mmu = mmu;
    cpu->cpu_id = cpu_id;
    cpu->is_v5te = is_v5te != 0u ? 1u : 0u;
    cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
    cpu->r[15] = start_pc & ~3u;
}

int nds_cpu_thumb(const nds_cpu_t *cpu)
{
    return (cpu->cpsr & NDS_PSR_T) != 0u;
}

void nds_cpu_set_cpsr(nds_cpu_t *cpu, uint32_t new_cpsr)
{
    const unsigned old_group = mode_group(cpu->cpsr);
    const unsigned new_group = mode_group(new_cpsr);

    switch_bank(cpu, old_group, new_group);
    cpu->cpsr = new_cpsr;
}

uint32_t nds_cpu_get_spsr(const nds_cpu_t *cpu)
{
    const unsigned group = mode_group(cpu->cpsr);
    return group == 0u ? cpu->cpsr : cpu->spsr_bank[group];
}

void nds_cpu_set_spsr(nds_cpu_t *cpu, uint32_t value)
{
    const unsigned group = mode_group(cpu->cpsr);
    if (group != 0u) {
        cpu->spsr_bank[group] = value;
    }
}

void nds_cpu_branch(nds_cpu_t *cpu, uint32_t target)
{
    cpu->r[15] = nds_cpu_thumb(cpu) != 0 ? (target & ~1u) : (target & ~3u);
    cpu->branched = 1u;
}

uint32_t nds_cpu_user_reg(const nds_cpu_t *cpu, unsigned reg)
{
    const unsigned group = mode_group(cpu->cpsr);

    if (reg >= 8u && reg <= 12u && group == 1u) {
        return cpu->usr_r8_12[reg - 8u];
    }
    if (reg == 13u && group != 0u) {
        return cpu->bank_r13[0];
    }
    if (reg == 14u && group != 0u) {
        return cpu->bank_r14[0];
    }
    return cpu->r[reg];
}

void nds_cpu_set_user_reg(nds_cpu_t *cpu, unsigned reg, uint32_t value)
{
    const unsigned group = mode_group(cpu->cpsr);

    if (reg >= 8u && reg <= 12u && group == 1u) {
        cpu->usr_r8_12[reg - 8u] = value;
        return;
    }
    if (reg == 13u && group != 0u) {
        cpu->bank_r13[0] = value;
        return;
    }
    if (reg == 14u && group != 0u) {
        cpu->bank_r14[0] = value;
        return;
    }
    if (reg < 16u) {
        cpu->r[reg] = value;
    }
}

static uint32_t exception_base(const nds_cpu_t *cpu)
{
    if (cpu->cpu_id == NDS_CPU_ARM9 && cpu->mmu != NULL &&
        (cpu->mmu->cp15[1] & 0x2000u) != 0u) {
        return 0xFFFF0000u;
    }
    return 0u;
}

void nds_cpu_take_exception(nds_cpu_t *cpu, uint32_t new_mode,
                            uint32_t vector, uint32_t lr)
{
    const uint32_t old_cpsr = cpu->cpsr;
    const unsigned old_group = mode_group(old_cpsr);
    const unsigned new_group = mode_group(new_mode);

    switch_bank(cpu, old_group, new_group);
    if (new_group != 0u) {
        cpu->spsr_bank[new_group] = old_cpsr;
    }
    cpu->cpsr = (old_cpsr & NDS_PSR_FLAGS_MASK) | new_mode | NDS_PSR_I;
    if (new_mode == NDS_MODE_FIQ) {
        cpu->cpsr |= NDS_PSR_F;
    }
    cpu->r[14] = lr;
    cpu->r[15] = exception_base(cpu) + vector;
    cpu->branched = 1u;
    cpu->fault = 0u;
    cpu->halted = 0u;
}

void nds_cpu_irq(nds_cpu_t *cpu, uint32_t return_address)
{
    nds_cpu_take_exception(cpu, NDS_MODE_IRQ, 0x18u, return_address + 4u);
}

void nds_cpu_fiq(nds_cpu_t *cpu, uint32_t return_address)
{
    nds_cpu_take_exception(cpu, NDS_MODE_FIQ, 0x1Cu, return_address + 4u);
}

void nds_cpu_swi(nds_cpu_t *cpu, uint32_t return_address)
{
    nds_cpu_take_exception(cpu, NDS_MODE_SVC, 0x08u, return_address);
}

void nds_cpu_undefined(nds_cpu_t *cpu, uint32_t return_address)
{
    nds_cpu_take_exception(cpu, NDS_MODE_UND, 0x04u, return_address);
}

void nds_cpu_prefetch_abort(nds_cpu_t *cpu, uint32_t return_address)
{
    nds_cpu_take_exception(cpu, NDS_MODE_ABT, 0x0Cu, return_address);
}

void nds_cpu_data_abort(nds_cpu_t *cpu, uint32_t return_address)
{
    nds_cpu_take_exception(cpu, NDS_MODE_ABT, 0x10u, return_address);
}
