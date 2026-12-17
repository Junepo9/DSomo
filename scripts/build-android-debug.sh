#!/usr/bin/env bash
# Local arm64 debug APK build for environments without Gradle/NDK (for example
# Termux with Android-targeting Clang and aapt/d8/apksigner). The canonical
# build remains android/app/build.gradle + root CMakeLists.txt.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ANDROID_DIR="$ROOT/android"
BUILD="$ANDROID_DIR/build-local"
MANIFEST_SRC="$ANDROID_DIR/app/src/main/AndroidManifest.xml"
RES_DIR="$ANDROID_DIR/app/src/main/res"
ANDROID_JAR="${ANDROID_JAR:-}"
CROSS_PREFIX="${CROSS_PREFIX:-aarch64-linux-android-}"
AAPT="${AAPT:-$(command -v aapt || true)}"
D8="${D8:-$(command -v d8 || true)}"
APKSIGNER="${APKSIGNER:-$(command -v apksigner || true)}"
ZIPALIGN="${ZIPALIGN:-$(command -v zipalign || true)}"
KEYTOOL="${KEYTOOL:-$(command -v keytool || true)}"
JAVAC="${JAVAC:-$(command -v javac || true)}"

die() {
    echo "error: $*" >&2
    exit 1
}

CLANG="${CROSS_PREFIX}clang"
CLANGXX="${CROSS_PREFIX}clang++"
command -v "$CLANG" >/dev/null 2>&1 || die "missing $CLANG (set CROSS_PREFIX)"
command -v "$CLANGXX" >/dev/null 2>&1 || die "missing $CLANGXX (set CROSS_PREFIX)"
TARGET_TRIPLE="$("$CLANGXX" -print-target-triple)"
TARGET_TRIPLE="$(printf '%s' "$TARGET_TRIPLE" | sed 's/android[0-9][0-9]*$/android29/')"
if ! printf '%s' "$TARGET_TRIPLE" | grep -q 'android29$'; then
    TARGET_TRIPLE="${TARGET_TRIPLE}29"
fi
[ -n "$AAPT" ] || die "missing aapt"
[ -n "$D8" ] || die "missing d8"
[ -n "$APKSIGNER" ] || die "missing apksigner"
[ -n "$KEYTOOL" ] || die "missing keytool"
[ -n "$JAVAC" ] || die "missing javac"

if [ -z "$ANDROID_JAR" ]; then
    for candidate in \
        "${ANDROID_HOME:-}/platforms/android-34/android.jar" \
        "${ANDROID_SDK_ROOT:-}/platforms/android-34/android.jar" \
        "$HOME/3ds/libs/android.jar"; do
        if [ -n "$candidate" ] && [ -f "$candidate" ]; then
            ANDROID_JAR="$candidate"
            break
        fi
    done
fi
[ -n "$ANDROID_JAR" ] && [ -f "$ANDROID_JAR" ] || \
    die "android.jar not found; set ANDROID_JAR or ANDROID_HOME"

rm -rf "$BUILD"
mkdir -p "$BUILD/gen" "$BUILD/java-classes" "$BUILD/dex" \
    "$BUILD/native/core" "$BUILD/native/android" "$BUILD/stub" \
    "$BUILD/libs" "$BUILD/apk-lib/lib/arm64-v8a"

# Gradle supplies the package via namespace; the standalone aapt path needs it
# in the manifest itself.
sed 's/<manifest /<manifest package="org.dsomo.nds" /' \
    "$MANIFEST_SRC" > "$BUILD/AndroidManifest.xml"

echo "[1/7] Compiling Java shell and generating R.java"
"$AAPT" package -f -m -J "$BUILD/gen" -M "$BUILD/AndroidManifest.xml" \
    -S "$RES_DIR" -I "$ANDROID_JAR"
find "$BUILD/gen" "$ANDROID_DIR/ui" "$ANDROID_DIR/jni" -name '*.java' \
    > "$BUILD/java-sources.txt"
"$JAVAC" --release 8 -cp "$ANDROID_JAR" -d "$BUILD/java-classes" \
    @"$BUILD/java-sources.txt"

