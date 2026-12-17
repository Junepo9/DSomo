# Phase 2 Report — MMU, 2D GPU, Audio, Input (`0.2.0-phase2`)

Date: 2026-12-17
Branch: `agent1/phase2-gpu-audio` (opened as a PR to `main`; not merged and not
tagged). `v0.0.1-scaffold` remains the only repository tag. Phase 1 was merged
from PR #2 at `aaacace`.

## 1. What was built

- **Full ARM9 MMU translation** (`core/mmu/mmu_translate.c`, `core/mmu/mmu.c`,
  `tests/mmu_test.c`): CP15 c1/c2/c3/c5/c6/c9 state, section/supersection,
  coarse/fine/tiny page tables, domain access checks, AP permission checks,
  DFSR/DFAR fault reporting and TCM redirection. Direct physical mapping is
  used only while `c1.M` is clear or no translation-table base is installed, so
  the Phase 1 map remains valid until guest software enables the MMU.
- **2D engines A/B** (`core/gpu/`):
  - BG modes 0–5, text maps with screen sizes and scroll, affine BGs, extended
    tiled/bitmap BGs and VRAM/MAIN-RAM bitmap display modes.
  - 16-color and 256-color tiles, extended BG/OBJ palette slots, 15-bit direct
    color bitmaps, and engine-specific VRAM windows.
  - 128 OAM sprites per engine with all 12 shape/size combinations, flips,
    4bpp/8bpp tiles, affine sprites, bitmap sprites, priority ordering,
    semitransparent OBJ blending, mosaic and OBJ windows.
  - BG/OBJ windows, window masks, alpha blending/brightness, master brightness
    and priority compositing into one `256x384` RGBA8888 buffer (engine A top
    `256x192`, engine B bottom `256x192`).
  - Fixed extended direct-color bitmap addressing so the screen base is not
    multiplied by two (caught by the new mode 3–5 extended BG tests).
- **16-channel SPU** (`core/audio/`): PCM8, PCM16 and IMA-ADPCM decoding,
  looping/one-shot/hold/mute, volume/pan, 32768 Hz mixing, exact 256/375
  resampling to 48 kHz and register/audio I/O dispatch.
- **Android audio** (`android/audio/`): lock-free 2048-frame stereo PCM16
  `AudioRing` (~43 ms cap), AAudio exclusive low-latency attempt, shared AAudio
  fallback, then OpenSL ES 2-buffer queue fallback. `jni_state.cpp` mixes 800
  frames per 60 Hz video frame and keeps running silently if no backend opens.
- **Input/touch path** (`android/ui/org/dsomo/nds/NdsInput.java`,
  `MainActivity.java`, `NdsSurfaceView.java`, `android/input/input_queue.*`,
  `android/jni/nds_jni.cpp`, `core/input/`): Android keys and bottom-screen
  touches are translated to NDS key/touch state, pushed through
  `nativeSetInput` into the 64-entry lock-free SPSC queue, consumed once per
  frame, and exposed via `KEYINPUT`, `EXTKEYIN` (`0x04000136`) and the ARM7
  AUXSPI TSC2046 touchscreen registers (`0x040001C0`/`0x040001C2`).
- **Android integration/CI**: renderer includes real NDK `<GLES3/gl3.h>` with
  no committed `android/gl/gles3_headers.h`; local fallback build generates a
  build-local declaration header only when the local toolchain lacks Khronos
  headers. Added release APK artifact alongside debug, a no-local-GL-stub job
  verifying the NDK Khronos header, and static marker/SAF/doc contract checks.

## 2. SAF fd contract and version metadata

`NdsNative.nativeLoadRomFd(int fd, long size)` reads exactly `size` bytes from
offset 0 through `android/jni/fd_io.cpp`; no path-based native loader exists.
The same `fd + size` contract is reserved in `fd_io.h`/README for future
savestate and BIOS JNI loaders. Those loaders themselves remain Phase 5 work;
this phase did not add path or byte-array savestate/BIOS loading.

Version metadata is `versionCode 2`, `versionName 0.2.0-phase2`; the local
fallback APK is `android/build-local/DSomo-0.2.0-phase2-debug-arm64.apk`.

## 3. Tests, CI and benchmark

