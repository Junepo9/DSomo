CC ?= cc
CFLAGS ?= -std=c11 -O2 -g -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Icore
BUILD_DIR ?= build

CORE_SOURCES := \
	core/nds/nds.c \
	core/nds/nds_frame.c \
	core/cpu/cpu.c \
	core/cpu/cpu_step.c \
	core/cpu/alu.c \
	core/cpu/arm.c \
	core/cpu/arm_alu.c \
	core/cpu/arm_block.c \
	core/cpu/arm_cp15.c \
	core/cpu/arm_extra.c \
	core/cpu/arm_mem.c \
	core/cpu/arm_mul.c \
	core/cpu/arm_psr.c \
	core/cpu/arm9.c \
	core/cpu/arm7.c \
	core/cpu/thumb.c \
	core/cpu/thumb_alu.c \
	core/cpu/thumb_branch.c \
	core/cpu/thumb_mem.c \
	core/mmu/mmu.c \
	core/mmu/mmu_translate.c \
	core/bus/bus.c \
	core/bus/bus_map.c \
	core/bus/bus_access.c \
	core/bus/bus_phys.c \
	core/bus/bus_io.c \
	core/bus/bus_io_word.c \
	core/bus/bus_timer_io.c \
	core/irq/irq.c \
	core/timer/timer.c \
	core/dma/dma.c \
	core/ipc/ipc.c \
	core/gpu/gpu.c \
	core/gpu/gpu_io.c \
	core/gpu/gpu_bg.c \
	core/gpu/gpu_bg_affine.c \
	core/gpu/gpu_obj.c \
	core/gpu/gpu_effects.c \
	core/gpu/gpu_compose.c \
	core/gpu/gpu_render.c \
	core/gpu/gpu3d_state.c \
	core/gpu/gpu3d_matrix.c \
	core/gpu/gpu3d_cmd.c \
	core/gpu/gpu3d_vert.c \
	core/gpu/gpu3d_shade.c \
	core/gpu/gpu_tex.c \
	core/gpu/gpu3d_cache.c \
	core/gpu/gpu3d_raster.c \
	core/gpu/gpu3d_render.c \
	core/audio/audio.c \
	core/audio/audio_io.c \
	core/audio/audio_adpcm.c \
	core/audio/audio_mix.c \
	core/audio/audio_resample.c \
	core/cart/cart.c \
	core/input/input.c \
	core/input/touch_spi.c \
	core/rtc/rtc.c \
	core/bios/bios.c \
	core/savestate/savestate.c

TEST_SOURCES := \
	tests/core_test.c \
	tests/test_util.c \
	tests/arm_alu_test.c \
	tests/arm_mem_test.c \
	tests/arm_misc_test.c \
	tests/arm_extra_test.c \
	tests/arm_ctrl_test.c \
	tests/arm_closeout_mul_test.c \
	tests/arm_closeout_dp_test.c \
	tests/arm_closeout_sys_test.c \
	tests/arm_closeout_mem_test.c \
	tests/arm_closeout_block_test.c \
	tests/thumb_test.c \
	tests/thumb_extra_test.c \
	tests/thumb_closeout_test.c \
	tests/bus_test.c \
	tests/mmu_test.c \
	tests/peripheral_test.c \
	tests/peripheral_extra_test.c \
	tests/rom_test.c \
	tests/input_test.c \
	tests/audio_test.c \
	tests/gpu_bg_test.c \
	tests/gpu_obj_test.c \
	tests/gpu3d_test.c \
	tests/gpu3d_raster_test.c \
	tests/fb2d_test.c \
	tests/gpu_mode_test.c \
	tests/system_test.c \
	tests/trace_test.c
CORE_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(CORE_SOURCES))
TEST_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(TEST_SOURCES))
TEST_BINARY := $(BUILD_DIR)/core_test
BENCH_BINARY := $(BUILD_DIR)/core_bench
ASAN_BINARY ?= build-asan/core_test

.PHONY: all test test-asan bench clean

all: $(TEST_BINARY) $(BENCH_BINARY)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TEST_BINARY): $(CORE_OBJECTS) $(TEST_OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@

$(BENCH_BINARY): $(CORE_OBJECTS) $(BUILD_DIR)/bench/core_bench.o
	$(CC) $(CFLAGS) $^ -o $@

test: $(TEST_BINARY)
	$(TEST_BINARY)

bench: $(BENCH_BINARY)
	$(BENCH_BINARY)

test-asan:
	@mkdir -p build-asan
	$(CC) $(CPPFLAGS) -std=c11 -O1 -g -Wall -Wextra -Wpedantic -Werror \
		-fsanitize=address,undefined -fno-omit-frame-pointer \
		$(CORE_SOURCES) $(TEST_SOURCES) -o $(ASAN_BINARY)
	env ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 $(ASAN_BINARY)

clean:
	rm -rf build build-asan build-host