echo "[2/7] Converting to DEX"
find "$BUILD/java-classes" -name '*.class' > "$BUILD/class-files.txt"
"$D8" --min-api 29 --lib "$ANDROID_JAR" --output "$BUILD/dex" \
    @"$BUILD/class-files.txt"

echo "[3/7] Compiling portable C11 core for arm64-v8a"
CORE_CFLAGS=(-std=c11 -O2 -fPIC -DNDEBUG --target="$TARGET_TRIPLE"
    -Wall -Wextra -Wpedantic -Werror -I "$ROOT/core")
NATIVE_OBJECTS=()
while IFS= read -r src; do
    rel="${src#"$ROOT/"}"
    obj="$BUILD/native/core/${rel%.c}.o"
    mkdir -p "$(dirname "$obj")"
    "$CLANG" "${CORE_CFLAGS[@]}" -c "$src" -o "$obj"
    NATIVE_OBJECTS+=("$obj")
done < <(find "$ROOT/core" -name '*.c' | sort)

echo "[4/7] Compiling C++17 JNI/GL/input/audio bridge for arm64-v8a"
GEN_INCLUDE="$BUILD/gen-include"
if ! printf '#include <GLES3/gl3.h>\n' | "$CLANGXX" -x c++ -fsyntax-only - \
        >/dev/null 2>&1; then
    mkdir -p "$GEN_INCLUDE/GLES3"
    cat > "$GEN_INCLUDE/GLES3/gl3.h" <<'GL_HEADER'
#ifndef DSOMO_GENERATED_LOCAL_GLES3_H
#define DSOMO_GENERATED_LOCAL_GLES3_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef void GLvoid;
typedef signed char GLbyte;
typedef short GLshort;
typedef int GLint;
typedef unsigned char GLubyte;
typedef unsigned short GLushort;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef char GLchar;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NO_ERROR 0
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_STRIP 0x0005
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_FLOAT 0x1406
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE0 0x84C0
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_NEAREST 0x2600
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_COLOR_BUFFER_BIT 0x00004000
GLuint glCreateShader(GLenum type);
void glShaderSource(GLuint shader, GLsizei count,
                    const GLchar *const *string, const GLint *length);
void glCompileShader(GLuint shader);
void glGetShaderiv(GLuint shader, GLenum pname, GLint *params);
void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei *length,
                        GLchar *infoLog);
void glDeleteShader(GLuint shader);
GLuint glCreateProgram(void);
void glAttachShader(GLuint program, GLuint shader);
void glLinkProgram(GLuint program);
void glGetProgramiv(GLuint program, GLenum pname, GLint *params);
void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei *length,
                         GLchar *infoLog);
void glDeleteProgram(GLuint program);
void glUseProgram(GLuint program);
void glGenVertexArrays(GLsizei n, GLuint *arrays);
void glBindVertexArray(GLuint array);
void glDeleteVertexArrays(GLsizei n, const GLuint *arrays);
void glGenBuffers(GLsizei n, GLuint *buffers);
void glBindBuffer(GLenum target, GLuint buffer);
void glBufferData(GLenum target, GLsizeiptr size, const void *data,
                  GLenum usage);
void glDeleteBuffers(GLsizei n, const GLuint *buffers);
void glEnableVertexAttribArray(GLuint index);
void glVertexAttribPointer(GLuint index, GLint size, GLenum type,
                           GLboolean normalized, GLsizei stride,
                           const void *pointer);
void glGenTextures(GLsizei n, GLuint *textures);
void glDeleteTextures(GLsizei n, const GLuint *textures);
void glBindTexture(GLenum target, GLuint texture);
void glActiveTexture(GLenum texture);
void glTexParameteri(GLenum target, GLenum pname, GLint param);
void glTexImage2D(GLenum target, GLint level, GLint internalformat,
                  GLsizei width, GLsizei height, GLint border,
                  GLenum format, GLenum type, const void *pixels);
void glTexSubImage2D(GLenum target, GLint level, GLint xoffset,
                     GLint yoffset, GLsizei width, GLsizei height,
                     GLenum format, GLenum type, const void *pixels);
