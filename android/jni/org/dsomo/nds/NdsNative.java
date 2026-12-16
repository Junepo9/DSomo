package org.dsomo.nds;

/** Fixed JNI boundary to the native emulator and GL renderer. */
public final class NdsNative {
    static {
        System.loadLibrary("dsomo");
    }

    private NdsNative() {
    }

    public static native int nativeInit();

    /** Legacy/fallback byte-array loader; SAF uses nativeLoadRomFd. */
    public static native int nativeLoadRom(byte[] romData);

    /**
     * Load a ROM from a Storage Access Framework file descriptor. `fd` is an
     * owned/open descriptor from ContentResolver/ParcelFileDescriptor and
     * `size` is its byte length. No path-based JNI loader exists.
     */
    public static native int nativeLoadRomFd(int fd, long size);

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
