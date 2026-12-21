/* bash.c: Button Bash. A big picture shows which button to press. Hit
 * it before the bar runs out. Twenty hits win; you can miss three times.
 * Author: Thomas Dzubin.
 *
 * The game keeps the number of the wanted button in "target". The tables
 * buttons[], cols[] and labels[] give, for that number, which input bit to
 * look for, which colour to draw and which word to print.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "bash.h"

static void bash_start(void);
static int bash_step(void);
static void bash_icon(int x, int y);

const Game game_bash = {
    NAME_BASH, COL_PURPLE, { HELP_BASH_1, HELP_BASH_2, HELP_BASH_3 },
    bash_start, bash_step, bash_icon
};

static const unsigned short buttons[BS_TARGETS] = BS_BUTTONS;
static const unsigned short cols[BS_TARGETS] = BS_COLS;
static const char *const labels[BS_TARGETS] = BS_LABELS;

/* The button wanted now, the time left for it and the time allowed */
static int target;
static int time_left;
static int time_max;
static int hits;
static int hearts;
static int feedback;            /* frames of the result flash left */
static int fb_good;             /* 1 if the flash is for a hit, 0 for a miss */
static int tick;

/* Pick another button, never the same one twice running */
static void next_target(void)
{
    int t;

    do {
        t = rnd(BS_TARGETS);
    } while (t == target);
    target = t;
    time_left = time_max;
}

/* Set up a fresh game */
static void bash_start(void)
{
    hits = 0;
    hearts = BS_HEARTS;
    feedback = 0;
    fb_good = 0;
    time_max = BS_TIME0;
    target = -1;                /* nothing yet, so any button may be first */
    next_target();
    tick = 0;
    fx_clear();
}

/* A wrong button or too slow costs a heart */
static void miss(void)
{
    hearts--;
    fb_good = 0;
    feedback = BS_FEEDBACK;
    snd_play(SND_OUCH);
}

/* Draw the cross; the arm for direction d (0 up .. 3 right) is lit */
static void draw_pad(int d)
{
    int r = BS_R;

    /* The two bars of the cross */
    gfx_rect(BS_CX - 18, BS_CY - r, 36, 2 * r, COL_PURPLE);
    gfx_rect(BS_CX - r, BS_CY - 18, 2 * r, 36, COL_PURPLE);
    /* Light the arm that stands for the wanted direction */
    switch (d) {
    case 0:
        gfx_rect(BS_CX - 18, BS_CY - r, 36, r, COL_YELLOW);
        break;
    case 1:
        gfx_rect(BS_CX - 18, BS_CY, 36, r, COL_YELLOW);
        break;
    case 2:
        gfx_rect(BS_CX - r, BS_CY - 18, r, 36, COL_YELLOW);
        break;
    default:
        gfx_rect(BS_CX, BS_CY - 18, r, 36, COL_YELLOW);
        break;
    }
    /* White outlines, and a purple middle that covers the join */
    gfx_frame(BS_CX - 18, BS_CY - r, 36, 2 * r, 2, COL_WHITE);
    gfx_frame(BS_CX - r, BS_CY - 18, 2 * r, 36, 2, COL_WHITE);
    gfx_rect(BS_CX - 16, BS_CY - 16, 32, 32, COL_PURPLE);
}

