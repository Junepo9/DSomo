#!/usr/bin/env bash
# Static Phase 2 contract checks: UI/JNI markers, SAF fd signatures, input
# bridge, audio backends, GL header policy and required docs.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

grep -qF 'PHASE0_JNI_LOADED' android/ui/org/dsomo/nds/MainActivity.java || \
    fail 'PHASE0_JNI_LOADED marker missing from MainActivity.java'
grep -qF 'PHASE0_SURFACE_READY' android/ui/org/dsomo/nds/NdsSurfaceView.java || \
    fail 'PHASE0_SURFACE_READY marker missing from NdsSurfaceView.java'
grep -qF 'PHASE0_JNI_LOADED' scripts/smoke-android.sh || \
    fail 'smoke script does not check PHASE0_JNI_LOADED'
grep -qF 'PHASE0_SURFACE_READY' scripts/smoke-android.sh || \
    fail 'smoke script does not check PHASE0_SURFACE_READY'

grep -qF 'nativeLoadRomFd(int fd, long size)' \
    android/jni/org/dsomo/nds/NdsNative.java || \
    fail 'NdsNative.nativeLoadRomFd(int, long) declaration missing'
grep -qF 'Java_org_dsomo_nds_NdsNative_nativeLoadRomFd' android/jni/nds_jni.cpp || \
    fail 'nativeLoadRomFd JNI export missing'
grep -qF 'dsomo_read_fd' android/jni/nds_jni.cpp || \
    fail 'nativeLoadRomFd does not use dsomo_read_fd'
grep -qF 'Savestate and BIOS JNI loaders must' android/jni/fd_io.h || \
    fail 'fd_io.h SAF extension contract for savestate/BIOS missing'
if grep -R -n -E 'nativeLoad[A-Za-z]*(Path|String|File)' android --exclude-dir=build-local; then
    fail 'path-based native loader found; SAF must use fd+size only'
fi

grep -qF 'NdsNative.nativeSetInput' android/ui/org/dsomo/nds/NdsInput.java || \
    fail 'UI input bridge does not call nativeSetInput'
grep -qF 'onTouchEvent' android/ui/org/dsomo/nds/NdsSurfaceView.java || \
    fail 'touch input handler missing in NdsSurfaceView'
grep -qF 'Java_org_dsomo_nds_NdsNative_nativeSetInput' android/jni/nds_jni.cpp || \
    fail 'nativeSetInput JNI export missing'
grep -qF 'state->input_queue.push' android/jni/jni_state.cpp || \
    fail 'nativeSetInput does not feed the lock-free input queue'

grep -qF 'AAudioStreamBuilder_openStream' android/audio/audio_output_aaudio.cpp || \
    fail 'AAudio backend missing'
grep -qF 'SLAndroidSimpleBufferQueue' android/audio/audio_output_opensl.cpp || \
    fail 'OpenSL ES fallback missing'
grep -qF 'lock-free single-producer/single-consumer ring' android/audio/README.md || \
    fail 'audio README does not describe the lock-free ring'

test ! -e android/gl/gles3_headers.h || \
    fail 'local android/gl/gles3_headers.h stub must not exist'
grep -qF '#include <GLES3/gl3.h>' android/gl/gl_renderer.h || \
    fail 'gl_renderer.h does not include real <GLES3/gl3.h>'
if grep -R -n 'gles3_headers' android/gl android/jni android/input android/audio \
        CMakeLists.txt scripts --exclude=check-phase2-contracts.sh; then
    fail 'local GLES3 header stub dependency found'
fi

grep -qF 'nativeLoadRomFd(int fd, long size)' README.md || \
    fail 'README does not document the SAF fd loader signature'
grep -qF 'savestate' README.md || \
    fail 'README does not document the savestate/BIOS fd policy'
test -f docs/phase2-report.md || fail 'docs/phase2-report.md missing'
grep -qF 'On-device' docs/phase2-report.md || \
    fail 'phase2 report lacks on-device smoke status'

echo "Phase 2 contract checks passed"
