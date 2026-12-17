package org.dsomo.nds;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.util.Log;
import android.view.MotionEvent;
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
        setFocusable(true);
        setFocusableInTouchMode(true);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        final int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN ||
                action == MotionEvent.ACTION_MOVE ||
                action == MotionEvent.ACTION_UP ||
                action == MotionEvent.ACTION_CANCEL) {
            final boolean down = action == MotionEvent.ACTION_DOWN ||
                                 action == MotionEvent.ACTION_MOVE;
            int touchX = -1;
            int touchY = -1;
            if (down && getWidth() > 0 && getHeight() > 0) {
                final int[] xy = mapToTouch(event.getX(), event.getY());
                touchX = xy[0];
                touchY = xy[1];
            }
            NdsInput.onTouch(down, touchX, touchY);
            if (action == MotionEvent.ACTION_DOWN) {
                requestFocus();
            }
            return true;
        }
        return super.onTouchEvent(event);
    }

    private int[] mapToTouch(float viewX, float viewY) {
        final float viewW = getWidth();
        final float viewH = getHeight();
        final float frameAspect = 256.0f / 384.0f;
        final float viewAspect = viewW / viewH;
        final float fitW;
        final float fitH;
        final float originX;
        final float originY;
        if (viewAspect > frameAspect) {
            fitH = viewH;
            fitW = viewH * frameAspect;
            originX = (viewW - fitW) * 0.5f;
            originY = 0.0f;
        } else {
            fitW = viewW;
            fitH = viewW / frameAspect;
            originX = 0.0f;
            originY = (viewH - fitH) * 0.5f;
        }
        final float u = clamp((viewX - originX) / fitW);
        final float v = clamp((viewY - originY) / fitH);
        final int fullX = Math.min(255, (int) (u * 256.0f));
        final int fullY = Math.min(383, (int) (v * 384.0f));
        if (fullY < 192) {
            return new int[] {-1, -1};
        }
        return new int[] {fullX, fullY - 192};
    }

    private static float clamp(float value) {
        if (value < 0.0f) {
            return 0.0f;
        }
        if (value > 0.999999f) {
            return 0.999999f;
        }
        return value;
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
