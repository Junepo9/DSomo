package org.dsomo.nds;

/** Fixed JNI boundary to the native emulator and GL renderer. */
public final class NdsNative {
    static {
        System.loadLibrary("dsomo");
    }

    private NdsNative() {
    }

    public static native int nativeInit();

    public static native int nativeLoadRom(byte[] romData);

    public static native int nativeRunFrame();

    public static native long nativeGetFramebuffer();

    public static native int nativeSetInput(int keyMask, int touchX, int touchY,
                                            int touchDown);

    public static native void nativeReleaseFramebuffer();

    public static native int nativeDestroy();

    public static native int nativeGlInit();

    public static native void nativeGlResize(int width, int height);

    public static native int nativeGlDrawFrame();

    public static native void nativeGlShutdown();
}
