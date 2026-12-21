/* dig.c: Treasure. Four chests are buried in the sand. Dig a hole and
 * the colour tells you how close a chest is: orange is hot, yellow is warm
 * and blue is cold. You only get twelve digs.
 * Author: Thomas Dzubin.
 *
 * The beach is a grid of boxes numbered 0 upward, row by row, so box
 * number n is in column n % DG_COLS and row n / DG_COLS. Three arrays of
 * the same size record, for each box, whether a chest is buried there, what
 * has been done to it, and what hint its hole showed.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "dig.h"

static void dig_start(void);
static int dig_step(void);
static void dig_icon(int x, int y);

const Game game_dig = {
    NAME_DIG, COL_GOLD, { HELP_DIG_1, HELP_DIG_2, HELP_DIG_3 },
    dig_start, dig_step, dig_icon
};

static const unsigned short hint_cols[3] = DG_HINT_COLS;
static const char *const hint_text[3] = DG_HINT_TEXT;

static unsigned char chest[DG_CELLS];      /* a chest is buried here */
static unsigned char state[DG_CELLS];      /* 0 sand, 1 hole, 2 chest found */
static unsigned char hint[DG_CELLS];       /* 0 hot, 1 warm, 2 cold */
static int cursor;                      /* the box under the frame */
static int found;                       /* chests found */
static int digs;                        /* digs left */
static int msg;                         /* hint shown under the sand, or -1 */
static int end_timer;                   /* frames before the game ends */
static int end_state;                   /* GAME_RUN until it is decided */
static int tick;

/* Bury the chests and set up a fresh game */
static void dig_start(void)
{
    int i;
    int c;

    /* Start with an untouched beach */
    for (i = 0; i < DG_CELLS; i++) {
        chest[i] = 0;
        state[i] = 0;
        hint[i] = 2;
    }
    /* Bury each chest in a box that does not have one yet */
    for (i = 0; i < DG_CHESTS; i++) {
        do {
            c = rnd(DG_CELLS);
        } while (chest[c]);
        chest[c] = 1;
    }
    cursor = DG_CELLS / 2;
    found = 0;
    digs = DG_DIGS;
    msg = -1;
    end_timer = 0;
    end_state = GAME_RUN;
    tick = 0;
    fx_clear();
}

/* Steps (up, down, left or right, counted along both axes) from cell to the
 * nearest chest that has not been found yet */
static int nearest(int cell)
{
    int i;
    int d;
    int dx;                     /* the distance across and the distance down */
    int dy;
    int best = 99;              /* bigger than any real distance */
    int cx = cell % DG_COLS;
    int cy = cell / DG_COLS;

    /* Look at every chest still hidden and keep the shortest distance */
    for (i = 0; i < DG_CELLS; i++) {
        /* Chests already dug up no longer count */
        if (chest[i] && state[i] != 2) {
            /* Each distance is made positive by subtracting the smaller from
             * the larger */
            if (i % DG_COLS > cx) {
                dx = i % DG_COLS - cx;
            } else {
                dx = cx - i % DG_COLS;
            }
            if (i / DG_COLS > cy) {
                dy = i / DG_COLS - cy;
            } else {
                dy = cy - i / DG_COLS;
            }
            d = dx + dy;
            if (d < best) {
                best = d;
            }
        }
    }
    return best;
}

/* Dig where the frame is */
static void do_dig(void)
{
    int d;
    int x = DG_X0 + (cursor % DG_COLS) * DG_CELL + DG_CELL / 2;
    int y = DG_Y0 + (cursor / DG_COLS) * DG_CELL + DG_CELL / 2;

    /* This box has been dug already */
    if (state[cursor] != 0) {
        snd_play(SND_MISS);
        return;
    }
    digs--;
    /* Struck a chest, or else leave a hole with a hint in it */
    if (chest[cursor]) {
        state[cursor] = 2;
        found++;
        snd_play(SND_FANFARE);
        fx_burst(x, y, COL_GOLD, 20);
        msg = -1;
    } else {
        /* An empty box: the hint depends on how near the closest chest is.
         * One step or less is hot, two is warm, more is cold. */
        state[cursor] = 1;
        d = nearest(cursor);
        if (d <= 1) {
            hint[cursor] = 0;
        } else if (d == 2) {
            hint[cursor] = 1;
        } else {
            hint[cursor] = 2;
        }
        msg = hint[cursor];
        snd_play(SND_STAMP);
        fx_burst(x, y, DG_HOLE, 6);
    }
    /* All chests found wins; running out of digs loses */
    if (found >= DG_CHESTS) {
        end_timer = DG_FOUND_FRAMES;
        end_state = GAME_WIN;
        game_score = found * DG_POINTS_CHEST + digs * DG_POINTS_DIG;
    } else if (digs <= 0) {
        end_timer = DG_END_FRAMES;
        end_state = GAME_OVER;
        game_score = found * DG_POINTS_CHEST;
    }
}

