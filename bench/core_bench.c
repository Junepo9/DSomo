#define _POSIX_C_SOURCE 199309L

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "bus/bus.h"
#include "nds/nds.h"

static double now_seconds(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static int run_workload(nds_t *nds, int thumb, uint64_t steps)
{
    nds_cpu_t *cpu = &nds->arm9.cpu;
    uint64_t i;

    nds_arm9_reset(&nds->arm9);
    cpu->r[15] = UINT32_C(0x02000000);
    cpu->r[3] = UINT32_C(0x02000100);
    if (thumb != 0) {
        cpu->cpsr |= NDS_PSR_T;
        nds_bus_write16(nds, 1, UINT32_C(0x02000000), 0x3001u);
        nds_bus_write16(nds, 1, UINT32_C(0x02000002), 0x4041u);
        nds_bus_write16(nds, 1, UINT32_C(0x02000004), 0x681Au);
        nds_bus_write16(nds, 1, UINT32_C(0x02000006), 0xE7FBu);
    } else {
        nds_bus_write32(nds, 1, UINT32_C(0x02000000), 0xE2800001u);
        nds_bus_write32(nds, 1, UINT32_C(0x02000004), 0xE0211000u);
        nds_bus_write32(nds, 1, UINT32_C(0x02000008), 0xE5932000u);
        nds_bus_write32(nds, 1, UINT32_C(0x0200000C), 0xEAFFFFFBu);
    }
    for (i = 0u; i < steps; ++i) {
        (void)nds_cpu_step(nds, cpu);
    }
    return 0;
}

int main(int argc, char **argv)
{
    uint64_t steps = UINT64_C(10000000);
    nds_t *nds;
    double t0;
    double elapsed;
    double mips;

    if (argc > 1) {
        steps = strtoull(argv[1], NULL, 0);
    }
    if (steps == 0u) {
        fprintf(stderr, "usage: core_bench [steps]\n");
        return EXIT_FAILURE;
    }
    nds = nds_create();
    if (nds == NULL) {
        fprintf(stderr, "core_bench: failed to create context\n");
        return EXIT_FAILURE;
    }
    (void)run_workload(nds, 0, 10000u);
    t0 = now_seconds();
    (void)run_workload(nds, 0, steps);
    elapsed = now_seconds() - t0;
    mips = (double)steps / elapsed / 1e6;
    printf("core_bench: ARM9 interpreter, %llu instructions in %.6fs = %.2f MIPS\n",
           (unsigned long long)steps, elapsed, mips);
    (void)run_workload(nds, 1, 10000u);
    t0 = now_seconds();
    (void)run_workload(nds, 1, steps);
    elapsed = now_seconds() - t0;
    mips = (double)steps / elapsed / 1e6;
    printf("core_bench: Thumb-1 interpreter, %llu instructions in %.6fs = %.2f MIPS\n",
           (unsigned long long)steps, elapsed, mips);
    nds_destroy(nds);
    return EXIT_SUCCESS;
}
