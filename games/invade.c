/* invade.c: Invaders. Rows of space bugs march across the sky and
 * drop down a step at the edges. Shoot them all before they land.
 * Author: Thomas Dzubin.
 *
 * The invaders are a block described by a grid of 0 and 1 (alive[row][col])
 * and one top left position (form_x, form_y). An invader's place on the
 * screen is that position plus its column and row times the cell size, so
 * moving the whole block is just changing form_x and form_y.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "invade.h"

static void invade_start(void);
static int invade_step(void);
static void invade_icon(int x, int y);

const Game game_invade = {
    NAME_INVADE, COL_MAGENTA, { HELP_INVADE_1, HELP_INVADE_2, HELP_INVADE_3 },
    invade_start, invade_step, invade_icon
};

static const unsigned short row_cols[IV_ROWS] = IV_ROW_COLS;

/* Which invaders are still there and where the block of them is */
static unsigned char alive[IV_ROWS][IV_COLS];
static int left_count;          /* how many are still alive */
static int form_x;              /* left edge of column 0, on screen or not */
static int form_y;
static int dir;                 /* 1 moving right, -1 moving left */
static int step_timer;          /* frames until the block next moves */
/* The ship, its shots, and the bombs falling from the invaders */
static int ship_x;
static int shots_x[IV_MAX_SHOTS];
static int shots_y[IV_MAX_SHOTS];
static int shots_on[IV_MAX_SHOTS];
static int bombs_x[IV_MAX_BOMBS];
static int bombs_y[IV_MAX_BOMBS];
static int bombs_on[IV_MAX_BOMBS];
static int hearts;
static int invincible;          /* safe frames left after a hit */
static int score;
static int tick;

/* Set up a fresh game with a full block of invaders */
static void invade_start(void)
{
    int r;
    int c;
    int i;

    /* Every invader starts alive */
    for (r = 0; r < IV_ROWS; r++) {
        for (c = 0; c < IV_COLS; c++) {
            alive[r][c] = 1;
        }
    }
    left_count = IV_ROWS * IV_COLS;
    form_x = 0;
    form_y = IV_Y0;
    dir = 1;
    step_timer = 10;
    ship_x = PLAY_W / 2;
    /* No shots or bombs in flight */
    for (i = 0; i < IV_MAX_SHOTS; i++) {
        shots_on[i] = 0;
    }
    for (i = 0; i < IV_MAX_BOMBS; i++) {
        bombs_on[i] = 0;
    }
    hearts = IV_HEARTS;
    invincible = 0;
    score = 0;
    tick = 0;
}

/* Do two rectangles overlap? They do when each starts before the other
 * ends, both across and down. */
static int overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw,
                   int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

/* The first and last columns that still have an invader in them. The two
 * answers are passed back through pointers. */
static void used_columns(int *first, int *last)
{
    int r;
    int c;

    *first = IV_COLS;
    *last = 0;
    /* Look at every invader and note the outermost ones still alive */
    for (r = 0; r < IV_ROWS; r++) {
        for (c = 0; c < IV_COLS; c++) {
            if (alive[r][c]) {
                *first = UTIL_MIN(*first, c);
                *last = UTIL_MAX(*last, c);
            }
        }
    }
}

/* Move the formation one step sideways, or down at the edge */
static void march(void)
{
    int first;
    int last;
    int min_x;
    int max_x;

    /* How far left and right form_x may go. Columns shot away at either side
     * no longer count, so the block travels on until the outermost invader
     * left reaches the edge; form_x is then negative on the left side */
    used_columns(&first, &last);
    min_x = -first * IV_CELL_W;
    max_x = PLAY_W - (last + 1) * IV_CELL_W;

    /* At the edge the block turns round and comes one step lower */
    if ((dir > 0 && form_x + IV_STEP_X > max_x) ||
        (dir < 0 && form_x - IV_STEP_X < min_x)) {
        dir = -dir;
        form_y += IV_STEP_DOWN;
        snd_play(SND_STEP);
    } else {
        form_x += dir * IV_STEP_X;
    }
}

/* Now and then an invader drops a bomb */
static void drop_bomb(void)
{
    int i;
    int c;
    int r;
    int tries;

    /* Look for a free bomb slot */
    for (i = 0; i < IV_MAX_BOMBS; i++) {
        if (!bombs_on[i]) {
            /* Try a few columns, since some may be empty by now */
            for (tries = 0; tries < 8; tries++) {
                c = rnd(IV_COLS);
                /* The bomb comes from the lowest invader left in that column */
                for (r = IV_ROWS - 1; r >= 0; r--) {
                    /* The first one found from the bottom drops it */
                    if (alive[r][c]) {
                        bombs_on[i] = 1;
                        bombs_x[i] = form_x + c * IV_CELL_W + IV_CELL_W / 2;
                        bombs_y[i] = form_y + r * IV_CELL_H + IV_CELL_H;
                        return;
                    }
                }
            }
            return;
        }
    }
}

/* The lowest row that still has an invader in it */
static int lowest_row(void)
{
    int r;
    int c;

    /* Search from the bottom row upwards */
    for (r = IV_ROWS - 1; r >= 0; r--) {
        for (c = 0; c < IV_COLS; c++) {
            if (alive[r][c]) {
                return r;
            }
        }
    }
    return 0;
}

