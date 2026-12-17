cmake_minimum_required(VERSION 3.22)
project(dsomo LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DSOMO_BUILD_TESTS "Build the host core_test executable" ON)
option(DSOMO_BUILD_BENCH "Build the host core_bench executable" ON)
option(DSOMO_SANITIZE "Enable ASan/UBSan on host builds" OFF)

set(DSOMO_CORE_SOURCES
    core/nds/nds.c
    core/nds/nds_frame.c
    core/cpu/cpu.c
    core/cpu/cpu_step.c
    core/cpu/alu.c
    core/cpu/arm.c
    core/cpu/arm_alu.c
    core/cpu/arm_block.c
    core/cpu/arm_cp15.c
    core/cpu/arm_extra.c
    core/cpu/arm_mem.c
    core/cpu/arm_mul.c
    core/cpu/arm_psr.c
    core/cpu/arm9.c
    core/cpu/arm7.c
    core/cpu/thumb.c
    core/cpu/thumb_alu.c
    core/cpu/thumb_branch.c
    core/cpu/thumb_mem.c
    core/mmu/mmu.c
    core/mmu/mmu_translate.c
    core/bus/bus.c
    core/bus/bus_map.c
    core/bus/bus_access.c
    core/bus/bus_phys.c
    core/bus/bus_io.c
    core/bus/bus_io_word.c
    core/bus/bus_timer_io.c
    core/irq/irq.c
    core/timer/timer.c
    core/dma/dma.c
    core/ipc/ipc.c
    core/gpu/gpu.c
    core/gpu/gpu_io.c
    core/gpu/gpu_bg.c
    core/gpu/gpu_bg_affine.c
    core/gpu/gpu_obj.c
    core/gpu/gpu_effects.c
    core/gpu/gpu_compose.c
    core/gpu/gpu_render.c
    core/gpu/gpu3d_state.c
    core/gpu/gpu3d_matrix.c
    core/gpu/gpu3d_cmd.c
    core/gpu/gpu3d_vert.c
    core/gpu/gpu3d_shade.c
    core/gpu/gpu_tex.c
    core/gpu/gpu3d_cache.c
    core/gpu/gpu3d_raster.c
    core/gpu/gpu3d_render.c
    core/audio/audio.c
    core/audio/audio_io.c
    core/audio/audio_adpcm.c
    core/audio/audio_mix.c
    core/audio/audio_resample.c
    core/cart/cart.c
    core/input/input.c
    core/input/touch_spi.c
    core/rtc/rtc.c
    core/bios/bios.c
    core/savestate/savestate.c
)

add_library(dsomo_core STATIC ${DSOMO_CORE_SOURCES})
target_include_directories(dsomo_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dsomo_core PRIVATE
        -Wall -Wextra -Wpedantic -Werror)
    if(DSOMO_SANITIZE AND NOT ANDROID)
        target_compile_options(dsomo_core PUBLIC
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dsomo_core PUBLIC
            -fsanitize=address,undefined)
    endif()
endif()

if(ANDROID)
    add_library(dsomo SHARED
        android/jni/nds_jni.cpp
        android/jni/fd_io.cpp
        android/jni/jni_state.cpp
        android/jni/frame_buffer.cpp
        android/jni/gl_jni.cpp
        android/gl/gl_renderer.cpp
        android/input/input_queue.cpp
        android/audio/audio_ring.cpp
        android/audio/audio_output.cpp
        android/audio/audio_output_aaudio.cpp
        android/audio/audio_output_opensl.cpp
    )
    target_include_directories(dsomo PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/android/jni
        ${CMAKE_CURRENT_SOURCE_DIR}/android/gl
        ${CMAKE_CURRENT_SOURCE_DIR}/android/input
        ${CMAKE_CURRENT_SOURCE_DIR}/android/audio)
    target_compile_options(dsomo PRIVATE
        -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fvisibility=hidden)
    target_compile_definitions(dsomo PRIVATE NDS_LOG_TAG="NDS-Emu")
    target_link_libraries(dsomo PRIVATE dsomo_core GLESv3 EGL log aaudio OpenSLES)
else()
    set(DSOMO_TEST_SOURCES
        tests/core_test.c
        tests/test_util.c
        tests/arm_alu_test.c
        tests/arm_mem_test.c
        tests/arm_misc_test.c
        tests/arm_extra_test.c
        tests/arm_ctrl_test.c
        tests/arm_closeout_mul_test.c
        tests/arm_closeout_dp_test.c
        tests/arm_closeout_sys_test.c
        tests/arm_closeout_mem_test.c
        tests/arm_closeout_block_test.c
        tests/thumb_test.c
        tests/thumb_extra_test.c
        tests/thumb_closeout_test.c
        tests/bus_test.c
        tests/mmu_test.c
        tests/peripheral_test.c
        tests/peripheral_extra_test.c
        tests/rom_test.c
        tests/input_test.c
        tests/audio_test.c
        tests/gpu_bg_test.c
        tests/gpu_obj_test.c
    tests/gpu3d_test.c
    tests/gpu3d_raster_test.c
    tests/fb2d_test.c
        tests/gpu_mode_test.c
        tests/system_test.c
        tests/trace_test.c
    )
    if(DSOMO_BUILD_TESTS)
        enable_testing()
        add_executable(core_test ${DSOMO_TEST_SOURCES})
        target_link_libraries(core_test PRIVATE dsomo_core)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(core_test PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME core_test COMMAND core_test)
        add_test(NAME core_trace_timing COMMAND core_test --trace-timing)
        add_executable(dsomo_queue_test
            tests/android_queues_test.cpp
            android/audio/audio_ring.cpp
            android/input/input_queue.cpp
        )
        target_include_directories(dsomo_queue_test PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/android/audio
            ${CMAKE_CURRENT_SOURCE_DIR}/android/input)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(dsomo_queue_test PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME dsomo_queue_test COMMAND dsomo_queue_test)
    endif()
    if(DSOMO_BUILD_BENCH)
        add_executable(core_bench bench/core_bench.c)
        target_link_libraries(core_bench PRIVATE dsomo_core)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(core_bench PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
    endif()
endif()
