/* ui_consts.h: constants for the shared drawing helpers in ui.c.
 * Author: Thomas Dzubin.
 */
#ifndef UI_CONSTS_H
#define UI_CONSTS_H

/* Burst squares */
#define FX_MAX          48      /* most squares flying at once */
#define FX_SPEED        12      /* quarter pixels per frame */
#define FX_GRAVITY      1       /* added to the downward speed each frame */
#define FX_LIFE_MIN     12      /* a square lives this many frames at least */
#define FX_LIFE_MAX     26      /* and this many at most */

/* Status line: offsets down from STATUS_Y, in pixels */
#define STRIP_PAD       4
#define STRIP_TEXT_Y    6
#define STRIP_HEART_Y   8

/* The numbered answer boxes */
#define CHOICE_W        64
#define CHOICE_H        44
#define CHOICE_GAP      12
#define CHOICE_SCALE    4

/* The battery picture */
#define BATT_W          24
#define BATT_H          12

#endif
