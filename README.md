# DSomo

A from-scratch Nintendo DS emulator for Android, written in C11 (portable
emulation core) and C++17 (JNI bridge, GL ES 3.0 renderer, Android shell
integration). No existing emulator code is used.

**Current milestone:** Phase 1 (`v0.1.0-phase1`): full ARM9/ARM7/Thumb-1
interpreters, CP15/MMU/TCM state, memory map, cartridge loading, IRQ, timers,
DMA, IPC FIFO, dual-CPU scheduling and trace-timing mode. 2D/3D rendering,
audio, dynarec and savestates arrive in later phases; see
[`docs/phase1-report.md`](docs/phase1-report.md) and the
[`docs/phase0-report.md`](docs/phase0-report.md) baseline.

## Layout

```
core/                  Portable C11 emulation core (no Android dependencies)
  nds/                 nds_t context, init/reset/frame/input/load facade
  cpu/                 ARM946E-S (ARM9) and ARM7TDMI state skeletons
  mmu/                 CP15/TCM/protection context
  bus/                 4 MB main RAM, 32 KB shared WRAM, 64 KB ARM7 WRAM
  gpu/                 256x384 RGBA8888 framebuffer output
  audio/               SPU context (16 channels, 32768 Hz)
  cart/                Slot-1 cartridge context
  input/               Keypad/touch state
  rtc/                 Real-time clock context
  bios/                BIOS/firmware loading flags
  savestate/           Versioned schema version
android/
  jni/                 JNI exports, lifecycle, double-buffered frame handoff
  gl/                  OpenGL ES 3.0 texture upload + aspect-fit blit
  input/               Lock-free SPSC input event queue
  audio/               AAudio backend placeholder (Phase 2)
  ui/                  Activity + GLSurfaceView shell (Java)
  app/                 Android manifest, resources, Gradle module
tests/core_test.c      Host core lifecycle/validation tests
scripts/               Local arm64 debug APK fallback build
```

## Build and test

### Host core (Linux / Termux)

```sh
make test          # build and run core_test (instruction coverage)
make test-asan     # ASan + UBSan run (LeakSanitizer enabled on Linux)
make bench         # host core_bench interpreter MIPS baseline
./build/core_test --trace-timing   # per-instruction cycle trace on a small ROM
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
gradle -p android assembleDebug
```

`android/app/build.gradle` invokes the root `CMakeLists.txt` via
`externalNativeBuild` for `arm64-v8a`, `armeabi-v7a`, and `x86_64`. CI in
`.github/workflows/ci.yml` runs the host tests, sanitizers, benchmark, trace
and the three-ABI build with the NDK Khronos GLES3 headers.

### Local ARM64 APK fallback

For environments without Gradle/NDK but with Android-targeting Clang, `aapt`,
`d8`, `zipalign`, and `apksigner`:

```sh
./scripts/build-android-debug.sh
```

This builds a signed arm64-v8a debug APK under `android/build-local/`. See
[`docs/phase1-smoke.md`](docs/phase1-smoke.md) for the device smoke test. Set
`ANDROID_JAR` (or `ANDROID_HOME`/`ANDROID_SDK_ROOT`) and `CROSS_PREFIX` if the
toolchain is not on `PATH`.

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
Any future savestate or BIOS JNI loader must use the same fd+size contract;
no path-based JNI loader is permitted.

- Emulation runs on a dedicated `nds-emu` thread (`MainActivity`).
- The core publishes frames into a lock-free double buffer; the GL thread
  acquires, uploads to a 256x384 RGBA texture, draws, and releases.
- Input events travel through a 64-entry lock-free SPSC queue.
- `nativeGetFramebuffer` must be paired with `nativeReleaseFramebuffer`.

## License

MIT. See [`LICENSE`](LICENSE).
