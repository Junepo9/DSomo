#!/usr/bin/env bash
# Phase 1 carry-over Phase 0 smoke test: launch the debug shell on a connected
# device/emulator and require the JNI and GLES3 surface markers under tag
# "NDS-Emu".
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ADB="${ADB:-$(command -v adb || true)}"
APK="${1:-$ROOT/android/app/build/outputs/apk/debug/app-debug.apk}"
PKG="org.dsomo.nds"
START_TIMEOUT="${START_TIMEOUT:-30}"

die() {
    echo "error: $*" >&2
    exit 1
}

[ -n "$ADB" ] || die "adb not found; set ADB or enable Android platform-tools"
"$ADB" get-state >/dev/null 2>&1 || die "no device/emulator connected to adb"
if [ -f "$APK" ]; then
    echo "Installing $APK"
    "$ADB" install -r "$APK" >/dev/null
else
    echo "warning: APK not found at $APK; launching installed package" >&2
fi

"$ADB" shell am force-stop "$PKG" >/dev/null 2>&1 || true
"$ADB" logcat -c
"$ADB" shell am start -W -n "$PKG/.MainActivity" >/dev/null

jni_seen=0
surface_seen=0
for _ in $(seq 1 "$START_TIMEOUT"); do
    LOG="$("$ADB" logcat -d -v brief 'NDS-Emu:I' '*:S' 2>/dev/null || true)"
    if printf '%s\n' "$LOG" | grep -q 'PHASE0_JNI_LOADED'; then
        jni_seen=1
    fi
    if printf '%s\n' "$LOG" | grep -q 'PHASE0_SURFACE_READY'; then
        surface_seen=1
    fi
    if [ "$jni_seen" -eq 1 ] && [ "$surface_seen" -eq 1 ]; then
        break
    fi
    sleep 1
done

if [ "$jni_seen" -ne 1 ]; then
    echo "FAIL: PHASE0_JNI_LOADED not found under tag NDS-Emu" >&2
fi
if [ "$surface_seen" -ne 1 ]; then
    echo "FAIL: PHASE0_SURFACE_READY not found under tag NDS-Emu" >&2
fi
if [ "$jni_seen" -eq 1 ] && [ "$surface_seen" -eq 1 ]; then
    echo "PASS: PHASE0_JNI_LOADED and PHASE0_SURFACE_READY observed under tag NDS-Emu"
    exit 0
fi
echo "--- recent NDS-Emu logcat ---" >&2
"$ADB" logcat -d -v brief 'NDS-Emu:*' '*:S' 2>/dev/null | tail -40 >&2 || true
exit 1
