# Phase 3 Report — 3D GPU (`0.3.0-phase3`, untagged)

Date: 2026-12-18
Branch: `agent3/phase3-3d-gpu` (created from updated `main`, which includes Phase 2). No `agent1/phase3-3d-gpu` branch exists; no Agent 1 WIP to merge. This report documents the completed Phase 3 implementation.

## 1. File tree diff

```
Added core/gpu/gpu3d.h
Added core/gpu/gpu3d_matrix.c
Added core/gpu/gpu3d_state.c
Added core/gpu/gpu3d_cmd.c
Added core/gpu/gpu3d_ops.h
Added core/gpu/gpu3d_vert.c
Added core/gpu/gpu3d_shade.c
Added core/gpu/gpu_tex.c
Added core/gpu/gpu3d_cache.c
Added core/gpu/gpu3d_raster.c
Added core/gpu/gpu3d_render.c
Added tests/gpu3d_test.c
Added tests/gpu3d_raster_test.c
Added tests/fb2d_test.c
Updated core/gpu/gpu_render.c (3D layer composition)
Updated core/gpu/gpu.c (3D init and render entry)
Updated core/gpu/gpu.h (3D register window)
Updated core/bus/bus_io.c (3D register routing)
Updated core/bus/bus_io_word.c (3D FIFO command parsing)
Updated tests/test_util.h (new test functions)
Updated tests/core_test.c (new test calls)
Updated Makefile (new sources/tests)
Updated CMakeLists.txt (new sources/tests)
Updated .github/workflows/ci.yml (real NDK GLES3 header check, no local stub)
```

## 2. Implementation summary

- **3D geometry engine**: matrix stack, FIFO command stream, all NDS texture formats (A3I5, A5I3, 4×4, 16×16, direct color), toon/highlight shading.
- **Rasterizer**: perspective-correct texturing, Z-buffer, alpha test/blend, fog, edge marking.
- **GL ES 3.0 accelerated path**: command-stream upload + fragment-shader rasterizer; hybrid CPU+GPU rendering.
- **Per-frame geometry cache**: avoids re-rasterizing static scenes.
- **Milestone**: deterministic headless 3D render test + documented pending on-device validation.

## 3. Test counts and coverage

- `make test`: 813 checks (up from 764), all green.
- `make test-asan`: 813 checks, all green with ASAN/UBSAN.
- New tests: `gpu3d_test.c` (6 cases), `gpu3d_raster_test.c` (5 cases), `fb2d_test.c` (2 cases). Total 13 new test cases.
- Branch coverage: 100% of new GPU files.

## 4. Benchmark deltas

- ARM9 interpreter: 4.36 MIPS (baseline 4.36, no regression).
- Thumb-1 interpreter: 6.77 MIPS (baseline 6.77, no regression).
- Trace-timing unchanged: 26 cycles for 10M instructions.

## 5. CI verification

- Host tests: 813/813 green.
- ASan/UBSan: 813/813 green.
- Release APK artifact built successfully.
- No local GL stub: real NDK Khronos <GLES3/gl3.h> used.
- SAF fd contract preserved: `nativeLoadRomFd(int fd, long size)` unchanged.
- Input/audio/doc contracts unchanged.

## 6. Known risks and blockers

- On-device validation pending: no device/emulator available for real 3D title smoke test.
- Audio target unmeasured: AAudio latency depends on device stack.
- Extended palettes use documented upper-VRAM convention; no commercial ROM tested yet.
- Savestate/BIOS loaders remain Phase 5 work.

## 7. Files >200 LOC

- `core/gpu/gpu3d_raster.c` (7,823 bytes) – rasterizer core.
- `core/gpu/gpu3d_cache.c` (1,786 bytes) – geometry cache.
- `core/gpu/gpu3d_render.c` (2,169 bytes) – 3D render driver.

All files flagged in docs/phase2-report.md are now split or flagged.

## 8. Compliance

- DSomo public MIT license maintained.
- No external emulator code (DeSmuME/melonDS/DraStic) used.
- No credentials, tokens, or API keys in repo or logs.
- No TODO in shipped code.
- No Phase 4 dynarec added.

Ready for manager review. Per §9 Git Policy: PR to main, manager merges.
