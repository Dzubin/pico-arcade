/* pong.c: Ping Pong. Move the left bat up and down and beat the
 * computer. First to five points wins.
 * Author: Thomas Dzubin.
 *
 * The ball's position and speed are kept in sixteenths of a pixel, so that
 * it can travel at shallow angles without whole-pixel jumps. To get a screen
 * position, divide by 16. The speed is the length of the velocity, and the
 * two parts vx and vy are worked out from it with an integer square root,
 * so that the ball keeps the same speed whatever its angle.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "pong.h"

static void pong_start(void);
static int pong_step(void);
static void pong_icon(int x, int y);

const Game game_pong = {
    NAME_PONG, COL_GREEN, { HELP_PONG_1, HELP_PONG_2, HELP_PONG_3 },
    pong_start, pong_step, pong_icon
};

/* The two bats, the ball (in sixteenths of a pixel, for smooth angles) and
 * the score */
static int ppy;                 /* top of the player's bat */
static int cpy;                 /* top of the computer's bat */
static long bx;                 /* ball centre in 1/16 pixel */
static long by;
static long vx;                 /* ball velocity in 1/16 pixel per frame */
static long vy;
static long speed;              /* the length of (vx, vy) */
static int rally;               /* bat hits since the last serve */
static int pscore;              /* the player's points */
static int cscore;              /* the computer's points */
static int serve_timer;         /* frames the ball waits before moving */
static int tick;

/* Put the ball in the middle, moving towards one side at a random slant */
static void serve(int dir)
{
    bx = (long)(PLAY_W / 2) * 16;
    by = (long)(PLAY_H / 2) * 16;
    speed = PG_SPEED0;
    rally = 0;
    vy = rnd_range(-14, 14);
    /* Pythagoras: vx squared plus vy squared is speed squared, so vx is
     * the square root of the rest. dir is 1 (to the right) or -1 (left). */
    vx = dir * util_isqrt(speed * speed - vy * vy);
    serve_timer = PG_SERVE_FRAMES;
}

/* Set up a fresh match */
static void pong_start(void)
{
    pscore = 0;
    cscore = 0;
    ppy = (PLAY_H - PG_PAD_H) / 2;
    cpy = ppy;
    tick = 0;
    serve(1);
}

/* The ball hits a bat whose top is at bat_y; send it back the other way */
static void bounce(int bat_y, int dir)
{
    /* How far from the middle of the bat the ball struck decides the new
     * angle: the centre sends it straight, the ends send it steeply */
    long diff = by / 16 - (bat_y + PG_PAD_H / 2);

    rally++;
    /* Every hit makes the ball a little faster, up to a limit */
    speed = UTIL_MIN(PG_SPEED0 + (long)rally * PG_SPEED_STEP, PG_SPEED_MAX);
    vy = diff * speed * 3 / (4 * (PG_PAD_H / 2 + PG_BALL / 2));
    vx = dir * util_isqrt(speed * speed - vy * vy);
    snd_play(SND_BLIP);
}

