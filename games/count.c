/* count.c: Star Count. A sky full of stars appears. Count them and pick
 * the right number. Get six of the eight rounds right to win.
 * Author: Thomas Dzubin.
 *
 * The stars sit in a grid of cells; "shown" says which cells have a star.
 * Three answers are offered, one of them right. The two wrong ones are
 * within two of the right number, so the player must really count.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "count.h"

static void count_start(void);
static int count_step(void);
static void count_icon(int x, int y);

const Game game_count = {
    NAME_COUNT, COL_YELLOW, { HELP_COUNT_1, HELP_COUNT_2, HELP_COUNT_3 },
    count_start, count_step, count_icon
};

/* Which cells of the grid have a star in them */
static unsigned char shown[CN_CELLS];
static int vals[3];             /* the three numbers offered as answers */
static int answer;              /* the true number of stars */
static int correct_idx;         /* which of the three boxes is right */
static int sel;                 /* the box under the frame */
static int reveal;              /* frames of the answer shown, 0 when asking */
static int round_no;
static int right;               /* right answers so far */
static int tick;

/* Scatter a new lot of stars and make up the three answers */
static void new_round(void)
{
    int i;
    int j;
    int c;
    /* The most stars allowed grows from CN_MAX_FIRST in the first round to
     * CN_MAX_LAST in the last, in equal steps */
    int top = CN_MAX_FIRST +
              round_no * (CN_MAX_LAST - CN_MAX_FIRST) / (CN_ROUNDS - 1);
    int v;
    int ok;

    /* Clear the grid */
    for (i = 0; i < CN_CELLS; i++) {
        shown[i] = 0;
    }
    answer = rnd_range(CN_MIN_STARS, top);
    /* Put the stars in empty cells, one at a time */
    for (i = 0; i < answer; i++) {
        do {
            c = rnd(CN_CELLS);
        } while (shown[c]);
        shown[c] = 1;
    }
    correct_idx = rnd(3);
    vals[correct_idx] = answer;
    /* Fill the other two boxes with wrong answers close to the right one */
    for (i = 0; i < 3; i++) {
        if (i == correct_idx) {
            continue;
        }
        /* Try again until the number is at least 1 and not already offered */
        do {
            v = answer + rnd_range(-2, 2);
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
static void count_start(void)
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

/* One frame of the game */
static int count_step(void)
{
    int i;
    int x;
    int y;
    char buf[16];

    tick++;
    /* While the answer is on show nothing can be pressed */
    if (reveal > 0) {
        reveal--;
        /* Time to move on: enough right wins, running out of rounds loses */
        if (reveal == 0) {
            round_no++;
            if (right >= CN_GOAL) {
                game_score = right * CN_POINTS;
                return GAME_WIN;
            }
            if (round_no >= CN_ROUNDS) {
                game_score = right * CN_POINTS;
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
            reveal = CN_REVEAL_FRAMES;
            if (sel == correct_idx) {
                right++;
                snd_play(SND_GOOD);
                fx_burst(PLAY_W / 2, CN_CHOICE_Y, COL_YELLOW, 16);
            } else {
                snd_play(SND_BAD);
            }
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* Draw a star in each cell that has one, centred in the cell */
    for (i = 0; i < CN_CELLS; i++) {
        if (shown[i]) {
            x = (i % CN_COLS) * CN_CELL_W + (CN_CELL_W - 24) / 2;
            y = CN_Y0 + (i / CN_COLS) * CN_CELL_H + (CN_CELL_H - 24) / 2;
            gfx_sprite(&spr_star, x, y, 2, 0);
        }
    }
    /* The three answer boxes; once the answer is revealed, the right box is
     * marked */
    ui_choices(CN_CHOICE_Y, 3, vals, sel, reveal > 0, correct_idx, tick);
    fx_step();

    ui_strip_begin();
    sprintf(buf, "OK %d/%d", right, CN_GOAL);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    sprintf(buf, "Q %d/%d", UTIL_MIN(round_no + 1, CN_ROUNDS), CN_ROUNDS);
    ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_YELLOW);
    return GAME_RUN;
}

/* Menu picture: a few stars over three answer boxes */
static void count_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_NAVY);
    gfx_sprite(&spr_star, x + 8, y + 6, 2, 0);
    gfx_sprite(&spr_star, x + 60, y + 14, 2, 0);
    gfx_sprite(&spr_star, x + 30, y + 32, 2, 0);
    ui_tile(x + 6, y + 66, 26, 26, COL_PURPLE, COL_WHITE, '2', 3, COL_WHITE);
    ui_tile(x + 35, y + 66, 26, 26, COL_GREEN, COL_WHITE, '3', 3, COL_WHITE);
    ui_tile(x + 64, y + 66, 26, 26, COL_PURPLE, COL_WHITE, '4', 3, COL_WHITE);
}