/* A little treasure chest built from rectangles */
static void draw_chest(int x, int y)
{
    gfx_rect(x + 5, y + 10, 26, 18, COL_BROWN);     /* the box */
    gfx_rect(x + 5, y + 10, 26, 6, COL_ORANGE);     /* the lid */
    gfx_rect(x + 5, y + 10, 26, 2, COL_YELLOW);     /* a highlight */
    gfx_rect(x + 16, y + 16, 4, 6, COL_GOLD);       /* the lock */
    gfx_frame(x + 5, y + 10, 26, 18, 1, COL_BLACK); /* an outline */
}

/* One frame of the game */
static int dig_step(void)
{
    int i;
    int x;
    int y;
    char buf[16];
    unsigned short frame_col;

    tick++;
    /* After the last dig, pause before the result screen */
    if (end_timer > 0) {
        end_timer--;
        if (end_timer == 0) {
            return end_state;
        }
    } else {
        /* Otherwise move the frame about the grid, stopping at the edges */
        if ((inp_rep & BTN_LEFT) && cursor % DG_COLS > 0) {
            cursor--;
        }
        if ((inp_rep & BTN_RIGHT) && cursor % DG_COLS < DG_COLS - 1) {
            cursor++;
        }
        if ((inp_rep & BTN_UP) && cursor >= DG_COLS) {
            cursor -= DG_COLS;
        }
        if ((inp_rep & BTN_DOWN) && cursor < DG_CELLS - DG_COLS) {
            cursor += DG_COLS;
        }
        if (inp_pressed & BTN_A) {
            do_dig();
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* Draw each box as sand, a hole with its hint, or a chest */
    for (i = 0; i < DG_CELLS; i++) {
        x = DG_X0 + (i % DG_COLS) * DG_CELL;
        y = DG_Y0 + (i / DG_COLS) * DG_CELL;
        gfx_rect(x + 1, y + 1, DG_CELL - 2, DG_CELL - 2, DG_SAND);
        if (state[i] == 1) {
            /* A hole, with a coloured spot in it for the hint */
            gfx_disc(x + DG_CELL / 2, y + DG_CELL / 2, 13, DG_HOLE);
            gfx_disc(x + DG_CELL / 2, y + DG_CELL / 2, 8, hint_cols[hint[i]]);
        } else if (state[i] == 2) {
            gfx_rect(x + 1, y + 1, DG_CELL - 2, DG_CELL - 2, DG_HOLE);
            draw_chest(x, y);
        } else if (end_state == GAME_OVER && chest[i]) {
            /* When the game is lost, show where the chests were */
            draw_chest(x, y);
        }
    }
    /* The frame flashes while there is still digging to do */
    if (end_timer == 0) {
        x = DG_X0 + (cursor % DG_COLS) * DG_CELL;
        y = DG_Y0 + (cursor / DG_COLS) * DG_CELL;
        if ((tick / 6) & 1) {
            frame_col = COL_YELLOW;
        } else {
            frame_col = COL_WHITE;
        }
        gfx_frame(x, y, DG_CELL, DG_CELL, 3, frame_col);
    }
    if (msg >= 0) {
        gfx_text_c_sh(DG_MSG_Y, hint_text[msg], 2, hint_cols[msg]);
    }
    fx_step();

    ui_strip_begin();
    sprintf(buf, "BOX %d/%d", found, DG_CHESTS);
    ui_strip_text(STRIP_PAD_X, buf, COL_GOLD);
    sprintf(buf, "DIG %d", digs);
    ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_WHITE);
    return GAME_RUN;
}

/* Menu picture: two holes and a chest */
static void dig_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, DG_SAND);
    gfx_disc(x + 22, y + 24, 14, DG_HOLE);
    gfx_disc(x + 22, y + 24, 9, COL_CYAN);
    gfx_disc(x + 72, y + 30, 14, DG_HOLE);
    gfx_disc(x + 72, y + 30, 9, COL_ORANGE);
    gfx_rect(x + 28, y + 52, 40, 30, COL_BROWN);
    gfx_rect(x + 28, y + 52, 40, 10, COL_ORANGE);
    gfx_rect(x + 28, y + 52, 40, 3, COL_YELLOW);
    gfx_rect(x + 44, y + 62, 8, 10, COL_GOLD);
    gfx_frame(x + 28, y + 52, 40, 30, 2, COL_BLACK);
}
