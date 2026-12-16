# DSomo

A from-scratch Nintendo DS emulator for Android, written in C11 (portable
emulation core) and C++17 (JNI bridge, GL ES 3.0 renderer, Android shell
integration). No existing emulator code is used.

**Current milestone:** `v0.0.1-scaffold` (Phase 0). The core skeleton, host
test harness, JNI boundary, GLES3 framebuffer blitter, and Java shell are in
place. CPU execution, graphics, audio, cartridges, and savestates are delivered
in Phases 1–6; see [`docs/phase0-report.md`](docs/phase0-report.md).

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
make test          # build and run core_test
make test-asan     # ASan + UBSan run (LeakSanitizer enabled on Linux)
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
`.github/workflows/phase0.yml` runs the host tests and the three-ABI build.

### Local ARM64 APK fallback

For environments without Gradle/NDK but with Android-targeting Clang, `aapt`,
`d8`, `zipalign`, and `apksigner`:

```sh
./scripts/build-android-debug.sh
```

This builds a signed arm64-v8a debug APK under `android/build-local/`. Set
`ANDROID_JAR` (or `ANDROID_HOME`/`ANDROID_SDK_ROOT`) and `CROSS_PREFIX` if the
toolchain is not on `PATH`.

## JNI boundary

`org.dsomo.nds.NdsNative` exposes fixed `extern "C"` entry points:
`nativeInit`, `nativeLoadRom`, `nativeRunFrame`, `nativeGetFramebuffer`,
`nativeSetInput`, `nativeReleaseFramebuffer`, `nativeDestroy`, and the GL
renderer calls `nativeGlInit`, `nativeGlResize`, `nativeGlDrawFrame`,
`nativeGlShutdown`. Every error-returning entry point returns an `nds_result_t`
code; no exception crosses JNI.

- Emulation runs on a dedicated `nds-emu` thread (`MainActivity`).
- The core publishes frames into a lock-free double buffer; the GL thread
  acquires, uploads to a 256x384 RGBA texture, draws, and releases.
- Input events travel through a 64-entry lock-free SPSC queue.
- `nativeGetFramebuffer` must be paired with `nativeReleaseFramebuffer`.

## License

MIT. See [`LICENSE`](LICENSE).