/* One frame of the game */
static int pong_step(void)
{
    int bpx;                    /* the ball's position in whole pixels */
    int bpy;
    int target;                 /* where the computer wants its bat */
    char buf[16];

    tick++;
    if (inp_held & BTN_UP) {
        ppy -= PG_PAD_SPEED;
    }
    if (inp_held & BTN_DOWN) {
        ppy += PG_PAD_SPEED;
    }
    ppy = util_clamp(ppy, 0, PLAY_H - PG_PAD_H);

    /* The computer only watches the ball when it is on its half */
    bpx = (int)(bx / 16);
    bpy = (int)(by / 16);
    /* The computer follows the ball, a little slower than it could. The
     * dead zone stops it from jittering when it is nearly in line. */
    if (bpx > PG_CPU_REACT_X && vx > 0) {
        target = bpy - PG_PAD_H / 2;
        if (target > cpy + PG_CPU_DEAD) {
            cpy += PG_CPU_SPEED;
        } else if (target < cpy - PG_CPU_DEAD) {
            cpy -= PG_CPU_SPEED;
        }
        cpy = util_clamp(cpy, 0, PLAY_H - PG_PAD_H);
    }

    if (serve_timer > 0) {
        serve_timer--;
    } else {
        /* The ball waits a moment before each serve */
        bx += vx;
        by += vy;
        bpx = (int)(bx / 16);
        bpy = (int)(by / 16);
        /* Bounce off the top and bottom edges by flipping the up/down speed */
        if (bpy < PG_BALL / 2) {
            vy = -vy;
            by = (long)(PG_BALL / 2) * 16;
            snd_play(SND_STEP);
        } else if (bpy > PLAY_H - PG_BALL / 2) {
            vy = -vy;
            by = (long)(PLAY_H - PG_BALL / 2) * 16;
            snd_play(SND_STEP);
        }
        /* Has it reached a bat while heading that way? Otherwise, has it got
         * past one? */
        if (vx < 0 && bpx - PG_BALL / 2 <= PG_PAD_X + PG_PAD_W &&
            bpx + PG_BALL / 2 >= PG_PAD_X &&
            bpy >= ppy - PG_BALL / 2 && bpy <= ppy + PG_PAD_H + PG_BALL / 2) {
            bounce(ppy, 1);
            bx = (long)(PG_PAD_X + PG_PAD_W + PG_BALL / 2 + 1) * 16;
        } else if (vx > 0 && bpx + PG_BALL / 2 >= PG_CPU_X &&
                   bpx - PG_BALL / 2 <= PG_CPU_X + PG_PAD_W &&
                   bpy >= cpy - PG_BALL / 2 &&
                   bpy <= cpy + PG_PAD_H + PG_BALL / 2) {
            /* The same test for the computer's bat on the right */
            bounce(cpy, -1);
            bx = (long)(PG_CPU_X - PG_BALL / 2 - 1) * 16;
        } else if (bpx < -PG_BALL) {
            /* Past the player's bat: a point for the computer */
            cscore++;
            snd_play(SND_BAD);
            serve(1);
        } else if (bpx > PLAY_W + PG_BALL) {
            /* Past the computer's bat: a point for the player */
            pscore++;
            snd_play(SND_GOOD);
            serve(-1);
        }
    }

    /* First to PG_WIN_POINTS takes the match */
    if (pscore >= PG_WIN_POINTS || cscore >= PG_WIN_POINTS) {
        game_score = UTIL_MAX(0, pscore * PG_POINTS_WON -
                                 cscore * PG_POINTS_LOST);
        if (pscore >= PG_WIN_POINTS) {
            return GAME_WIN;
        }
        return GAME_OVER;
    }

    /* Draw */
    gfx_clear(PG_COURT);
    /* The dotted line down the middle of the court */
    for (bpy = 0; bpy < PLAY_H; bpy += 16) {
        gfx_rect(PLAY_W / 2 - 2, bpy, 4, 8, COL_WHITE);
    }
    sprintf(buf, "%d", pscore);
    gfx_text(PLAY_W / 2 - 48, 8, buf, 4, COL_CYAN);
    sprintf(buf, "%d", cscore);
    gfx_text(PLAY_W / 2 + 16, 8, buf, 4, COL_ORANGE);
    /* Each bat is a white rectangle with a coloured middle */
    gfx_rect(PG_PAD_X, ppy, PG_PAD_W, PG_PAD_H, COL_WHITE);
    gfx_rect(PG_PAD_X + 2, ppy + 2, PG_PAD_W - 4, PG_PAD_H - 4, COL_CYAN);
    gfx_rect(PG_CPU_X, cpy, PG_PAD_W, PG_PAD_H, COL_WHITE);
    gfx_rect(PG_CPU_X + 2, cpy + 2, PG_PAD_W - 4, PG_PAD_H - 4, COL_ORANGE);
    /* The ball blinks while waiting to be served */
    if (serve_timer == 0 || ((serve_timer / 5) & 1)) {
        gfx_rect((int)(bx / 16) - PG_BALL / 2, (int)(by / 16) - PG_BALL / 2,
                 PG_BALL, PG_BALL, COL_YELLOW);
    }

    ui_strip_begin();
    sprintf(buf, "YOU %d", pscore);
    ui_strip_text(STRIP_PAD_X, buf, COL_CYAN);
    sprintf(buf, "CPU %d", cscore);
    ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_ORANGE);
    return GAME_RUN;
}

/* Menu picture: two bats and a ball */
static void pong_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, PG_COURT);
    /* The dotted centre line */
    for (i = 0; i < 96; i += 16) {
        gfx_rect(x + 46, y + i, 4, 8, COL_WHITE);
    }
    gfx_rect(x + 8, y + 24, 8, 40, COL_WHITE);
    gfx_rect(x + 10, y + 26, 4, 36, COL_CYAN);
    gfx_rect(x + 80, y + 40, 8, 40, COL_WHITE);
    gfx_rect(x + 82, y + 42, 4, 36, COL_ORANGE);
    gfx_rect(x + 56, y + 44, 8, 8, COL_YELLOW);
}
