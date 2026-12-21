/* hop.c: Road Hop. Hop across two busy roads to the flag side
 * of the screen. Three hearts, four crossings to win.
 * Author: Thomas Dzubin.
 *
 * Each traffic lane has three cars evenly spaced round a loop of length
 * HP_SPAN pixels. Only one number per lane (lane_off) is needed: the cars
 * are that offset plus a fixed spacing, wrapped round with "%". A car that
 * leaves one side of the screen simply comes in on the other, because the
 * loop is longer than the screen.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "hop.h"

static void hop_start(void);
static int hop_step(void);
static void hop_icon(int x, int y);

const Game game_hop = {
    NAME_HOP, COL_ORANGE, { HELP_HOP_1, HELP_HOP_2, HELP_HOP_3 },
    hop_start, hop_step, hop_icon
};

/* For each lane: its row, direction, speed, car length and the car colours */
static const int lane_rows[HP_LANES] = HP_LANE_ROWS;
static const int lane_dir[HP_LANES] = HP_LANE_DIR;
static const int lane_speed[HP_LANES] = HP_LANE_SPEED;
static const int lane_w[HP_LANES] = HP_LANE_W;
static const unsigned short car_cols[HP_LANES] = HP_CAR_COLS;

/* How far the cars of each lane have moved; then the runner's column and row */
static int lane_off[HP_LANES];
static int pcol;
static int prow;
static int hearts;
static int crossings;
static int invincible;          /* safe frames left after being hit */
static int tick;

/* Set up a fresh game */
static void hop_start(void)
{
    int i;

    /* Start the lanes at different places so the cars do not line up */
    for (i = 0; i < HP_LANES; i++) {
        lane_off[i] = i * 53;
    }
    pcol = HP_COLS / 2;
    prow = HP_ROWS - 1;         /* the bottom row */
    hearts = HP_HEARTS;
    crossings = 0;
    invincible = 0;
    tick = 0;
    fx_clear();
}

/* Left edge of car n in a lane */
static int car_x(int lane, int n)
{
    int p = (lane_off[lane] + n * (HP_SPAN / HP_CARS_PER_LANE)) % HP_SPAN;

    return p - lane_w[lane];
}

/* One car; the windscreen and headlight go at whichever end is the front */
static void draw_car(int x, int y, int w, int dir, unsigned short col)
{
    int nose;                   /* where the headlight goes */
    int win;                    /* where the windscreen goes */

    /* A car heading right has its front at the right end, else the left */
    if (dir > 0) {
        nose = x + w - 12;
        win = x + w - 22;
    } else {
        nose = x + 2;
        win = x + 12;
    }
    gfx_rect(x, y, w, HP_CAR_H, col);               /* the body */
    gfx_rect(x, y, w, 2, COL_WHITE);                /* the roof edge */
    gfx_rect(win, y + 3, 10, 7, COL_SKY);           /* the windscreen */
    gfx_rect(nose, y + 11, 10, 3, COL_YELLOW);      /* the headlight */
    gfx_rect(x + 4, y + HP_CAR_H - 2, 8, 4, COL_BLACK);     /* the wheels */
    gfx_rect(x + w - 12, y + HP_CAR_H - 2, 8, 4, COL_BLACK);
}

