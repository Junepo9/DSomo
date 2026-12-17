package org.dsomo.nds;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.util.Log;
import android.widget.Toast;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** GLSurfaceView shell that owns the GL ES 3.0 context and render callbacks. */
public final class NdsSurfaceView extends GLSurfaceView {
    private static final String TAG = "NDS-Emu";

    public NdsSurfaceView(Context context) {
        super(context);
        setEGLContextClientVersion(3);
        setEGLConfigChooser(8, 8, 8, 8, 16, 0);
        setRenderer(new Renderer());
        setRenderMode(RENDERMODE_CONTINUOUSLY);
    }

    private final class Renderer implements GLSurfaceView.Renderer {
        private boolean ready;
        private int lastLoggedError;

        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            final int rc = NdsNative.nativeGlInit();
            ready = rc == 0;
            lastLoggedError = rc;
            if (ready) {
                Log.i(TAG, "PHASE0_SURFACE_READY");
            }
            if (!ready) {
                Log.e(TAG, "nativeGlInit failed: " + rc);
                post(new Runnable() {
                    @Override
                    public void run() {
                        Toast.makeText(getContext(),
                                getContext().getString(R.string.error_gl_init, rc),
                                Toast.LENGTH_LONG).show();
                    }
                });
            }
        }

        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            NdsNative.nativeGlResize(width, height);
        }

        @Override
        public void onDrawFrame(GL10 gl) {
            if (!ready) {
                return;
            }
            final int rc = NdsNative.nativeGlDrawFrame();
            if (rc != 0 && rc != lastLoggedError) {
                lastLoggedError = rc;
                Log.e(TAG, "nativeGlDrawFrame failed: " + rc);
            } else if (rc == 0) {
                lastLoggedError = 0;
            }
        }
    }
}
