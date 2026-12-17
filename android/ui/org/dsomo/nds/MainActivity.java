package org.dsomo.nds;

import android.app.Activity;
import android.os.Bundle;
import android.util.Log;
import android.view.KeyEvent;
import android.widget.Toast;

/**
 * Minimal shell: a dedicated emulation thread calls nativeRunFrame at 60 Hz
 * while GLSurfaceView's GL thread uploads and blits the published frame.
 */
public final class MainActivity extends Activity {
    private static final String TAG = "NDS-Emu";
    private static final long FRAME_PERIOD_NS = 16666667L;

    private NdsSurfaceView surfaceView;
    private Thread emulationThread;
    private volatile boolean running;
    private boolean nativeReady;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        final int rc = NdsNative.nativeInit();
        if (rc != 0) {
            Toast.makeText(this, getString(R.string.error_native_init, rc),
                    Toast.LENGTH_LONG).show();
            finish();
            return;
        }
        nativeReady = true;
        Log.i(TAG, "PHASE0_JNI_LOADED");
        surfaceView = new NdsSurfaceView(this);
        setContentView(surfaceView);
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (!nativeReady) {
            return;
        }
        surfaceView.onResume();
        startEmulation();
    }

    @Override
    protected void onPause() {
        stopEmulation();
        NdsInput.reset();
        if (surfaceView != null) {
            surfaceView.onPause();
        }
        super.onPause();
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (NdsInput.onKeyEvent(event)) {
            return true;
        }
        return super.onKeyDown(keyCode, event);
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        if (NdsInput.onKeyEvent(event)) {
            return true;
        }
        return super.onKeyUp(keyCode, event);
    }

    @Override
    protected void onDestroy() {
        stopEmulation();
        if (nativeReady) {
            NdsNative.nativeDestroy();
            nativeReady = false;
        }
        super.onDestroy();
    }

    private void startEmulation() {
        if (emulationThread != null && emulationThread.isAlive()) {
            return;
        }
        running = true;
        emulationThread = new Thread(new Runnable() {
            @Override
            public void run() {
                emulationLoop();
            }
        }, "nds-emu");
        emulationThread.setPriority(Thread.NORM_PRIORITY + 1);
        emulationThread.start();
    }

    private void stopEmulation() {
        running = false;
        final Thread thread = emulationThread;
        emulationThread = null;
        if (thread == null) {
            return;
        }
        thread.interrupt();
        try {
            thread.join(2000L);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        if (thread.isAlive()) {
            Log.w(TAG, "emulation thread did not stop within timeout");
        }
    }

    private void emulationLoop() {
        long nextFrame = System.nanoTime();
        int loggedErrors = 0;
        while (running) {
            final int rc = NdsNative.nativeRunFrame();
            if (rc != 0 && loggedErrors < 3) {
                Log.e(TAG, "nativeRunFrame failed: " + rc);
                ++loggedErrors;
            }
            nextFrame += FRAME_PERIOD_NS;
            final long remaining = nextFrame - System.nanoTime();
            if (remaining > 2000000L) {
                try {
                    Thread.sleep(remaining / 1000000L, (int) (remaining % 1000000L));
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    break;
                }
            } else if (remaining < -FRAME_PERIOD_NS * 4L) {
                nextFrame = System.nanoTime();
            }
        }
    }
}
