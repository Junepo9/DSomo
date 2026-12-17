# DSomo

A from-scratch Nintendo DS emulator for Android, written in C11 (portable
emulation core) and C++17 (JNI bridge, GL ES 3.0 renderer, Android shell
integration). No existing emulator code is used.

**Current milestone:** Phase 2 (`0.2.0-phase2`, untagged): full ARM9 MMU page
tables, dual 2D graphics engines (BG modes 0–5, extended palettes, sprites,
windowing, blending, mosaic), a 16-channel SPU with PCM8/PCM16/IMA-ADPCM and
48 kHz resampling, Android AAudio low-latency/OpenSL ES playback, and the
key/touch input path through the lock-free queue. See
[`docs/phase2-report.md`](docs/phase2-report.md),
[`docs/phase1-report.md`](docs/phase1-report.md) and the
[`docs/phase0-report.md`](docs/phase0-report.md) baseline. No Phase 2 tag has
been created.

## Layout

```
core/                  Portable C11 emulation core (no Android dependencies)
  nds/                 nds_t context, init/reset/frame/input/load facade
  cpu/                 ARM946E-S (ARM9) and ARM7TDMI state/interpreters
  mmu/                 CP15/TCM and full ARM9 page-table translation
  bus/                 memory map, WRAM banking, I/O dispatch
  gpu/                 engines A/B, 256x384 RGBA8888 framebuffer composition
  audio/               16-channel SPU, 32768 Hz mixer and 48 kHz resampler
  cart/                Slot-1 cartridge context
  input/               keypad state, EXTKEYIN, TSC2046 touchscreen SPI
  rtc/                 Real-time clock context
  bios/                BIOS/firmware loading flags
  savestate/           Versioned schema version
android/
  jni/                 JNI exports, lifecycle, double-buffered frame handoff
  gl/                  OpenGL ES 3.0 texture upload + aspect-fit blit
  input/               Lock-free SPSC input event queue
  audio/               Lock-free audio ring, AAudio and OpenSL ES backends
  ui/                  Activity, GLSurfaceView, key/touch input bridge
  app/                 Android manifest, resources, Gradle module
tests/core_test.c      Host core lifecycle/validation tests
scripts/               Local arm64 debug APK build and contract checks
```

## Build and test

### Host core (Linux / Termux)

```sh
make test          # build and run core_test (includes MMU/GPU/audio/input)
make test-asan     # ASan + UBSan run (LeakSanitizer enabled on Linux)
make bench         # host core_bench interpreter MIPS baseline (see docs/bench/phase3-bench.md)
./build/core_test --trace-timing   # per-instruction cycle trace on a small ROM
./scripts/check-phase2-contracts.sh # markers, SAF fd signatures, docs
```

Or with CMake:

```sh
cmake -S . -B build-host -DCMAKE_BUILD_TYPE=Debug
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

The core compiles with `-std=c11 -Wall -Wextra -Wpedantic -Werror` and has no
mutable global state; all state lives in an `nds_t` context.

### Android (canonical Gradle + NDK build)

Requirements: JDK 17, Android SDK 34, NDK r25c (25.2.9519653), CMake 3.22+.

```sh
gradle -p android assembleDebug assembleRelease
```

`android/app/build.gradle` invokes the root `CMakeLists.txt` via
`externalNativeBuild` for `arm64-v8a`, `armeabi-v7a`, and `x86_64`. The renderer
includes the real NDK Khronos `<GLES3/gl3.h>` directly; no committed local GL
header stub exists. CI runs host tests, sanitizers, benchmark, trace timing,
the contract checks, a real-Khronos-header/no-stub job, and the three-ABI build
for both debug and release APKs.

### Local ARM64 APK fallback

For environments without Gradle/NDK but with Android-targeting Clang, `aapt`,
`d8`, `zipalign`, and `apksigner`:

```sh
./scripts/build-android-debug.sh
```

This builds a signed arm64-v8a debug APK under `android/build-local/`. See
[`docs/phase2-report.md`](docs/phase2-report.md) and
[`docs/phase1-smoke.md`](docs/phase1-smoke.md) for device smoke details. Set
`ANDROID_JAR` (or `ANDROID_HOME`/`ANDROID_SDK_ROOT`) and `CROSS_PREFIX` if the
toolchain is not on `PATH`. The fallback script only synthesizes a build-local
GLES3 declaration header when the installed toolchain lacks the Khronos one;
no such stub is committed.

## JNI boundary

`org.dsomo.nds.NdsNative` exposes fixed `extern "C"` entry points:
`nativeInit`, `nativeLoadRom`, `nativeLoadRomFd`, `nativeRunFrame`,
`nativeGetFramebuffer`, `nativeSetInput`, `nativeReleaseFramebuffer`,
`nativeDestroy`, and the GL renderer calls `nativeGlInit`, `nativeGlResize`,
`nativeGlDrawFrame`, `nativeGlShutdown`. Every error-returning entry point
returns an `nds_result_t` code; no exception crosses JNI.

SAF ROM loading uses `nativeLoadRomFd(int fd, long size)`, which reads the
descriptor from offset 0 through the shared `android/jni/fd_io.cpp` helper and
never accepts a path. The legacy `nativeLoadRom(byte[])` remains as a fallback.
Any future savestate or BIOS JNI loader must use the same `fd + size` contract
via `fd_io`; no path-based JNI loader is permitted. Savestate/BIOS file loaders
themselves remain Phase 5 work.

- Emulation runs on a dedicated `nds-emu` thread (`MainActivity`).
- The core publishes frames into a lock-free double buffer; the GL thread
  acquires, uploads to a 256x384 RGBA texture, draws, and releases.
- `MainActivity`/`NdsSurfaceView` translate physical keys and touch coordinates
  (bottom 256x192 screen inside the aspect-fit 256x384 view) into
  `nativeSetInput`, which feeds a 64-entry lock-free SPSC queue consumed once
  per frame by the emulation thread and exposed through `KEYINPUT`,
  `EXTKEYIN`, and the TSC2046 AUXSPI registers.
- Audio: the emulation thread mixes 800 frames per 60 Hz video frame, pushes
  stereo PCM16 into the lock-free `AudioRing`, and an AAudio low-latency
  callback (with shared AAudio and OpenSL ES fallbacks) drains it.
- `nativeGetFramebuffer` must be paired with `nativeReleaseFramebuffer`.

## License

MIT. See [`LICENSE`](LICENSE).
