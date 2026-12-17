package org.dsomo.nds;

import android.view.KeyEvent;

/**
 * Converts Android key and touch events into NDS key/touch state and pushes
 * every state change through nativeSetInput's lock-free SPSC queue.
 */
final class NdsInput {
    private static final int KEY_A = 1 << 0;
    private static final int KEY_B = 1 << 1;
    private static final int KEY_SELECT = 1 << 2;
    private static final int KEY_START = 1 << 3;
    private static final int KEY_RIGHT = 1 << 4;
    private static final int KEY_LEFT = 1 << 5;
    private static final int KEY_UP = 1 << 6;
    private static final int KEY_DOWN = 1 << 7;
    private static final int KEY_R = 1 << 8;
    private static final int KEY_L = 1 << 9;
    private static final int KEY_X = 1 << 10;
    private static final int KEY_Y = 1 << 11;

    private static int keyMask;
    private static int touchX;
    private static int touchY;
    private static boolean touchDown;

    private NdsInput() {
    }

    static synchronized boolean onKeyEvent(KeyEvent event) {
        final int bit = mapKey(event.getKeyCode());
        if (bit == 0) {
            return false;
        }
        final int next;
        if (event.getAction() == KeyEvent.ACTION_DOWN) {
            next = keyMask | bit;
        } else if (event.getAction() == KeyEvent.ACTION_UP) {
            next = keyMask & ~bit;
        } else {
            return true;
        }
        if (next != keyMask) {
            keyMask = next;
            pushState();
        }
        return true;
    }

    static synchronized void onTouch(boolean down, int x, int y) {
        final boolean nextDown = down && x >= 0 && x < 256 && y >= 0 && y < 192;
        final int nextX = nextDown ? x : 0;
        final int nextY = nextDown ? y : 0;
        if (nextDown != touchDown || nextX != touchX || nextY != touchY) {
            touchDown = nextDown;
            touchX = nextX;
            touchY = nextY;
            pushState();
        }
    }

    static synchronized void reset() {
        if (keyMask != 0 || touchDown || touchX != 0 || touchY != 0) {
            keyMask = 0;
            touchDown = false;
            touchX = 0;
            touchY = 0;
            pushState();
        }
    }

    private static void pushState() {
        NdsNative.nativeSetInput(keyMask, touchX, touchY, touchDown ? 1 : 0);
    }

    private static int mapKey(int keyCode) {
        switch (keyCode) {
        case KeyEvent.KEYCODE_BUTTON_A:
        case KeyEvent.KEYCODE_DPAD_CENTER:
        case KeyEvent.KEYCODE_SPACE:
            return KEY_A;
        case KeyEvent.KEYCODE_BUTTON_B:
            return KEY_B;
        case KeyEvent.KEYCODE_BUTTON_X:
            return KEY_X;
        case KeyEvent.KEYCODE_BUTTON_Y:
            return KEY_Y;
        case KeyEvent.KEYCODE_BUTTON_L1:
            return KEY_L;
        case KeyEvent.KEYCODE_BUTTON_R1:
            return KEY_R;
        case KeyEvent.KEYCODE_BUTTON_SELECT:
        case KeyEvent.KEYCODE_TAB:
            return KEY_SELECT;
        case KeyEvent.KEYCODE_BUTTON_START:
        case KeyEvent.KEYCODE_ENTER:
            return KEY_START;
        case KeyEvent.KEYCODE_DPAD_LEFT:
            return KEY_LEFT;
        case KeyEvent.KEYCODE_DPAD_RIGHT:
            return KEY_RIGHT;
        case KeyEvent.KEYCODE_DPAD_UP:
            return KEY_UP;
        case KeyEvent.KEYCODE_DPAD_DOWN:
            return KEY_DOWN;
        default:
            return 0;
        }
    }
}
