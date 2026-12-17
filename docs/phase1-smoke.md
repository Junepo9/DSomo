# Android Device Smoke Test (Phase 0 carry-over)

The Phase 0 smoke check is retained for Phase 1: launching the debug shell on a
connected device or emulator must produce both markers under log tag
`NDS-Emu`:

1. `PHASE0_JNI_LOADED` — logged by `MainActivity` after `nativeInit()` succeeds
   and the native core context is ready.
2. `PHASE0_SURFACE_READY` — logged by `NdsSurfaceView` after the GLES 3.0
   renderer initializes the native GL bridge successfully.

## Run

```sh
# canonical Gradle APK
./scripts/smoke-android.sh android/app/build/outputs/apk/debug/app-debug.apk

# or after the local fallback build
./scripts/smoke-android.sh android/build-local/DSomo-0.1.0-phase1-debug-arm64.apk
```

The script clears logcat, force-stops and launches `org.dsomo.nds/.MainActivity`,
polls `adb logcat -s NDS-Emu` for up to 30 seconds, and exits 0 only when both
markers are present.

## Local status

This environment has no connected Android device/emulator or `adb` target, so
the APK/device smoke was **not executed locally**. The marker strings are
present in the Java shell and the script is ready for a device run or a
hardware-backed CI runner.
