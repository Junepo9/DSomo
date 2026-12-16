# Phase 1 Report — CPU, Memory, Peripherals (`v0.1.0-phase1`)

Date: 2026-12-17
Status: Phase 1 implementation and manager close-out fixes on
`agent1/phase1-cpu-bus`; PR to `main` opened after green close-out CI. No
Phase 1 tag; `v0.0.1-scaffold` is the only Phase 0 tag.

## 1. What was built

- **CPU (`core/cpu/`, C11)**: ARM9 ARMv5TE, ARM7 ARMv4T, shared ALU/PSR/
  exception logic, Thumb-1 formats 1-19; CP15/TCM state and mapping; ARM7
  rejects ARMv5TE-only and coprocessor operations.
- **Memory/peripherals**: main RAM/mirrors, shared WRAM banking via WRAMCNT
  (4 mappings), ARM7 WRAM, BIOS/palette/VRAM/OAM/ROM/SRAM, I/O merge and
  mirrors, 4 DMA channels per CPU, IRQ, 4 timers per CPU, IPC FIFO, dual-CPU
  scheduler/halt/frame timing, ROM header loader and `--trace-timing`.
- **Android JNI**: `android/jni/fd_io.{h,cpp}` provides the SAF fd reader;
  `NdsNative.nativeLoadRomFd(int fd, long size)` loads ROMs from a SAF file
  descriptor. GLES3 renderer and Java shell unchanged from Phase 0 scope.

## 2. Close-out directives

### 2.1 Scaffold tag

`v0.0.1-scaffold` pushed to `origin` at Phase 0 commit
`55c8fbdf961e6135448ada8cd4e2acd957951bd2`. No Phase 1 tag created.

### 2.2 SAF fd ROM loader and fd policy

- Added `dsomo_read_fd(int fd, uint64_t size, size_t max_size, uint8_t **out)`:
  requires `fd >= 0`, `0 < size <= max_size`, seeks to offset 0, reads exactly
  `size` bytes into a caller-freed buffer; maps EINTR retry, short read/EOF and
  seek failure to `NDS_ERR_IO`, invalid args to `NDS_ERR_INVALID_ARG`, malloc
  failure to `NDS_ERR_OUT_OF_MEMORY`.
- JNI signature diff:
  - Before: `nativeLoadRom([B)I` (`byte[]` only; no path or fd loader).
  - After: `nativeLoadRom([B)I` retained as legacy fallback, plus
    `nativeLoadRomFd(IJ)I` implemented by
    `Java_org_dsomo_nds_NdsNative_nativeLoadRomFd(JNIEnv*, jclass, jint, jlong)`.
  - `NdsNative.java`: `nativeLoadRomFd(int fd, long size)` declared alongside
    `nativeLoadRom(byte[] romData)`. No path-based JNI loader exists.
- Savestate/BIOS rule: no savestate or BIOS file-loading JNI entry exists in
  Phase 1 (savestate is schema version only; BIOS is region/flags only). Any
  future savestate/BIOS JNI loader must use the same `fd + size` contract via
  `fd_io`, never a path.

### 2.3 Opcode-class coverage table

`instructions_tested=62/62` means **62 defined opcode-class test cases**
(each registered `INSN_CASE`, all passing), not a bare number and not
exhaustive coverage of every bit pattern. Close-out additions raised the
registered cases from 58 to 62 (374 CPU checks; 228 non-CPU system checks;
602 checks total). Each case now executes multiple edge vectors.

| Opcode class | Mode | Encodings / modes covered | Cases | CPU checks |
|---|---|---|---:|---:|
| Data processing | ARM9/ARM7 ARM | 16 DP opcodes, rotate-imm, shift imm/reg, RRX, 15 conditions, S-bit/PC write, high regs | 12 | 89 |
| Multiply / long / DSP | ARM9 ARMv5TE | MUL/MLA(+S), UMULL/UMLAL/SMULL/SMLAL, CLZ, QADD/QSUB/QDADD/QDSUB, SMULxy/SMLAxy/SMULWy/SMLAWy/SMLALxy, saturation/flags edges | 7 | 31 |
| LDR/STR + SWP | ARM | LDR/STR/LDRB/STRB imm/reg pre/post up/down/wb, unaligned rotate, LDRH/STRH/LDRSB/LDRSH, LDRD/STRD imm/reg pre/post/wb, SWP/SWPB, PC load | 10 | 46 |
| LDM/STM | ARM | IA/IB/DA/DB load/store, writeback on/off, base-in-list, S-bit user-bank load/store, PC restore, S=1+W=1 deterministic encoding paths | 6 | 51 |
| Branches / interworking | ARM | B/BL +/- offsets, BX, BLX reg/imm, ARM<->Thumb, LDR-pc interworking, ARM7 BLX reject | 5 | 17 |
| PSR / exception restore | ARM | MRS CPSR/SPSR, MSR reg/imm CPSR_fc/cxsf/SPSR_fsxc, USR mask, S-bit PC and LDM PSR restore | 3 | 14 |
| Coprocessor MRC/MCR + CP15 | ARM9 (ARM7 reject) | p15 MRC/MCR c0/c1/c9, TCM base/size, p14/unallocated undefined, ARM7 no-coproc | 2 | 12 |
| SWI / undefined / version gates | ARM/ARM7 | SWI/SVC entry+SPSR, BKPT abort/undef, UDF, PLD ARM9/ARM7, CLZ/QADD/SMULBB/BLX/UMAAL gated or undefined | 5 | 24 |
| Data processing / ALU | Thumb-1 | Formats 1-4, 11, 14; imm #0/#32, register shifts, ADD/SUB, ADC/SBC, ROR, MUL, CMP/CMN/TST, logic ops, high regs | 4 | 26 |
| Load/store / stack | Thumb-1 | Formats 5-10, 12-14; reg/imm loads/stores, signed/byte/halfword, PC literal, SP-relative/#1020, PUSH/POP, LDMIA/STMIA | 5 | 37 |
| Branches / interworking | Thumb-1 | B, Bcc taken/not-taken, BX/BLX reg, BL, BLX half (ARMv5T), SWI, POP {pc}, invalid BX low bits | 3 | 27 |
| **CPU total** | | | **62** | **374** |

