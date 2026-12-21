/* racer.c: Racer. Drive up the road, dodge the other cars
 * and grab the stars. Stay on the road for forty seconds.
 * Author: Thomas Dzubin.
 *
 * Your car stays near the bottom and the road scrolls down past it. Other
 * cars and stars start above the top of the screen in one of three lanes
 * and move down at the road's speed, which rises through the race. The
 * dashed lane lines are drawn shifted by "scroll", which is how the road
 * seems to move.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "racer.h"

static void racer_start(void);
static int racer_step(void);
static void racer_icon(int x, int y);

const Game game_racer = {
    NAME_RACER, COL_CYAN, { HELP_RACER_1, HELP_RACER_2, HELP_RACER_3 },
    racer_start, racer_step, racer_icon
};

static const unsigned short car_cols[5] = RC_CAR_COLS;

/* Something coming down the road: another car or a star */
typedef struct {
    int on;             /* 1 while on the road */
    int star;           /* 1 for a star, 0 for a car */
    int x;
    int y;
    int col;            /* which car colour, for a car */
} Thing;

static Thing things[RC_MAX_CARS];
static int px;                  /* left edge of the player's car */
static int hearts;
static int invincible;          /* safe frames left after a crash */
static int frames_left;
static int spawn_timer;         /* frames until the next arrival */
static int scroll;              /* offset of the lane lines, 0 to 31 */
static int points;
static int tick;

/* Set up a fresh race */
static void racer_start(void)
{
    int i;

    for (i = 0; i < RC_MAX_CARS; i++) {
        things[i].on = 0;
    }
    px = RC_ROAD_X + (RC_ROAD_W - RC_CAR_W) / 2;    /* the middle lane */
    hearts = RC_HEARTS;
    invincible = 0;
    frames_left = RC_SECONDS * FPS;
    spawn_timer = 40;
    scroll = 0;
    points = 0;
    tick = 0;
    fx_clear();
}

/* The road speeds up steadily as the race goes on: a straight line from
 * RC_SPEED_BASE at the start to RC_SPEED_MAX at the end */
static int speed_now(void)
{
    int elapsed = RC_SECONDS * FPS - frames_left;

    return UTIL_MIN(RC_SPEED_BASE + elapsed * (RC_SPEED_MAX - RC_SPEED_BASE) /
                    (RC_SECONDS * FPS), RC_SPEED_MAX);
}

/* Put a car or a star at the top of one of the three lanes */
static void spawn(void)
{
    int i;
    int lane = rnd(3);

    /* Use the first free entry */
    for (i = 0; i < RC_MAX_CARS; i++) {
        /* This entry is free */
        if (!things[i].on) {
            things[i].on = 1;
            things[i].star = (rnd(100) < RC_STAR_PCT);
            things[i].x = RC_ROAD_X + lane * RC_LANE_W +
                          (RC_LANE_W - RC_CAR_W) / 2;   /* centred in the lane */
            things[i].y = -RC_CAR_H;
            things[i].col = rnd(5);
            return;
        }
    }
}

/* A car seen from above: body, windows and four wheels */
static void draw_car(int x, int y, unsigned short col)
{
    gfx_rect(x + 2, y, RC_CAR_W - 4, RC_CAR_H, col);        /* the body, */
    gfx_rect(x, y + 6, RC_CAR_W, RC_CAR_H - 12, col);       /* a bit wider */
    gfx_rect(x + 5, y + 10, RC_CAR_W - 10, 10, COL_SKY);    /* the windows */
    gfx_rect(x + 5, y + 28, RC_CAR_W - 10, 6, COL_SKY);
    gfx_rect(x - 3, y + 6, 4, 10, COL_BLACK);               /* the wheels */
    gfx_rect(x + RC_CAR_W - 1, y + 6, 4, 10, COL_BLACK);
    gfx_rect(x - 3, y + RC_CAR_H - 16, 4, 10, COL_BLACK);
    gfx_rect(x + RC_CAR_W - 1, y + RC_CAR_H - 16, 4, 10, COL_BLACK);
}

