/* add.c: Add Up. A sum appears with dots to count. Pick the right
 * answer. Get seven of the ten sums right to win.
 * Author: Thomas Dzubin.
 *
 * Each round makes two small numbers, va and vb. The right answer is their
 * sum, and two wrong answers within three of it are offered beside it in
 * random places. Rows of coloured dots below the sum let a young player
 * count the answer instead of knowing it.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "add.h"

static void add_start(void);
static int add_step(void);
static void add_icon(int x, int y);

const Game game_add = {
    NAME_ADD, COL_LIME, { HELP_ADD_1, HELP_ADD_2, HELP_ADD_3 },
    add_start, add_step, add_icon
};

/* The sum being asked, the three answers offered and which one is right */
static int va;
static int vb;
static int vals[3];
static int correct_idx;
static int sel;                 /* the box under the frame */
/* reveal counts down the frames the answer is shown for */
static int reveal;
static int round_no;
static int right;               /* right answers so far */
static int tick;

/* Make up a new sum; the numbers get bigger as the rounds go on */
static void new_round(void)
{
    int i;
    int j;
    int v;
    int ok;
    /* The biggest number allowed grows from AD_MAX_FIRST in the first round
     * to AD_MAX_LAST in the last, in equal steps */
    int top = AD_MAX_FIRST +
              round_no * (AD_MAX_LAST - AD_MAX_FIRST) / (AD_QUESTIONS - 1);

    va = rnd_range(1, top);
    vb = rnd_range(1, top);
    correct_idx = rnd(3);
    vals[correct_idx] = va + vb;
    /* Fill the other two boxes with wrong answers close to the right one */
    for (i = 0; i < 3; i++) {
        if (i == correct_idx) {
            continue;
        }
        /* Try again until the number is at least 1 and not already offered */
        do {
            v = va + vb + rnd_range(-3, 3);
            ok = v >= 1;
            /* Not the same as the right answer or an earlier wrong one */
            for (j = 0; j < 3; j++) {
                if (j != i && vals[j] == v && (j == correct_idx || j < i)) {
                    ok = 0;
                }
            }
        } while (!ok);
        vals[i] = v;
    }
    sel = 1;                    /* start on the middle box */
    reveal = 0;
}

/* Set up a fresh game */
static void add_start(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        vals[i] = 0;
    }
    round_no = 0;
    right = 0;
    tick = 0;
    fx_clear();
    new_round();
}

/* A row of n dots, centred, for counting */
static void draw_dots(int y, int n, unsigned short col)
{
    int i;
    int x0 = (PLAY_W - n * AD_DOT_STEP) / 2 + AD_DOT_STEP / 2;  /* first centre */

    for (i = 0; i < n; i++) {
        gfx_disc(x0 + i * AD_DOT_STEP, y, AD_DOT_R, col);
    }
}

/* One frame of the game */
static int add_step(void)
{
    char buf[24];

    tick++;
    /* While the answer is on show nothing can be pressed */
    if (reveal > 0) {
        reveal--;
        /* Time to move on: enough right wins, running out of sums loses */
        if (reveal == 0) {
            round_no++;
            if (right >= AD_GOAL) {
                game_score = right * AD_POINTS;
                return GAME_WIN;
            }
            if (round_no >= AD_QUESTIONS) {
                game_score = right * AD_POINTS;
                return GAME_OVER;
            }
            new_round();
        }
    } else {
        /* Otherwise choose a box with Left and Right */
        if ((inp_rep & BTN_LEFT) && sel > 0) {
            sel--;
            snd_play(SND_BLIP);
        }
        if ((inp_rep & BTN_RIGHT) && sel < 2) {
            sel++;
            snd_play(SND_BLIP);
        }
        /* A locks in the choice */
        if (inp_pressed & BTN_A) {
            reveal = AD_REVEAL_FRAMES;
            if (sel == correct_idx) {
                right++;
                snd_play(SND_GOOD);
                fx_burst(PLAY_W / 2, AD_CHOICE_Y, COL_YELLOW, 16);
            } else {
                snd_play(SND_BAD);
            }
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* The sum, then a row of dots for each number */
    sprintf(buf, "%d + %d = ?", va, vb);
    gfx_text_c_sh(AD_Q_Y, buf, gfx_fit_scale(buf, 5), COL_WHITE);
    draw_dots(AD_DOT_Y1, va, COL_CYAN);
    draw_dots(AD_DOT_Y2, vb, COL_YELLOW);
    /* The three answer boxes; once the answer is revealed, the right box is
     * marked */
    ui_choices(AD_CHOICE_Y, 3, vals, sel, reveal > 0, correct_idx, tick);
    fx_step();

    ui_strip_begin();
    sprintf(buf, "OK %d/%d", right, AD_GOAL);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    sprintf(buf, "Q %d/%d", UTIL_MIN(round_no + 1, AD_QUESTIONS), AD_QUESTIONS);
    ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_LIME);
    return GAME_RUN;
}

/* Menu picture: a little sum with its dots */
static void add_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, COL_NAVY);
    gfx_text(x + 6, y + 12, "2+3", 4, COL_WHITE);
    /* Two cyan dots and three yellow dots, to match the sum */
    for (i = 0; i < 2; i++) {
        gfx_disc(x + 16 + i * 14, y + 56, 5, COL_CYAN);
    }
    for (i = 0; i < 3; i++) {
        gfx_disc(x + 54 + i * 14, y + 56, 5, COL_YELLOW);
    }
    ui_tile(x + 30, y + 68, 36, 24, COL_GREEN, COL_WHITE, '5', 3, COL_WHITE);
}