UMAAL is ARMv6-only: it is **not** claimed as ARMv5TE support; its encoding is
explicitly tested as undefined on ARM9 and ARM7 (with CLZ/QADD/SMULBB/BLX
version rejection). S=1+W=1 block transfers are architecturally unpredictable;
the implementation's deterministic paths are pinned by tests, while defined
S-bit (no writeback) user-bank and PSR-restore forms are covered. Non-CPU
checks cover bus/memory map, WRAM/TCM, I/O mirrors, DMA/IRQ/timers/IPC, ROM
load/reject, dual-CPU scheduler/halt/frame and trace timing.

### 2.4 LOC audit (committed source files)

No committed source file exceeds 200 LOC. Exactly at the 200-line limit:
`core/cpu/alu.c` (200, flagged for manager review if further growth is needed)
and `android/gl/gl_renderer.cpp` (200, known Phase 0 exception). Next largest:
`tests/thumb_extra_test.c` (199), `core/cpu/cpu.c` (198),
`core/cpu/thumb_branch.c` (191). No split was required.

### 2.5 ARM9 MMU Phase 2 blocker

Full ARM9 MMU page-table translation (translation tables, domains, permissions,
CP15 c1/c2/c3/c5/c6/c9 as NDS uses) is tracked as DSomo issue
https://github.com/Junepo9/DSomo/issues/1 and is a **mandatory Phase 2 entry
blocker targeting early Phase 2.6**. CP15/TCM state + direct physical map +
WRAMCNT banking are accepted for Phase 1 only.

## 3. Tests and CI

| Check | Result |
|---|---|
| `make clean && make -j4 test` | **602/602 checks**, `instructions_tested=62/62` |
| `make test-asan` (ASan+UBSan, detect_leaks=1) | **602/602 checks**, 62/62 |
| `./build/core_test --trace-timing` | 26 instructions, `total_cycles=26`, histogram `1:26` |
| CMake host build / CTest | **2/2 tests** in CI |
| CI three-ABI Gradle debug build | arm64-v8a, armeabi-v7a, x86_64 |
| CI Khronos GLES3 header check | NDK r25c `<GLES3/gl3.h>` |
| Local fallback arm64 APK | built/signed/v3 verified: 45,530 B, SHA-256 `250ef60904e88be2bd531091aa3db5f99cc29c1a9f987e3c4892a12e81e76652` |
| Device smoke test | script syntax verified; **not executed** (no device/adb) |

Prior green branch runs: https://github.com/Junepo9/DSomo/actions/runs/49895609015
(`c9a801a`) and https://github.com/Junepo9/DSomo/actions/runs/49896249953
(`6599a3b`), both jobs success; artifacts `dsomo-debug-apk` and
`host-bench-output`. Close-out HEAD run URL and artifact list are reported in
the close-out message once the branch push CI completes.

## 4. Benchmark

Host baseline (`docs/bench/baseline-interpreter.md`): ARM Cortex-A53 (MIDR
`0x410fd034`), Termux Android/aarch64, clang 21.1.8, flags `-Icore -std=c11
-O2 -g -Wall -Wextra -Wpedantic -Werror` (`make bench`), five runs: ARM mean
**5.66 MIPS**, Thumb mean **9.36 MIPS**. CI run `c9a801a` saw ~19.62 ARM /
~26.93 Thumb MIPS. Interpreted throughput is only the Phase 4/5 dynarec anchor,
not a §6 emulator-level performance claim.

## 5. Risks and boundaries

1. **MMU page tables absent until Phase 2** (mandatory blocker issue #1).
2. **On-device smoke not executed** (no adb/device); markers
   `PHASE0_JNI_LOADED`/`PHASE0_SURFACE_READY` are static/script-checked.
3. **Interpreter performance** is baseline-only; dynarec/GPU/audio later.
4. **Timing fidelity** simplified cycle counts; no prefetch/contention/waitstates.
5. **DMA coverage nuance**: ARM7 channel 3 and every timing-mode combination
   are not individually asserted.
6. **Local GLES fallback** declarations only; canonical CI proves real NDK headers.
7. **UMAAL** is explicit undefined on ARMv5TE/ARMv4T, not implemented.
8. **Phase 2 not started**; no GPU/audio/savestate implementation added.

## 6. Compatibility verdict

CPU/instruction tests, memory/peripheral tests and the ROM loader path pass on
all CI ABIs; no commercial or homebrew ROM boot has been verified yet. Device
smoke and full MMU translation remain pending Phase 2 validation.

## Weekly status (Friday 3-line)

- Done: Phase 1 CPU/bus/peripherals + close-out JNI SAF fd loader, edge-vector
  coverage (602 checks, 62/62 classes), LOC audit, MMU issue #1, baseline host
  metadata, CI, and PR to `main`.
- In progress: manager review/merge of the Phase 1 PR; on-device smoke remains
  pending Phase 2 validation.
- Blocked: full ARM9 MMU translation (issue #1, mandatory Phase 2 entry
  blocker, target early Phase 2.6); no device/adb for runtime smoke.