/* One frame of the race */
static int racer_step(void)
{
    int i;
    int sp = speed_now();       /* the road's speed this frame */
    int hit_x;                  /* 1 when the cars overlap sideways */
    int y;

    tick++;
    if (inp_held & BTN_LEFT) {
        px -= RC_MOVE;
    }
    if (inp_held & BTN_RIGHT) {
        px += RC_MOVE;
    }
    /* Keep the car on the road, a few pixels in from the edges */
    px = util_clamp(px, RC_ROAD_X + 4, RC_ROAD_X + RC_ROAD_W - RC_CAR_W - 4);
    scroll = (scroll + sp) % 32;

    spawn_timer--;
    /* Time for another car or star; faster roads bring them more often */
    if (spawn_timer <= 0) {
        spawn();
        spawn_timer = rnd_range(RC_SPAWN_MIN, RC_SPAWN_MAX) * 3 / sp;
    }
    if (invincible > 0) {
        invincible--;
    }
    /* Move everything down the road and check for contact */
    for (i = 0; i < RC_MAX_CARS; i++) {
        if (!things[i].on) {
            continue;           /* an empty slot */
        }
        things[i].y += sp;
        if (things[i].y > PLAY_H) {
            things[i].on = 0;   /* past the bottom */
            continue;
        }
        hit_x = things[i].x < px + RC_CAR_W - 2 &&
                px < things[i].x + RC_CAR_W - 2;
        /* Both boxes overlap, with a little forgiveness at the edges */
        if (hit_x && things[i].y < RC_PLAYER_Y + RC_CAR_H - 4 &&
            RC_PLAYER_Y < things[i].y + RC_CAR_H - 4) {
            /* Stars are collected; cars cost a heart */
            if (things[i].star) {
                things[i].on = 0;
                points += RC_POINTS_STAR;
                snd_play(SND_LETTER);
                fx_burst(things[i].x + RC_CAR_W / 2, things[i].y, COL_YELLOW,
                         8);
            } else if (invincible == 0) {
                /* Hit a car: lose a heart and be safe for a moment */
                things[i].on = 0;
                hearts--;
                invincible = RC_INVINCIBLE;
                snd_play(SND_OUCH);
                fx_burst(px + RC_CAR_W / 2, RC_PLAYER_Y, COL_ORANGE, 14);
            }
        }
    }
    /* Out of hearts loses; lasting until the clock runs out wins */
    frames_left--;
    if (hearts <= 0) {
        /* A lost race still scores a point for each second survived */
        game_score = points + (RC_SECONDS * FPS - frames_left) / FPS;
        return GAME_OVER;
    }
    if (frames_left <= 0) {
        game_score = points + RC_SECONDS + hearts * RC_POINTS_HEART;
        return GAME_WIN;
    }

    /* Draw */
    gfx_clear(COL_GRASS);
    /* Grass tufts on both verges */
    for (y = 0; y < PLAY_H; y += 24) {
        gfx_rect(4, y + 6, 8, 8, COL_GREEN);
        gfx_rect(PLAY_W - 14, y + 14, 8, 8, COL_GREEN);
    }
    /* The road: a white edge first, then the dark tarmac inside it */
    gfx_rect(RC_ROAD_X - 4, 0, RC_ROAD_W + 8, PLAY_H, COL_WHITE);
    gfx_rect(RC_ROAD_X, 0, RC_ROAD_W, PLAY_H, RC_ROAD);
    /* Dashed lane lines, shifted by scroll so the road seems to move */
    for (i = 1; i < 3; i++) {
        for (y = -32; y < PLAY_H; y += 32) {
            gfx_rect(RC_ROAD_X + i * RC_LANE_W - 2, y + scroll, 4, 16,
                     COL_YELLOW);
        }
    }
    /* Cars and stars */
    for (i = 0; i < RC_MAX_CARS; i++) {
        if (!things[i].on) {
            continue;
        }
        if (things[i].star) {
            gfx_sprite(&spr_star, things[i].x + (RC_CAR_W - 24) / 2,
                       things[i].y + 8, 2, 0);
        } else {
            draw_car(things[i].x, things[i].y, car_cols[things[i].col]);
        }
    }
    /* Your car flickers after a bump */
    if (invincible == 0 || ((invincible / 4) & 1)) {
        draw_car(px, RC_PLAYER_Y, COL_RED);
        gfx_sprite(player_sprite(0), px + (RC_CAR_W - 16) / 2,
                   RC_PLAYER_Y + 14, 1,                   0);
    }
    fx_step();

    ui_strip_begin();
    ui_strip_points(points);
    i = ui_strip_time(util_seconds(frames_left));
    ui_strip_hearts(hearts, i - 6);
    return GAME_RUN;
}

/* Menu picture: a short stretch of road */
static void racer_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, COL_GRASS);
    gfx_rect(x + 14, y, 68, 96, COL_WHITE);
    gfx_rect(x + 17, y, 62, 96, RC_ROAD);
    /* Two rows of dashed lane lines */
    for (i = 0; i < 96; i += 24) {
        gfx_rect(x + 36, y + i + 4, 3, 12, COL_YELLOW);
        gfx_rect(x + 58, y + i + 4, 3, 12, COL_YELLOW);
    }
    gfx_rect(x + 22, y + 10, 12, 20, COL_MAGENTA);
    gfx_rect(x + 24, y + 14, 8, 6, COL_SKY);
    gfx_sprite(&spr_star, x + 60, y + 30, 1, 0);
    gfx_rect(x + 42, y + 56, 14, 28, COL_RED);
    gfx_rect(x + 44, y + 60, 10, 6, COL_SKY);
}