/* One frame of the game */
static int hop_step(void)
{
    int i;
    int n;
    int x;
    int y;
    int px;                     /* the runner's top left corner in pixels */
    int py;
    int lane;
    int hit = 0;                /* set when a car runs the runner over */
    char buf[16];

    tick++;
    /* Move the traffic; adding HP_SPAN first keeps the remainder positive */
    for (i = 0; i < HP_LANES; i++) {
        lane_off[i] = (lane_off[i] + HP_SPAN +
                       lane_dir[i] * lane_speed[i]) % HP_SPAN;
    }

    /* Each press moves the runner one square */
    if ((inp_rep & BTN_LEFT) && pcol > 0) {
        pcol--;
        snd_play(SND_STEP);
    }
    if ((inp_rep & BTN_RIGHT) && pcol < HP_COLS - 1) {
        pcol++;
        snd_play(SND_STEP);
    }
    if ((inp_rep & BTN_UP) && prow > 0) {
        prow--;
        snd_play(SND_STEP);
    }
    if ((inp_rep & BTN_DOWN) && prow < HP_ROWS - 1) {
        prow++;
        snd_play(SND_STEP);
    }

    px = pcol * HP_CELL;
    py = prow * HP_CELL;
    if (invincible > 0) {
        invincible--;
    }
    /* Only the lane the runner is standing in can hit */
    if (invincible == 0) {
        /* Look for that lane, */
        for (lane = 0; lane < HP_LANES; lane++) {
            if (lane_rows[lane] != prow) {
                continue;
            }
            /* and check each of its cars for overlap; HP_SHRINK forgives a
             * near miss */
            for (n = 0; n < HP_CARS_PER_LANE; n++) {
                x = car_x(lane, n);
                if (px + HP_SHRINK < x + lane_w[lane] &&
                    x < px + HP_CELL - HP_SHRINK) {
                    hit = 1;
                }
            }
        }
    }
    /* Run over: lose a heart and go back to the start */
    if (hit) {
        hearts--;
        snd_play(SND_OUCH);
        fx_burst(px + HP_CELL / 2, py + HP_CELL / 2, COL_ORANGE, 14);
        if (hearts <= 0) {
            game_score = crossings * HP_POINTS_CROSS;
            return GAME_OVER;
        }
        pcol = HP_COLS / 2;
        prow = HP_ROWS - 1;
        invincible = 30;
    } else if (prow == 0) {
        /* Reaching the top row is one crossing */
        crossings++;
        snd_play(SND_GOOD);
        fx_burst(px + HP_CELL / 2, HP_CELL / 2, COL_YELLOW, 16);
        /* Enough crossings wins the game */
        if (crossings >= HP_GOAL) {
            game_score = crossings * HP_POINTS_CROSS +
                         hearts * HP_POINTS_HEART;
            return GAME_WIN;
        }
        pcol = HP_COLS / 2;
        prow = HP_ROWS - 1;
    }

    /* Draw */
    gfx_clear(COL_GRASS);
    /* Draw the roads with their dashed lines */
    for (lane = 0; lane < HP_LANES; lane++) {
        y = lane_rows[lane] * HP_CELL;
        gfx_rect(0, y, PLAY_W, HP_CELL, HP_ROAD);
        for (x = 0; x < PLAY_W; x += 32) {
            gfx_rect(x, y + HP_CELL - 2, 16, 2, COL_WHITE);
        }
    }
    /* Tufts of grass on both verges */
    for (x = 0; x < PLAY_W; x += 24) {
        gfx_rect(x + 8, 8, 8, 8, COL_GREEN);
        gfx_rect(x + 10, 4 * HP_CELL + 8, 8, 8, COL_GREEN);
    }
    /* A row of flags marks the goal at the top */
    for (x = 0; x < PLAY_W; x += 48) {
        gfx_sprite(&spr_flag, x + 6, 4, 1, 0);
    }
    /* Then the cars */
    for (lane = 0; lane < HP_LANES; lane++) {
        y = lane_rows[lane] * HP_CELL + (HP_CELL - HP_CAR_H) / 2;
        for (n = 0; n < HP_CARS_PER_LANE; n++) {
            draw_car(car_x(lane, n), y, lane_w[lane], lane_dir[lane],
                     car_cols[(lane + n) % HP_LANES]);
        }
    }
    /* The runner flickers for a moment after being hit, and swaps legs
     * every 6 frames */
    if (invincible == 0 || ((invincible / 3) & 1)) {
        gfx_sprite(player_sprite(!((tick / 6) & 1)),
                   px + (HP_CELL - 16) / 2, py + (HP_CELL - 16) / 2, 1, 0);
    }
    fx_step();

    ui_strip_begin();
    sprintf(buf, "%d/%d", crossings, HP_GOAL);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: cars, the runner and the flag */
static void hop_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, COL_GRASS);
    gfx_rect(x, y + 24, 96, 48, HP_ROAD);
    /* The dashed line down the middle */
    for (i = 0; i < 96; i += 24) {
        gfx_rect(x + i, y + 47, 12, 2, COL_WHITE);
    }
    gfx_rect(x + 8, y + 28, 36, 16, COL_YELLOW);
    gfx_rect(x + 24, y + 31, 10, 7, COL_SKY);
    gfx_rect(x + 50, y + 52, 36, 16, COL_CYAN);
    gfx_rect(x + 56, y + 55, 10, 7, COL_SKY);
    gfx_sprite(player_sprite(0), x + 40, y + 76, 1, 0);
    gfx_sprite(&spr_flag, x + 40, y + 4, 1, 0);
}
