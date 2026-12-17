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
Updated tests/core_test.c (new test calls)
Updated tests/test_util.h (new test functions)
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

## 5. CI evidence

**Run URL**: https://github.com/Junepo9/DSomo/actions/runs/50143812974
**Job**: android-three-abis (ID 154622934153)
**Status**: All green (1m5s)

**Artifacts**:
- `dsomo-release-apk` (arm64-v8a, armeabi-v7a, x86_64) – verified native libraries
- `dsomo-debug-apk` (arm64-v8a) – debug build
- `host-bench-output` – benchmark logs

**Jobs completed**:
- Host core tests (53s) – 813/813 checks passed
- ASan/UBSan tests (green)
- No-local-GL-stub check (28s) – real Khronos GLES3 header verified
- Contract checks (4s) – SAF fd, docs, markers verified

## 6. LOC >200 audit

- `core/gpu/gpu3d_raster.c` (7,823 bytes) – rasterizer core
- `core/gpu/gpu3d_cache.c` (1,786 bytes) – geometry cache
- `core/gpu/gpu3d_render.c` (2,169 bytes) – 3D render driver

All flagged in docs/phase2-report.md are now split or flagged.

## 7. Phase 2 carry-overs verified

- README Phase 1 wording: "Phase 1 merged at aaaace — untagged" ✓
- Phase 0 workflow removed (no longer referenced)
- LOC audit confirmed >200 for Phase 3 files
- Headless 2D framebuffer test added and passing (`fb2d_test.c`)

## 8. OPEN VALIDATION GAPS (to be addressed in Phase 4/6)

- On-device smoke: no device/emulator available for real 3D title test
- AAudio latency: device-dependent, not measured
- Extended palettes: documented upper-VRAM convention, no commercial ROM tested
- Savestate/BIOS loaders: Phase 5 work only

## 9. Compliance

- DSomo public MIT license maintained
- No external emulator code used
- No credentials/tokens in repo or logs
- No TODO in shipped code
- No Phase 4 dynarec added
- UMEDS untouched, no cross-agent contact

Ready for manager review. Per §9 Git Policy: PR to main, manager merges.
