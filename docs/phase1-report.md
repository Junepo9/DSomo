# Phase 1 Report — CPU, Memory, Peripherals (`v0.1.0-phase1`)

Date: 2026-12-17
Status: implementation complete, CI green on branch
`agent1/phase1-cpu-bus`; awaiting manager review and PR approval.

## 1. What was built

- **CPU core (`core/cpu/`, C11)**
  - ARM9 ARMv5TE interpreter, ARM7 ARMv4T interpreter, shared condition/ALU/
    multiply/PSR/exception logic, ARM and Thumb-1 decode/dispatch.
  - ARM data-processing, shifts/rotates, multiply/long multiply, halfword
    multiply, CLZ/QADD/QSUB/QDSUB, DSP saturation, MRS/MSR, branch/BL/BX/BLX,
    LDR/STR/PLD, halfword/signed byte, LDRD/STRD, SWP, LDM/STM stack forms,
    SWI/undefined/BKPT, CP15 access and TCM control.
  - Thumb-1 formats 1-19: shifts/add/sub, ALU, high-register/BX, PC-relative
    literal load, all register/immediate load/store, SP-relative, ADD
    PC/SP, PUSH/POP, LDMIA/STMIA, conditional/unconditional branch, SWI,
    long BL and ARMv5T BLX.
  - CP15/MMU/TCM model: ARM9 ID/cache/TCM registers, SCTLR enable bit,
    ITCM/DTCM base+size decode and bus mapping; ARM7 has no CP15.
  - No mutable globals; all state lives in `nds_t`/CPU contexts.
- **Memory map and bus (`core/bus/`, `core/mmu/`)**
  - Main RAM 4 MB with ARM9 mirroring at `0x03000000`/`0x03008000`,
    shared WRAM bank mapping via WRAMCNT (all four mappings), ARM7 WRAM
    64 KB and mirrors, BIOS regions, palette, VRAM, OAM, ROM and SRAM.
  - I/O register block, byte/halfword/word merge, DISPSTAT/VCOUNT/KEYINPUT,
    WRAMCNT, power control, bus-width/mirror handling, timer I/O.
- **Peripherals and system (`core/dma/`, `core/irq/`, `core/timer/`, `core/ipc/`, `core/nds/`)**
  - Four DMA channels per CPU with immediate/VBlank/HBlank triggers,
    source/destination control, repeat/reload, 16/32-bit transfers and fill;
    independent IRQ controller per CPU; four timers per CPU with prescaler/
    overflow/IRQ; IPC FIFO; dual-CPU step scheduling, halt/wake, IRQ exception
    entry, frame timing and VBlank/HBlank state.
  - ROM loader: header parse/validation, ARM9/ARM7 segment bounds, RAM-copy
    and entry setup, ROM mapped at `0x08000000`; corrupt/short ROM returns
    `NDS_ERR_BAD_ROM` and preserves failure state cleanly.
- **Tests, benchmark, smoke and CI**
  - `tests/` split into focused files (all ≤200 LOC); `core_test` now runs
    420 checks and 58 instrumented instruction/system cases with
    `instructions_tested=<n>/<total>` output.
  - `--trace-timing` prints per-instruction trace and cycle histogram.
  - `bench/core_bench.c` + `make bench`; baseline documented in
    `docs/bench/baseline-interpreter.md`.
  - Phase 0 smoke markers added: `PHASE0_JNI_LOADED` (`MainActivity`) and
    `PHASE0_SURFACE_READY` (`NdsSurfaceView`) under tag `NDS-Emu`;
    `scripts/smoke-android.sh` and `docs/phase1-smoke.md`.
  - `.github/workflows/ci.yml` replaces `phase0.yml`: host tests, ASan/UBSan,
    bench, trace, CMake/CTest/bench, three-ABI Gradle build, Khronos GLES3
    header assertion, APK ABI verification, artifact upload.
  - `extern "C"` guards added to all 22 core headers for the C++17 JNI link.

### File tree diff vs Phase 0 (`55c8fdb`)

