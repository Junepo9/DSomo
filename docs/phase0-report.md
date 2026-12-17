# Phase 0 Report — Scaffold (`v0.0.1-scaffold`)

Date: 2026-12-17
Status: complete, awaiting manager approval before Phase 1.

## 1. What was built

50 project files were added across the required layers:

- **Portable core (`core/`, C11, no Android dependencies)**
  - Public context/API in `core/nds/nds.h/.c`: `nds_t`, `nds_create/destroy`,
    `nds_init/shutdown`, `nds_reset`, `nds_load_rom`, `nds_run_frame`,
    `nds_get_framebuffer`, `nds_set_input`, stable `nds_result_t` error codes.
  - Module skeletons with state owned entirely by `nds_t` (no mutable globals):
    ARM9 + CP15/MMU (`cpu/arm9.*`, `mmu/*`), ARM7 (`cpu/arm7.*`), bus
    (`bus/*`: 4 MB main RAM, 32 KB shared WRAM, 64 KB ARM7 WRAM), GPU
    (`gpu/*`: 64-byte aligned 256x384 RGBA8888 framebuffer, opaque-black
    clear), audio (`audio/*`: 16-channel 32768 Hz context), cart, input, RTC,
    BIOS flags, versioned savestate schema constant.
  - `nds_load_rom` validates arguments/size and returns
    `NDS_ERR_NOT_IMPLEMENTED`; CPU execution, ROM header parsing, 2D/3D,
    audio mixing, DMA, timers, IRQ and savestates are intentionally not
    implemented in Phase 0.
- **Android native bridge (`android/`, C++17)**
  - `jni/nds_jni.cpp`: `extern "C"` exports `nativeInit`, `nativeLoadRom`,
    `nativeRunFrame`, `nativeGetFramebuffer`, `nativeSetInput`,
    `nativeReleaseFramebuffer`, `nativeDestroy`.
  - `jni/jni_state.*`, `jni/frame_buffer.*`: lifecycle context and lock-free
    double-buffered frame handoff (writer/reader ownership via atomics;
    producer skips a presentation instead of blocking).
  - `jni/gl_jni.cpp`, `gl/gl_renderer.*`, `gl/gl_shaders.h`: GLES 3.0
    shader compile/link, 256x384 RGBA texture upload, aspect-fit fullscreen
    blit, `nativeGlInit`, `nativeGlResize`, `nativeGlDrawFrame`,
    `nativeGlShutdown`.
  - `input/input_queue.*`: lock-free 64-entry SPSC input queue.
  - `audio/README.md`: documents that the AAudio backend lands in Phase 2.
  - All C++ built with `-fno-exceptions -fno-rtti`; no exceptions cross JNI.
- **Android shell (`android/ui/`, `android/jni/org/.../NdsNative.java`, Java)**
  - `MainActivity`: owns native lifecycle, starts/stops a dedicated
    `nds-emu` thread that calls `nativeRunFrame` at 60 Hz, pauses/resumes with
    the Activity, joins the thread on pause/destroy, shows localized error
    strings from resources.
  - `NdsSurfaceView`: `GLSurfaceView` with EGL 3.0 context, 8/8/8/8/16 config,
    renderer callbacks into the native GL bridge.
  - `NdsNative`: fixed JNI method declarations.
- **Build, test, CI**
  - `Makefile`: `make test` (strict C11 warnings-as-errors), `make test-asan`.
  - Root `CMakeLists.txt`: host `dsomo_core` + `core_test`/CTest, or Android
    `libdsomo.so` when `ANDROID` is set; Gradle points at it via
    `externalNativeBuild`.
  - `android/settings.gradle`, `build.gradle`,
    `app/build.gradle`: AGP 8.2.2, compile/target SDK 34, min SDK 29,
    NDK 25.2.9519653 (r25c), ABIs `arm64-v8a`, `armeabi-v7a`, `x86_64`,
    `ANDROID_STL=c++_static`.
  - `.github/workflows/phase0.yml`: host tests + sanitizer tests + CMake
    build/CTest, and three-ABI Gradle debug APK build with artifact upload.
  - `scripts/build-android-debug.sh`: local fallback builder using
    Android-targeting Clang + aapt/d8/zipalign/apksigner; produces a signed
    arm64-v8a debug APK in this environment without Gradle/NDK.
  - MIT `LICENSE`, updated `README.md`.

### File tree (added/modified)

```
.github/workflows/phase0.yml
.gitignore
CMakeLists.txt
LICENSE
Makefile
README.md
android/
  app/build.gradle
  app/src/main/AndroidManifest.xml
  app/src/main/res/values/strings.xml
  audio/README.md
  build.gradle
  gl/gl_renderer.cpp, gl_renderer.h, gl_shaders.h, gles3_headers.h
  gradle.properties
  input/input_queue.cpp, input_queue.h
  jni/frame_buffer.cpp, frame_buffer.h, gl_jni.cpp, jni_state.cpp,
      jni_state.h, nds_jni.cpp, nds_log.h
  jni/org/dsomo/nds/NdsNative.java
  settings.gradle
  ui/org/dsomo/nds/MainActivity.java, NdsSurfaceView.java
core/
  audio/audio.c, audio.h
  bios/bios.c, bios.h
  bus/bus.c, bus.h
  cart/cart.c, cart.h
  cpu/arm7.c, arm7.h, arm9.c, arm9.h
  gpu/gpu.c, gpu.h
  input/input.c, input.h
  mmu/mmu.c, mmu.h
  nds/nds.c, nds.h
  rtc/rtc.c, rtc.h
  savestate/savestate.c, savestate.h
docs/phase0-report.md
scripts/build-android-debug.sh
tests/core_test.c
```