/* One frame of the game */
static int bash_step(void)
{
    int i;
    int pressed_target = 0;     /* the wanted button went down this frame */
    int pressed_other = 0;      /* some other button went down this frame */
    int bar;                    /* the width of the time bar in pixels */
    int hurry;                  /* 1 when less than a third of the time is left */
    char buf[24];
    unsigned short fb_col;      /* the colour of the result flash */
    unsigned short bar_col;
    const char *fb_text;

    tick++;
    /* Showing GREAT or OOPS; the game waits for it to finish */
    if (feedback > 0) {
        feedback--;
        if (feedback == 0) {
            /* All the hits made: won */
            if (hits >= BS_GOAL) {
                game_score = hits * BS_POINTS + hearts * BS_POINTS_HEART;
                return GAME_WIN;
            }
            if (hearts <= 0) {
                game_score = hits * BS_POINTS;
                return GAME_OVER;
            }
            next_target();
        }
    } else {
        /* See whether the wanted button or some other one went down */
        for (i = 0; i < BS_TARGETS; i++) {
            /* Only the buttons that have just gone down count */
            if (inp_pressed & buttons[i]) {
                if (i == target) {
                    pressed_target = 1;
                } else {
                    pressed_other = 1;
                }
            }
        }
        /* A right hit shortens the time allowed for the next one */
        if (pressed_target) {
            hits++;
            fb_good = 1;
            feedback = BS_FEEDBACK;
            time_max = UTIL_MAX(BS_TIME_MIN, time_max - BS_TIME_STEP);
            snd_play(SND_GOOD);
            fx_burst(BS_CX, BS_CY, cols[target], 14);
        } else if (pressed_other) {
            miss();
        } else {
            /* Nothing pressed yet, so the clock runs */
            time_left--;
            if (time_left <= 0) {
                miss();
            }
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* The first four targets are directions, the rest are lettered buttons */
    if (target < 4) {
        draw_pad(target);
    } else {
        gfx_disc(BS_CX, BS_CY, BS_R, COL_WHITE);
        gfx_disc(BS_CX, BS_CY, BS_R - 4, cols[target]);
        gfx_char(BS_CX - 32, BS_CY - 32, labels[target][0], 8, COL_WHITE);
    }
    /* Frame the screen in the colour of the result */
    if (feedback > 0) {
        if (fb_good) {
            fb_col = COL_LIME;
            fb_text = "GREAT!";
        } else {
            fb_col = COL_ORANGE;
            fb_text = "OOPS";
        }
        gfx_frame(0, 0, PLAY_W, PLAY_H, 6, fb_col);
        gfx_text_c_sh(BS_CY + BS_R + 10, fb_text, 3, fb_col);
    } else {
        /* Otherwise say which button and draw the shrinking time bar */
        sprintf(buf, "PRESS %s", labels[target]);
        gfx_text_c_sh(BS_CY + BS_R + 10, buf, gfx_fit_scale(buf, 3),
                      COL_WHITE);
        /* The bar is the fraction of time left, times its full width. It
         * turns orange for the last third, as a warning. */
        bar = (PLAY_W - 40) * time_left / time_max;
        if (time_left * 3 < time_max) {
            hurry = 1;
        } else {
            hurry = 0;
        }
        if (hurry) {
            bar_col = COL_ORANGE;
        } else {
            bar_col = COL_LIME;
        }
        /* Take the 4 pixels of border off, but never go below 0 */
        if (bar > 4) {
            bar = bar - 4;
        } else {
            bar = 0;
        }
        gfx_rect(20, PLAY_H - 22, PLAY_W - 40, 12, COL_WHITE);
        gfx_rect(22, PLAY_H - 20, PLAY_W - 44, 8, COL_NAVY);
        gfx_rect(22, PLAY_H - 20, bar, 8, bar_col);
    }
    fx_step();

    ui_strip_begin();
    sprintf(buf, "HITS %d/%d", hits, BS_GOAL);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: the cross with its top arm lit */
static void bash_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_NAVY);
    gfx_rect(x + 30, y + 6, 36, 84, COL_PURPLE);
    gfx_rect(x + 6, y + 30, 84, 36, COL_PURPLE);
    gfx_rect(x + 30, y + 6, 36, 24, COL_YELLOW);
    gfx_frame(x + 30, y + 6, 36, 84, 2, COL_WHITE);
    gfx_frame(x + 6, y + 30, 84, 36, 2, COL_WHITE);
    gfx_rect(x + 32, y + 32, 32, 32, COL_PURPLE);
}