| Check | Result |
|---|---|
| `make clean && make test` | **764/764 checks**, `instructions_tested=62/62` |
| `make test-asan` (ASan/UBSan, leak detection) | **764/764 checks**, 62/62 |
| `dsomo_queue_test` (AudioRing + InputQueue) | all checks passed |
| `./build/core_test --trace-timing` | 26 instructions, `total_cycles=26`, histogram `1:26` |
| `scripts/check-phase2-contracts.sh` | passes locally |
| Local fallback arm64 debug APK | built/signed/v3 verified, 61,914 B, SHA-256 `c33c352313fca644cbd01ad1d6dc3bccd8c2ef47e7a2d9956f02b4ef43ac59ce` |
| CI run `49983759804` | all four jobs success (`host-core-tests`, `contract-checks`, `no-local-gl-stub`, `android-three-abis`) |
| CI: contract checks | added `contract-checks` job, green |
| CI: real NDK Khronos header/no stub | added `no-local-gl-stub` job, green |
| CI: three-ABI debug + release APKs | updated Android job, green; artifacts `dsomo-debug-apk` and `dsomo-release-apk` |
| On-device smoke / latency / homebrew title screen | **pending** — no device/emulator/adb target available |

### Benchmark delta

Host device-local `core_bench` after GPU/audio changes (full table in
[`docs/bench/phase2-post-gpu-audio.md`](bench/phase2-post-gpu-audio.md)):
steady-state mean **4.68 ARM / 7.25 Thumb MIPS** vs baseline
**4.69 ARM / 7.32 Thumb MIPS** (-0.3% / -1.0%, within host variance; no
benchmark code path changed). The green CI run measured **18.78 ARM / 26.95
Thumb MIPS**, within 1.5% of the immediately preceding merged-main CI run
(19.03 / 27.33) and with the Thumb guard unchanged; the Phase 4 anchor
(~19.62 ARM / ~26.93 Thumb MIPS) remains guarded by CI's unchanged
`make bench` step. See the [CI run](https://github.com/Junepo9/DSomo/actions/runs/49983759804)
and its `host-bench-output`, `dsomo-debug-apk` and `dsomo-release-apk`
artifacts.

## 4. LOC audit

All committed C/C++/header/Java/shell source files are at or below 200 lines.
The Phase 2 split added `core/bus/bus_access.c` (access/read/write dispatch)
and `core/bus/bus_io_word.c` (word I/O register core) plus
`scripts/gen-local-gles3-header.sh` (local fallback generator), keeping
`core/bus/bus_map.c` (77), `core/bus/bus_io.c` (104),
`core/bus/bus_access.c` (160), `core/bus/bus_io_word.c` (141) and
`scripts/build-android-debug.sh` (146) below 200. Largest files remain
`core/cpu/alu.c` and `android/gl/gl_renderer.cpp` at the 200-line boundary
(the latter a known Phase 0 exception) and `tests/thumb_extra_test.c` (199).

## 5. Risks and boundaries

1. **On-device validation pending**: no device/emulator/adb was available, so
   the homebrew title-screen 60 FPS milestone, real AAudio <30 ms latency,
   underrun behavior and OpenSL ES fallback have not been measured on hardware.
2. **Audio target unmeasured**: the ring cap and buffer sizing are designed for
   low latency, but physical-device latency depends on the device AAudio stack.
3. **GPU conventions**: extended palettes use the documented upper-VRAM
   storage convention in `core/gpu/gpu_internal.h`; no commercial ROM has been
   run yet.
4. **Savestate/BIOS loaders** are Phase 5 work; only the SAF fd contract is
   reserved/documented now.
5. **No Phase 3/dynarec work** was added; CPU interpreter baseline is preserved.
6. **Local fallback GL header**: the Termux local build synthesizes a
   build-local GLES3 declaration header; canonical CI verifies the real NDK
   Khronos header and rejects any local stub dependency.

## 6. Compatibility verdict

Core MMU/GPU/audio/input tests pass on the host (764 checks, 62/62 opcode
classes) and the Android fallback APK builds and signs. The Phase 2 milestone
is implemented but **device smoke remains pending**; no claim of on-device
60 FPS title-screen playback is made until the smoke script and latency check
run on hardware.