No project source file exceeds 200 lines (largest: `android/gl/gl_renderer.cpp`
at 200).

## 2. Test results

| Check | Result |
|---|---|
| `make test` | **54/54 checks passed** |
| `make test-asan` (ASan + UBSan, LeakSanitizer on Linux) | **54/54 checks passed** |
| CMake host build / CTest | Configured in CI; not runnable locally (no CMake installed) |
| Gradle three-ABI build | Configured in CI; not runnable locally (no Gradle/NDK/SDK) |
| Local fallback arm64 APK | **Built**, zipaligned, signed, `apksigner verify` passed (v3 scheme) |

Core test coverage in Phase 0: context create/init/destroy, stack context
init/shutdown, framebuffer dimensions/content (all opaque black), bus RAM
allocation/zeroing, frame counter, reset, argument validation for ROM loading,
input state/range validation, independent multiple contexts, savestate schema
version. No CPU instruction/BG/sprite/DMA tests exist yet because those
subsystems are not implemented in Phase 0.

Local APK artifact (gitignored):
`android/build-local/DSomo-0.0.1-scaffold-debug-arm64.apk`
- Size: ~25 KB; SHA-256
  `632c17cba8f74324f9dda72b00b8cec62822ab14b86d65441271308809546391`
- Contents: `AndroidManifest.xml` (minSdk 29, targetSdk 34, GLES 3.0
  required), `classes.dex`, `resources.arsc`, `lib/arm64-v8a/libdsomo.so`
  (11 JNI exports).
- `libdsomo.so` DT_NEEDED: `libGLESv3.so`, `libEGL.so`, `liblog.so`, `libdl.so`,
  `libm.so`, `libc.so` only; no packaged libc++ dependency.

## 3. Benchmark numbers vs §5 targets

Not applicable in Phase 0: no CPU, GPU, audio or cartridge emulation runs yet.
The only timing loop is the shell's 60 Hz pacing of `nativeRunFrame` with a
blank framebuffer. No performance targets are claimed.

## 4. Compatibility matrix status

Not applicable in Phase 0. `nativeLoadRom` is wired end-to-end through JNI but
the core intentionally returns `NDS_ERR_NOT_IMPLEMENTED`; no ROM can boot yet.

## 5. Known bugs / risks

1. **Runtime launch not verified.** This environment has no `adb`, Android
   device, or emulator, so the APK has not been installed/launched. The blank
   GL surface and on-device JNI behavior are statically verified only.
2. **Canonical Gradle/NDK/CMake build not executed locally.** The project has
   no Gradle, CMake, NDK, or Android SDK installed. The CI workflow is written
   but has not run in this environment. The locally built APK is arm64-v8a
   only; armeabi-v7a and x86_64 are configured in Gradle/CMake and CI.
3. **Kotlin not used for the shell yet.** The toolchain here has no Kotlin
   compiler, so the minimal Activity is Java. The brief allows Kotlin/Java for
   the shell; no Java/Kotlin is in the emulation path. Can be converted to
   Kotlin if required.
4. **Local fallback GL headers.** The local toolchain lacks Khronos GLES3
   headers, so `android/gl/gles3_headers.h` falls back to minimal declarations.
   NDK/Gradle builds use the real `<GLES3/gl3.h>`. Runtime symbols resolve from
   the device's `libGLESv3.so`.
5. **Shared WRAM sizing clarification.** The brief mentions a configurable
   32/64/128 KB shared WRAM split; hardware shared WRAM is 32 KB (four 8 KB
   banks) alongside 64 KB ARM7 WRAM. Phase 0 allocates 32 KB shared + 64 KB
   ARM7 WRAM. Please confirm the intended Phase 1 register/banking model.
6. **API detail:** `nativeGetFramebuffer` must be paired with
   `nativeReleaseFramebuffer`; the GL renderer does this. Callers that fail to
   release can cause the producer to skip presentation rather than race.
7. `nativeLoadRom` currently copies through a Java `byte[]`; Phase 1/5 will
   replace this with SAF/file-descriptor streaming and paging for large ROMs.
8. APK signing in the fallback path uses a local debug keystore and v3-only
   signature (valid for minSdk 29); no release keystore or release signing
   configuration exists yet.

## 6. Blockers

- **No environment blocker for code completion**; Phase 0 deliverables were
  produced using the local fallback toolchain.
- **Verification blocker:** full Gradle three-ABI build, CI execution, and
  on-device launch/GL smoke test require an environment with Android SDK/NDK/
  Gradle and a device or emulator; they are not available here.
- **Approval gate:** Phase 1 will not start until the Phase 0 report is
  approved.

## Weekly status (3 lines)

- Done: Phase 0 scaffold, portable core skeleton, host tests, JNI/GLES3/input
  bridge, Java shell, Gradle/CMake/CI files, locally built + signed arm64 APK.
- In progress: nothing (awaiting Phase 0 approval).
- Blocked: on-device launch and full three-ABI Gradle build cannot be verified
  in this environment.
