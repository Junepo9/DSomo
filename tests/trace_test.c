#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

int nds_run_trace_timing(void)
{
    uint8_t *rom = (uint8_t *)calloc(1u, 0x400u);
    nds_t *nds;
    uint32_t hist[16];
    uint64_t total_cycles = 0u;
    unsigned i;

    if (rom == NULL) {
        return EXIT_FAILURE;
    }
    memcpy(rom + 0x0Cu, "TRAC", 4u);
    put_le32(rom + 0x20u, 0x200u);
    put_le32(rom + 0x24u, 0x08000200u);
    put_le32(rom + 0x28u, 0x08000200u);
    put_le32(rom + 0x2Cu, 0x100u);
    put_le32(rom + 0x30u, 0x300u);
    put_le32(rom + 0x34u, 0x08000300u);
    put_le32(rom + 0x38u, 0x08000300u);
    put_le32(rom + 0x3Cu, 0x100u);
    /* ARM9 loop at ROM offset 0x200 (address 0x08000200):
       0x200 ADD r0,r0,#1
       0x204 CMP r0,#8
       0x208 BNE 0x200
       0x20C B 0x20C */
    put_le32(rom + 0x200u, 0xE2800001u);
    put_le32(rom + 0x204u, 0xE3500008u);
    put_le32(rom + 0x208u, 0x1AFFFFFCu);
    put_le32(rom + 0x20Cu, 0xEAFFFFFEu);
    /* ARM7 loop at ROM offset 0x300: B 0x300 */
    put_le32(rom + 0x300u, 0xEAFFFFFEu);
    nds = nds_create();
    if (nds == NULL) {
        free(rom);
        return EXIT_FAILURE;
    }
    if (nds_load_rom(nds, rom, 0x400u) != NDS_OK) {
        free(rom);
        nds_destroy(nds);
        return EXIT_FAILURE;
    }
    free(rom);
    nds->arm9.cpu.r[15] = 0x08000200u;
    nds->arm9.cpu.cpsr = NDS_MODE_SYS | NDS_PSR_I | NDS_PSR_F;
    nds->arm7.cpu.halted = 1u;
    memset(hist, 0, sizeof(hist));
    printf("trace-timing: ARM9 small ROM (cycle counts)\n");
    for (i = 0u; i < 26u; ++i) {
        const uint32_t pc = nds->arm9.cpu.r[15];
        const uint32_t cycles = nds_cpu_step(nds, &nds->arm9.cpu);
        printf("  %2u: pc=0x%08X insn=0x%08X cycles=%u\n",
               i, pc, nds_bus_read32(nds, 1, pc), cycles);
        total_cycles += cycles;
        if (cycles < 16u) {
            ++hist[cycles];
        }
    }
    printf("trace-timing: total_cycles=%llu\n",
           (unsigned long long)total_cycles);
    printf("trace-timing: histogram (cycles:count):");
    for (i = 0u; i < 16u; ++i) {
        if (hist[i] != 0u) {
            printf(" %u:%u", i, hist[i]);
        }
    }
    printf("\n");
    nds_destroy(nds);
    return EXIT_SUCCESS;
}