```
A .github/workflows/ci.yml; D .github/workflows/phase0.yml
M CMakeLists.txt, Makefile, README.md
M android/app/build.gradle, android/audio/README.md
M android/ui/org/dsomo/nds/{MainActivity,NdsSurfaceView}.java
M scripts/build-android-debug.sh; A scripts/smoke-android.sh
A bench/core_bench.c
A docs/bench/baseline-interpreter.md, docs/phase1-smoke.md
M core/bus/bus.c, bus.h; A core/bus/{bus_internal.h,bus_io,bus_map,bus_phys,
    bus_timer_io}.c
A core/cpu/{cpu.c,cpu.h,cpu_step.c,alu.c,alu.h,arm.c,arm_alu.c,arm_block.c,
    arm_cp15.c,arm_extra.c,arm_internal.h,arm_mem.c,arm_mul.c,arm_psr.c,
    thumb.c,thumb_alu.c,thumb_branch.c,thumb_mem.c}
M core/cpu/{arm7.c,arm7.h,arm9.c,arm9.h}
A core/dma/{dma.c,dma.h}, core/ipc/{ipc.c,ipc.h}, core/irq/{irq.c,irq.h}
A core/timer/{timer.c,timer.h}, core/nds/{nds_frame.c,nds_internal.h,
    scheduler.h}
M core/nds/nds.c, nds.h; core/mmu/mmu.c, mmu.h; core/cart/cart.c, cart.h
M core/audio/audio.{c,h}, core/bios/bios.h, core/gpu/gpu.h,
    core/input/input.h, core/rtc/rtc.h, core/savestate/savestate.h
A tests/{arm_alu,arm_ctrl,arm_extra,arm_mem,arm_misc,bus,peripheral,
    peripheral_extra,rom,system,thumb,thumb_extra,trace}_test.c
A tests/{test_util.c,test_util.h}; M tests/core_test.c
```

No core/test/bench source exceeds 200 LOC (largest: `tests/thumb_extra_test.c`
199, `core/cpu/cpu.c`/`alu.c` 198).

## 2. Test results

| Check | Result |
|---|---|
| `make test` | **420/420 checks passed**, `instructions_tested=58/58` |
| `make test-asan` (ASan+UBSan) | **420/420 checks passed**, 58/58 |
| `./build/core_test --trace-timing` | 26 instructions, `total_cycles=26`, histogram `1:26` |
| CMake host build / CTest | **2/2 tests passed** in CI |
| CI three-ABI Gradle debug build | **SUCCESS**, arm64-v8a/armeabi-v7a/x86_64 |
| CI Khronos GLES3 header check | passed (NDK r25c `<GLES3/gl3.h>`) |
| Local fallback arm64 APK | built, signed, `apksigner verify` v3 passed |
| Device smoke test | script syntax verified; **not executed** (no device/adb) |

Test groups cover ARM/Thumb ALU and flags, shifts/rotates, multiply/DSP,
single/halfword/doubleword/block/swap memory, PC loads, CP15, exception paths,
Thumb formats and BL/BLX, all four WRAM mappings, TCM bus, I/O mirrors,
DMA channels/modes, IRQ, timers, IPC FIFO, ROM load/corrupt rejection,
dual-CPU scheduler/halt/IRQ, frame scheduling and trace timing.
`instructions_tested` counts the 58 instrumented `INSN_CASE` groups that
execute without a failed check; it is not a claim of exhaustive enumeration
of every bit pattern in the ARM/Thumb encoding space.

Local fallback artifact (gitignored):
`android/build-local/DSomo-0.1.0-phase1-debug-arm64.apk`
- Size 45,530 bytes; SHA-256
  `ae1b257e4774122f3b95f6f4dc137fea5170d2dbb2ef514659160384814736aa`
- Contains `AndroidManifest.xml`, `classes.dex`, `resources.arsc`,
  `lib/arm64-v8a/libdsomo.so`; built with local GLES3 fallback declarations.

## 3. Benchmark numbers vs §6 targets

Host baseline (Termux Android/aarch64, clang 21.1.8, `-O2`), five runs:
ARM9 ARM-mode loop mean **5.66 MIPS** (5.41–5.75), Thumb-1 loop mean
**9.36 MIPS** (9.20–9.47). CI Ubuntu run at `c9a801a`: **19.62 ARM MIPS**
and **26.93 Thumb MIPS** for 10,000,000 instructions.
The §6 real-time/DraStic-class target depends on the Phase 5/6 dynarec and
GPU/audio pipeline; this interpreter baseline makes regressions visible but
does not claim emulator-level §6 performance yet. Details and reproduce
command are in `docs/bench/baseline-interpreter.md`.

