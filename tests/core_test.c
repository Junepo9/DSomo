#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"
#include "nds/nds.h"
#include "savestate/savestate.h"

static void test_lifecycle_and_framebuffer(void)
{
    nds_t *nds = g_nds;
    const uint32_t *fb;
    uint32_t i;
    int all_black = 1;

    fb = nds_get_framebuffer(nds);
    CHECK(fb != NULL);
    CHECK(nds->gpu.width == 256u);
    CHECK(nds->gpu.height == 384u);
    CHECK(nds->frame_count == 0u);
    CHECK(nds->bus.main_ram != NULL);
    CHECK(nds->bus.shared_wram != NULL);
    CHECK(nds->bus.arm7_wram != NULL);
    CHECK(nds->bus.main_ram[0] == 0u);
    CHECK(nds->bus.main_ram[NDS_MAIN_RAM_SIZE - 1u] == 0u);
    if (fb != NULL) {
        for (i = 0; i < NDS_FRAMEBUFFER_PIXELS; ++i) {
            if (fb[i] != NDS_OPAQUE_BLACK) {
                all_black = 0;
                break;
            }
        }
    }
    CHECK(all_black);
    nds_reset(nds);
    CHECK(nds_run_frame(nds) == NDS_OK);
    CHECK(nds->frame_count == 1u);
    CHECK(nds->gpu.frames_presented == 1u);
    CHECK(nds_run_frame(NULL) == NDS_ERR_INVALID_ARG);
    nds_reset(nds);
    CHECK(nds->frame_count == 0u);
    CHECK(nds->gpu.frames_presented == 0u);
    CHECK(nds_get_framebuffer(nds)[0] == NDS_OPAQUE_BLACK);
}

static void test_rom_argument_validation(void)
{
    static const uint8_t tiny_rom[16] = {0};
    CHECK(nds_load_rom(NULL, tiny_rom, sizeof(tiny_rom)) ==
          NDS_ERR_INVALID_STATE);
    CHECK(nds_load_rom(g_nds, NULL, 0u) == NDS_ERR_INVALID_ARG);
    CHECK(nds_load_rom(g_nds, tiny_rom, 0u) == NDS_ERR_INVALID_ARG);
    CHECK(nds_load_rom(g_nds, tiny_rom, sizeof(tiny_rom)) ==
          NDS_ERR_BAD_ROM);
}

static void test_input(void)
{
    CHECK(nds_set_input(g_nds, NDS_KEY_A | NDS_KEY_LEFT, 100u, 80u, 1u) ==
          NDS_OK);
    CHECK(g_nds->input.keys == (NDS_KEY_A | NDS_KEY_LEFT));
    CHECK(g_nds->input.touch_down == 1u);
    CHECK(g_nds->input.touch_x == 100u);
    CHECK(g_nds->input.touch_y == 80u);
    CHECK(nds_set_input(g_nds, 0u, 0u, 0u, 0u) == NDS_OK);
    CHECK(g_nds->input.keys == 0u);
    CHECK(g_nds->input.touch_down == 0u);
    CHECK(nds_set_input(g_nds, 0u, 256u, 0u, 1u) == NDS_ERR_INVALID_ARG);
    CHECK(nds_set_input(g_nds, 0u, 0u, 192u, 1u) == NDS_ERR_INVALID_ARG);
    CHECK(nds_set_input(g_nds, 0u, 256u, 192u, 0u) == NDS_OK);
    CHECK(nds_set_input(NULL, 0u, 0u, 0u, 0u) == NDS_ERR_INVALID_STATE);
}

static void test_stack_context_and_schema(void)
{
    nds_t stack_ctx;
    CHECK(nds_init(&stack_ctx) == NDS_OK);
    CHECK(stack_ctx.magic != 0u);
    if (stack_ctx.magic != 0u) {
        CHECK(nds_run_frame(&stack_ctx) == NDS_OK);
        CHECK(nds_get_framebuffer(&stack_ctx) != NULL);
        nds_shutdown(&stack_ctx);
        CHECK(stack_ctx.gpu.framebuffer == NULL);
        CHECK(nds_run_frame(&stack_ctx) == NDS_ERR_INVALID_ARG);
    }
    CHECK(nds_init(NULL) == NDS_ERR_INVALID_ARG);
    CHECK(nds_savestate_schema_version() == NDS_SAVESTATE_SCHEMA_VERSION);
}

static void test_multiple_instances(void)
{
    nds_t *a = nds_create();
    nds_t *b = nds_create();
    CHECK(a != NULL);
    CHECK(b != NULL);
    if (a != NULL && b != NULL) {
        CHECK(a != b);
        CHECK(a->gpu.framebuffer != b->gpu.framebuffer);
        CHECK(a->bus.main_ram != b->bus.main_ram);
        CHECK(nds_set_input(a, NDS_KEY_A, 0u, 0u, 0u) == NDS_OK);
        CHECK(a->input.keys == NDS_KEY_A);
        CHECK(b->input.keys == 0u);
    }
    nds_destroy(a);
    nds_destroy(b);
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--trace-timing") == 0) {
        return nds_run_trace_timing();
    }
    g_nds = nds_create();
    if (g_nds == NULL) {
        fprintf(stderr, "core_test: failed to create context\n");
        return EXIT_FAILURE;
    }
    test_lifecycle_and_framebuffer();
    test_rom_argument_validation();
    test_input();
    test_stack_context_and_schema();
    test_multiple_instances();
    run_arm_alu_tests();
    run_arm_mem_tests();
    run_arm_misc_tests();
    run_arm_misc_extra_tests();
    run_arm_ctrl_tests();
    run_arm_closeout_mul_tests();
    run_arm_closeout_dp_tests();
    run_arm_closeout_sys_tests();
    run_arm_closeout_mem_tests();
    run_arm_closeout_block_tests();
    run_thumb_alu_tests();
    run_thumb_mem_tests();
    run_thumb_extra_tests();
    run_thumb_closeout_tests();
    run_bus_tests();
    run_mmu_tests();
    run_peripheral_tests();
    run_peripheral_extra_tests();
    run_input_tests();
    run_audio_tests();
    run_gpu_bg_tests();
    run_gpu_mode_tests();
    run_gpu_obj_tests();
    run_gpu3d_tests();
    run_gpu3d_raster_tests();
    run_fb2d_tests();
    run_rom_tests();
    run_system_tests();
    nds_destroy(g_nds);
    printf("core_test: %d checks, instructions_tested=%d/%d\n",
           g_checks, g_insn_tested, g_insn_total);
    if (g_failures == 0) {
        printf("core_test: %d checks passed\n", g_checks);
        return EXIT_SUCCESS;
    }
    fprintf(stderr, "core_test: %d of %d checks failed\n", g_failures,
            g_checks);
    return EXIT_FAILURE;
}