/* One frame of the game */
static int invade_step(void)
{
    int i;
    int r;
    int c;
    int ax;                     /* an invader's top left corner on screen */
    int ay;

    tick++;
    if (inp_held & BTN_LEFT) {
        ship_x -= IV_PLAYER_SPEED;
    }
    if (inp_held & BTN_RIGHT) {
        ship_x += IV_PLAYER_SPEED;
    }
    ship_x = util_clamp(ship_x, 8, PLAY_W - 8);

    /* A fires, if a shot is free */
    if (inp_pressed & BTN_A) {
        /* Look for a shot that is not already flying */
        for (i = 0; i < IV_MAX_SHOTS; i++) {
            /* Start it at the nose of the ship */
            if (!shots_on[i]) {
                shots_on[i] = 1;
                shots_x[i] = ship_x;
                shots_y[i] = IV_PLAYER_Y - 4;
                snd_play(SND_SHOOT);
                break;
            }
        }
    }

    /* The block marches on a timer that gets shorter as fewer are left */
    step_timer--;
    if (step_timer <= 0) {
        march();
        step_timer = IV_STEP_BASE + left_count / IV_STEP_DIV;
    }
    /* A small chance each frame that a bomb is dropped */
    if (rnd(100) < IV_BOMB_PCT) {
        drop_bomb();
    }

    /* Move each shot up and see what it hits */
    for (i = 0; i < IV_MAX_SHOTS; i++) {
        if (!shots_on[i]) {
            continue;           /* not in flight */
        }
        shots_y[i] -= IV_SHOT_SPEED;
        if (shots_y[i] < -8) {
            shots_on[i] = 0;
            continue;
        }
        /* Test it against every invader still alive */
        for (r = 0; r < IV_ROWS && shots_on[i]; r++) {
            /* Every column of this row */
            for (c = 0; c < IV_COLS; c++) {
                ax = form_x + c * IV_CELL_W + 4;
                ay = form_y + r * IV_CELL_H + 4;
                /* A hit removes both the invader and the shot */
                if (alive[r][c] &&
                    overlap(shots_x[i] - 1, shots_y[i], 3, 8, ax, ay, 16, 12)) {
                    alive[r][c] = 0;
                    left_count--;
                    shots_on[i] = 0;
                    score += IV_POINTS;
                    fx_burst(ax + 8, ay + 6, row_cols[r], 10);
                    snd_play(SND_HIT);
                    break;
                }
            }
        }
    }

    if (invincible > 0) {
        invincible--;
    }
    /* Move each bomb down; it may miss or it may hit the ship */
    for (i = 0; i < IV_MAX_BOMBS; i++) {
        if (!bombs_on[i]) {
            continue;           /* not falling */
        }
        bombs_y[i] += IV_BOMB_SPEED;
        if (bombs_y[i] > PLAY_H) {
            bombs_on[i] = 0;    /* off the bottom: a miss */
        } else if (invincible == 0 &&
                   overlap(bombs_x[i] - 2, bombs_y[i], 4, 8, ship_x - 6,
                           IV_PLAYER_Y, 12, 16)) {
            /* The ship cannot be hit again for a moment after a hit */
            bombs_on[i] = 0;
            hearts--;
            invincible = IV_INVINCIBLE;
            snd_play(SND_OUCH);
            fx_burst(ship_x, IV_PLAYER_Y + 8, COL_ORANGE, 14);
        }
    }

    /* All cleared wins; no hearts left, or invaders reaching the ship, loses */
    if (left_count <= 0) {
        game_score = score + hearts * IV_POINTS_HEART;
        return GAME_WIN;
    }
    if (hearts <= 0 ||
        form_y + lowest_row() * IV_CELL_H + IV_CELL_H >= IV_PLAYER_Y) {
        game_score = score;
        return GAME_OVER;
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* A few drifting stars, spread about by the multipliers; adding tick / 4
     * to the height makes them slowly slide down */
    for (i = 0; i < 20; i++) {
        gfx_rect((i * 71) % PLAY_W, (i * 47 + tick / 4) % PLAY_H, 2, 2,
                 COL_WHITE);
    }
    /* The invaders, each row in its own colour */
    for (r = 0; r < IV_ROWS; r++) {
        /* Only the invaders still alive are drawn */
        for (c = 0; c < IV_COLS; c++) {
            if (alive[r][c]) {
                gfx_sprite_ex(&spr_bug, form_x + c * IV_CELL_W + 4,
                              form_y + r * IV_CELL_H + 4, 1, 0, 'M',
                              row_cols[r]);
            }
        }
    }
    /* Shots and bombs in flight */
    for (i = 0; i < IV_MAX_SHOTS; i++) {
        if (shots_on[i]) {
            gfx_rect(shots_x[i] - 1, shots_y[i], 3, 8, COL_YELLOW);
        }
    }
    /* Each bomb that is falling */
    for (i = 0; i < IV_MAX_BOMBS; i++) {
        if (bombs_on[i]) {
            gfx_rect(bombs_x[i] - 2, bombs_y[i], 4, 8, COL_ORANGE);
            gfx_rect(bombs_x[i] - 1, bombs_y[i], 2, 4, COL_YELLOW);
        }
    }
    /* The ship flickers after being hit */
    if (invincible == 0 || ((invincible / 4) & 1)) {
        gfx_sprite(&spr_rocket, ship_x - 6, IV_PLAYER_Y, 1, 0);
    }
    fx_step();

    ui_strip_begin();
    ui_strip_score(score);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: rows of invaders above the ship */
static void invade_icon(int x, int y)
{
    int r;
    int c;

    gfx_rect(x, y, 96, 96, COL_NAVY);
    /* Three rows of four invaders */
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 4; c++) {
            gfx_sprite_ex(&spr_bug, x + 4 + c * 22, y + 6 + r * 18, 1, 0, 'M',
                          row_cols[r]);
        }
    }
    gfx_sprite(&spr_rocket, x + 42, y + 72, 1, 0);
    gfx_rect(x + 47, y + 56, 3, 10, COL_YELLOW);
}