void glPixelStorei(GLenum pname, GLint param);
void glViewport(GLint x, GLint y, GLsizei width, GLsizei height);
void glClearColor(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
void glClear(GLbitfield mask);
void glDrawArrays(GLenum mode, GLint first, GLsizei count);
GLint glGetUniformLocation(GLuint program, const GLchar *name);
void glUniform1i(GLint location, GLint v0);
void glUniform2f(GLint location, GLfloat v0, GLfloat v1);
GLenum glGetError(void);
#ifdef __cplusplus
}
#endif
#endif
GL_HEADER
    echo "note: system GLES3 headers unavailable; using generated build-local header" >&2
fi
CPPFLAGS=(-std=c++17 -O2 -fPIC -DNDEBUG -fno-exceptions -fno-rtti
    --target="$TARGET_TRIPLE" -Wall -Wextra -Werror
    -I "$GEN_INCLUDE"
    -I "$ROOT/core" -I "$ANDROID_DIR/jni" -I "$ANDROID_DIR/gl"
    -I "$ANDROID_DIR/input" -I "$ANDROID_DIR/audio")
while IFS= read -r src; do
    rel="${src#"$ANDROID_DIR/"}"
    obj="$BUILD/native/android/${rel%.cpp}.o"
    mkdir -p "$(dirname "$obj")"
    "$CLANGXX" "${CPPFLAGS[@]}" -c "$src" -o "$obj"
    NATIVE_OBJECTS+=("$obj")
done < <(find "$ANDROID_DIR/jni" "$ANDROID_DIR/gl" "$ANDROID_DIR/input" \
    "$ANDROID_DIR/audio" -name '*.cpp' | sort)

echo "[5/7] Linking libdsomo.so"
# Link-only stubs provide the DT_NEEDED names; the device supplies the real
# libGLESv3.so, libEGL.so, liblog.so, libaaudio.so and libOpenSLES.so at runtime.
printf 'void dsomo_link_stub(void) {}\n' > "$BUILD/stub/stub.c"
for lib in GLESv3 EGL log aaudio OpenSLES; do
    "$CLANG" -shared -fPIC -Wl,-soname,"lib$lib.so" "$BUILD/stub/stub.c" \
        -o "$BUILD/stub/lib$lib.so"
done
"$CLANGXX" -shared -nostdlib++ -Wl,--as-needed \
    -o "$BUILD/libs/libdsomo.so" "${NATIVE_OBJECTS[@]}" \
    -L"$BUILD/stub" -Wl,--no-as-needed -lGLESv3 -lEGL -llog -laaudio -lOpenSLES

echo "[6/7] Packaging APK"
"$AAPT" package -f -M "$BUILD/AndroidManifest.xml" -S "$RES_DIR" \
    -I "$ANDROID_JAR" -F "$BUILD/app-unsigned.apk" "$BUILD/dex"
cp "$BUILD/libs/libdsomo.so" "$BUILD/apk-lib/lib/arm64-v8a/libdsomo.so"
(cd "$BUILD/apk-lib" && "$AAPT" add "$BUILD/app-unsigned.apk" \
    lib/arm64-v8a/libdsomo.so >/dev/null)

echo "[7/7] Aligning, signing and verifying APK"
UNSIGNED="$BUILD/app-unsigned.apk"
if [ -n "$ZIPALIGN" ]; then
    "$ZIPALIGN" -f 4 "$UNSIGNED" "$BUILD/app-aligned.apk"
    UNSIGNED="$BUILD/app-aligned.apk"
else
    echo "warning: zipalign not found; packaging unaligned APK" >&2
fi
"$KEYTOOL" -genkeypair -keystore "$BUILD/debug.keystore" -storepass android \
    -alias androiddebugkey -keypass android -keyalg RSA -keysize 2048 \
    -validity 10000 -dname "CN=Android Debug,O=Android,C=US" -noprompt \
    >/dev/null 2>&1
APK="$BUILD/DSomo-0.1.0-phase1-debug-arm64.apk"
"$APKSIGNER" sign --ks "$BUILD/debug.keystore" --ks-pass pass:android \
    --key-pass pass:android --out "$APK" "$UNSIGNED"
"$APKSIGNER" verify --verbose "$APK"

echo "Built: $APK"
