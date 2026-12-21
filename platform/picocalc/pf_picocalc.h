/* pf_picocalc.h: key map, picture size and timing for the PicoCalc. Only
 * platform_picocalc.c includes this file; the pins belong to the drivers in
 * picocalc-text-starter.
 * Author: Thomas Dzubin.
 */
#ifndef PF_PICOCALC_H
#define PF_PICOCALC_H

/* The buttons of the games on the keyboard: arrows are the D-pad, the
 * letter keys are the buttons of the same name, Enter and Space are also A,
 * and Esc is also Y. Letters are matched in lower case. */
#define PF_KEY_MAP { \
    { KEY_UP, BTN_UP }, { KEY_DOWN, BTN_DOWN }, \
    { KEY_LEFT, BTN_LEFT }, { KEY_RIGHT, BTN_RIGHT }, \
    { 'a', BTN_A }, { KEY_ENTER, BTN_A }, { KEY_RETURN, BTN_A }, \
    { KEY_SPACE, BTN_A }, \
    { 'b', BTN_B }, { 'x', BTN_X }, \
    { 'y', BTN_Y }, { KEY_ESC, BTN_Y } \
}
#define PF_KEY_BOOTSEL      '~'     /* Shift and backtick: USB loader */

/* Where the picture goes. PF_TOP_SKIP keeps it clear of that many rows at
 * the top, for a screen with a faulty top edge; the picture is then smaller
 * and centred below. */
#ifndef PF_TOP_SKIP
#define PF_TOP_SKIP         0
#endif
#define PF_OUT_H            (HEIGHT - PF_TOP_SKIP)
#define PF_OUT_W            PF_OUT_H
#define PF_OUT_X            ((WIDTH - PF_OUT_W) / 2)
#define PF_OUT_Y            PF_TOP_SKIP
#define PF_BAND_ROWS        8       /* rows stretched and sent at a time */

/* Keyboard controller, looked after by the second core */
#define PF_KEY_POLL_MS      8
#define PF_KEY_DRAIN        8       /* most events taken in one go */
#define PF_SB_REG_VERSION   0x01
#define PF_SB_SETTLE_MS     16      /* between asking and reading */
#define PF_SB_TIMEOUT_US    500000u
#define PF_BATTERY_MS       5000
#define PF_BATTERY_TRIES    3       /* give up after this many failures */
#define PF_BACKLIGHT_DEFAULT 200

/* Sound below this many hertz is treated as silence */
#define PF_TONE_MIN_HZ      120

/* After waking, longest wait for the keys to be let go */
#define PF_WAKE_WAIT_MS     2000
#define PF_WAKE_POLL_MS     50

#endif