## 4. Compatibility matrix status

- **CPU**: instruction-level unit coverage across ARMv5TE/v4T and Thumb-1;
  ARM7 correctly rejects ARMv5-only operations. No reliance on external
  emulator code or generated tables beyond committed C sources.
- **Memory/peripherals**: all four WRAMCNT mappings, ARM9 WRAM mirroring,
  TCM region mapping, I/O registers, dual IRQ/timer/DMA blocks, IPC FIFO,
  halt/IRQ scheduling and ROM header loading tested.
- **Not yet emulated (out of Phase 1 scope)**: 2D/3D GPU rendering, audio
  mixing/AAudio, full savestate serialization, RTC calendar, BIOS firmware
  execution, cartridge backup persistence, dynamic recompiler.
- **Compatibility verdict**: no commercial or homebrew ROM boot has been
  verified yet; Phase 1 is validated by synthetic instruction/system tests
  and the ROM loader path only.

## 5. Known bugs / risks

1. **MMU page tables not walked.** CP15 registers and TCM region mapping are
   implemented, but ARM9 virtual-to-physical page-table translation and
   domain/access permissions are not; accesses use the direct physical map.
   This is the main Phase 1 scope risk for titles that enable the MMU.
2. **No on-device smoke run.** CI builds and verifies the three-ABI APK with
   real NDK Khronos headers, but no emulator/device logcat run has executed
   `scripts/smoke-android.sh`; markers are statically checked only.
3. **Interpreter performance.** Host MIPS is baseline-only and far below the
   §6 target until dynarec/GPU/audio phases land.
4. **Timing fidelity.** Instruction cycle counts are simplified
   (1-cycle default, 2-cycle IRQ/CP15, branch/memory approximations);
   bus contention, prefetch and cartridge waitstates are not modeled.
5. **DMA coverage nuance.** Shared four-channel DMA engine is implemented per
   CPU and tests exercise all channels/modes on ARM9 plus ARM7 channels 0–2
   immediate/16-bit; ARM7 channel 3 and every timing-mode combination are not
   individually asserted.
6. **Local GLES fallback.** The fallback APK uses minimal local GLES3
   declarations; canonical CI is the proof of real Khronos header compilation.
7. **ROM loading path** still copies through a Java `byte[]`; streaming/SAF
   paging remains for a later phase.
8. **No PR/tag yet.** Tag `v0.0.1-scaffold` remains local; `v0.1.0-phase1`
   tag not created pending sign-off.

## 6. Blockers

- No code/CI blocker for Phase 1: branch CI run is green on all 3 ABIs.
- **Verification gap:** on-device smoke and runtime GL/audio behavior require
  a connected Android device/emulator; unavailable in this environment.
- **Scope decision needed:** confirm whether CP15/TCM state+mapping is
  sufficient for Phase 1 or full ARM9 MMU page-table translation is required
  before merge. Also confirm Agent 2 file-scope collision status (no Agent 2
  declaration has been received).
- **Approval gate:** PR to `main` will not be opened until manager reviews
  this report and confirms CI/scope acceptance.

## CI run and artifacts

- Run: https://github.com/Junepo9/DSomo/actions/runs/49895609015
  (head `c9a801a`, `CI`, both jobs success).
- Artifacts:
  - `dsomo-debug-apk` (96,750 bytes, id 17043568883):
    https://github.com/Junepo9/DSomo/actions/runs/49895609015/artifacts/17043568883
    (contains `lib/arm64-v8a/libdsomo.so` 88,384 B,
    `lib/armeabi-v7a/libdsomo.so` 51,700 B,
    `lib/x86_64/libdsomo.so` 83,520 B).
  - `host-bench-output` (504 bytes, id 17044872073):
    https://github.com/Junepo9/DSomo/actions/runs/49895609015/artifacts/17044872073

## Weekly status (Friday 3-line)

- Done: Phase 1 ARM9/ARM7/Thumb-1 interpreters, memory map/WRAM/TCM, DMA,
  IRQ, timers, IPC, dual-CPU scheduling, ROM loader, 420-check tests,
  cycle/trace timing, benchmark baseline, smoke script/markers and CI.
- In progress: awaiting manager scope review (MMU page-table question) and
  on-device smoke execution; PR to `main` not yet opened.
- Blocked: no device/adb for runtime smoke; Agent 2 scope not declared.
