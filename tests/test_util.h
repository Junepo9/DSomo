#ifndef DSOMO_TEST_UTIL_H
#define DSOMO_TEST_UTIL_H

#include <stdint.h>
#include <stdio.h>

#include "cpu/cpu.h"
#include "nds/nds.h"

extern nds_t *g_nds;
extern nds_cpu_t *g_cpu;
extern int g_arm9;
extern int g_checks;
extern int g_failures;
extern int g_insn_total;
extern int g_insn_tested;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                    \
    } while (0)

#define INSN_CASE(fn)                                                        \
    do {                                                                     \
        const int before = g_failures;                                       \
        ++g_insn_total;                                                      \
        fn();                                                                \
        if (g_failures == before) {                                          \
            ++g_insn_tested;                                                 \
        }                                                                    \
    } while (0)

/* Non-CPU system/bus/peripheral tests still count checks, not opcode classes. */
#define SYS_CASE(fn)                                                         \
    do {                                                                     \
        fn();                                                                \
    } while (0)

void t_reset_cpu(int arm9, int thumb, uint32_t pc);
void t_put32(uint32_t addr, uint32_t value);
void t_put16(uint32_t addr, uint16_t value);
uint32_t t_get32(uint32_t addr);
int t_step(void);
uint32_t t_arm_rd(uint32_t insn, uint32_t rm, uint32_t rn, uint32_t rs);
uint32_t t_thumb_rd(uint16_t insn, uint32_t rd, uint32_t rs);

void run_arm_alu_tests(void);
void run_arm_mem_tests(void);
void run_arm_misc_tests(void);
void run_arm_misc_extra_tests(void);
void run_thumb_extra_tests(void);
void run_arm_ctrl_tests(void);
void run_thumb_alu_tests(void);
void run_thumb_mem_tests(void);
void run_bus_tests(void);
void run_mmu_tests(void);
void run_peripheral_tests(void);
void run_peripheral_extra_tests(void);
void run_audio_tests(void);
void run_input_tests(void);
void run_gpu_bg_tests(void);
void run_gpu_mode_tests(void);
void run_gpu_obj_tests(void);
void run_gpu3d_tests(void);
void run_gpu3d_raster_tests(void);
void run_fb2d_tests(void);
void run_rom_tests(void);
void run_system_tests(void);
void run_arm_closeout_mul_tests(void);
void run_arm_closeout_dp_tests(void);
void run_arm_closeout_sys_tests(void);
void run_arm_closeout_mem_tests(void);
void run_arm_closeout_block_tests(void);
void run_thumb_closeout_tests(void);
int nds_run_trace_timing(void);

#endif
