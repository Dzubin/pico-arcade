/* runner.c: the runner runs along without help. Press A to jump over rocks
 * and cones, and grab the stars. Reach the end of the track.
 * Author: Thomas Dzubin.
 *
 * The runner does not really move across the screen: it stays at the same
 * column and the scenery scrolls past it. "dist" counts how far has been
 * run, and the hills, clouds and ground are drawn shifted by a fraction of
 * it, which gives a feeling of depth (far things move slower).
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "runner.h"

static void runner_start(void);
static int runner_step(void);
static void runner_icon(int x, int y);

const Game game_runner = {
    NAME_RUNNER, COL_GREEN, { HELP_RUN_1, HELP_RUN_2, HELP_RUN_3 },
    runner_start, runner_step, runner_icon
};

/* Something on the ground to jump over */
typedef struct {
    int x;              /* left edge, in screen pixels */
    int kind;           /* 0 rock, 1 cone */
    int on;             /* 1 while it is on the track */
} Obstacle;

/* A star hanging in the air */
typedef struct {
    int x;
    int y;
    int on;
} Star;

/* Things on the ground to jump, stars in the air, and the runner's state.
 * An "on" flag marks a slot as in use, so the arrays never need to grow. */
static Obstacle obs[RUN_MAX_OBS];
static Star stars[RUN_MAX_STARS];
static int ay4;                 /* top of the runner, quarter pixels */
static int vy4;                 /* up or down speed, quarter pixels a frame */
static int dist;                /* how far has been run */
static int gap;                 /* distance left until the next obstacle */
static int hearts;
static int star_count;
static int invincible;          /* frames of safety left after a stumble */
static int tick;

/* Hang a star in the air, if there is a free slot */
static void add_star(int x, int y)
{
    int i;

    /* Look for a star that is not in use */
    for (i = 0; i < RUN_MAX_STARS; i++) {
        /* and hang the new one there */
        if (!stars[i].on) {
            stars[i].on = 1;
            stars[i].x = x;
            stars[i].y = y;
            return;
        }
    }
}

/* Bring a new obstacle in from the right, sometimes with stars */
static void add_obstacle(void)
{
    int i;

    /* Use the first free entry */
    for (i = 0; i < RUN_MAX_OBS; i++) {
        /* This entry is free */
        if (!obs[i].on) {
            obs[i].on = 1;
            obs[i].kind = rnd(2);       /* a rock or a cone, by chance */
            obs[i].x = PLAY_W + 10;     /* just off the right edge */
            if (rnd(100) < RUN_STAR_PCT) {
                add_star(obs[i].x + 4, RUN_GROUND_Y - RUN_STAR_HIGH);
            }
            if (rnd(100) < RUN_STAR_PCT / 2) {
                add_star(obs[i].x + 90, RUN_GROUND_Y - RUN_STAR_LOW);
            }
            return;
        }
    }
}

/* Set up a fresh run */
static void runner_start(void)
{
    int i;

    for (i = 0; i < RUN_MAX_OBS; i++) {
        obs[i].on = 0;
    }
    for (i = 0; i < RUN_MAX_STARS; i++) {
        stars[i].on = 0;
    }
    ay4 = (RUN_GROUND_Y - RUN_KID_H) * 4;   /* standing on the ground */
    vy4 = 0;
    dist = 0;
    gap = RUN_FIRST_GAP;
    hearts = RUN_HEARTS;
    star_count = 0;
    invincible = 0;
    tick = 0;
}

/* The width of an obstacle on screen: the picture's width times the scale */
static int obs_w(const Obstacle *o)
{
    if (o->kind) {
        return spr_cone.w * RUN_SCALE;
    }
    return spr_rock.w * RUN_SCALE;
}

/* The height of an obstacle on screen */
static int obs_h(const Obstacle *o)
{
    if (o->kind) {
        return spr_cone.h * RUN_SCALE;
    }
    return spr_rock.h * RUN_SCALE;
}

/* Do two rectangles overlap? They do when each starts before the other
 * ends, both across and down. Used for every collision in the game. */
static int overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw,
                   int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

/* One frame of the game */
static int runner_step(void)
{
    int i;
    int speed;
    int top;                    /* the runner's top edge when standing */
    int on_ground;
    int scroll;                 /* how far a background layer is shifted */
    int x;
    int goal_x;
    int kid_top;                /* the runner's top edge now */
    const Sprite *pic;

    tick++;
    /* The run gets faster the further you go */
    speed = util_clamp(RUN_SPEED0 + dist / RUN_SPEED_STEP, RUN_SPEED0,
                       RUN_SPEED_MAX);
    dist += speed;

    /* Jumping */
    top = RUN_GROUND_Y - RUN_KID_H;
    on_ground = (ay4 >= top * 4) && vy4 >= 0;
    /* A jump can only start from the ground */
    if (on_ground) {
        ay4 = top * 4;
        vy4 = 0;
        if (inp_pressed & (BTN_A | BTN_UP)) {
            vy4 = -RUN_JUMP_V4;         /* negative is up the screen */
            snd_play(SND_JUMP);
        }
    }
    ay4 += vy4;
    vy4 += RUN_GRAVITY4;                /* gravity slows the rise, then pulls down */
    /* Landed */
    if (ay4 > top * 4) {
        ay4 = top * 4;
        vy4 = 0;
    }
    kid_top = ay4 / 4;

    /* World: the next obstacle appears when the gap has been run, but none
     * near the finish */
    gap -= speed;
    if (gap <= 0 && dist < RUN_GOAL_DIST - 200) {
        add_obstacle();
        gap = RUN_GAP_MIN + rnd(RUN_GAP_VAR);
    }
    /* Scroll the obstacles and stars towards the runner */
    for (i = 0; i < RUN_MAX_OBS; i++) {
        /* Move the obstacles, dropping those that have gone off the left
         * edge */
        if (obs[i].on) {
            obs[i].x -= speed;
            if (obs[i].x < -60) {
                obs[i].on = 0;
            }
        }
    }
    /* The stars move the same way */
    for (i = 0; i < RUN_MAX_STARS; i++) {
        /* Only the stars still in the air */
        if (stars[i].on) {
            stars[i].x -= speed;
            if (stars[i].x < -30) {
                stars[i].on = 0;
            }
        }
    }
    if (invincible > 0) {
        invincible--;
    }

    /* Collisions */
    for (i = 0; i < RUN_MAX_OBS; i++) {
        /* Only a real obstacle can trip the runner, and not straight after a
         * stumble */
        if (obs[i].on && invincible == 0 &&
            overlap(RUN_KID_X + RUN_BOX_X, kid_top + RUN_BOX_Y, RUN_BOX_W,
                    RUN_BOX_H, obs[i].x + 3, RUN_GROUND_Y - obs_h(&obs[i]) + 3,
                    obs_w(&obs[i]) - 6, obs_h(&obs[i]) - 3)) {
            hearts--;
            invincible = RUN_INVINCIBLE;
            snd_play(SND_OUCH);
            fx_burst(RUN_KID_X + 16, kid_top + 16, COL_ORANGE, 10);
            if (hearts <= 0) {
                game_score = star_count * RUN_POINTS_STAR;
                return GAME_OVER;
            }
        }
    }
    /* Running or jumping through a star collects it */
    for (i = 0; i < RUN_MAX_STARS; i++) {
        /* A star still there that the runner now touches */
        if (stars[i].on &&
            overlap(RUN_KID_X + RUN_BOX_X, kid_top + RUN_BOX_Y, RUN_BOX_W,
                    RUN_BOX_H, stars[i].x, stars[i].y, 24, 24)) {
            stars[i].on = 0;
            star_count++;
            snd_play(SND_GOOD);
            fx_burst(stars[i].x + 12, stars[i].y + 12, COL_YELLOW, 8);
        }
    }
    /* The end of the track: a win */
    if (dist >= RUN_GOAL_DIST) {
        game_score = star_count * RUN_POINTS_STAR + hearts * RUN_POINTS_HEART;
        return GAME_WIN;
    }

    /* Draw: sky and sun, then three layers that scroll at different speeds:
     * far hills, clouds and the ground. "% 160" makes the shift start over
     * every 160 pixels, and the hills repeat every 160 pixels, so the
     * wrap cannot be seen. */
    gfx_clear(COL_SKY);
    gfx_disc(200, 40, 22, COL_YELLOW);
    scroll = (dist / 4) % 160;
    for (i = -1; i < 3; i++) {
        x = i * 160 - scroll + 60;
        gfx_disc(x, RUN_GROUND_Y + 10, 60, COL_GRASS);
    }
    scroll = (dist / 2) % 120;
    for (i = -1; i < 3; i++) {
        x = i * 120 - scroll + 40;
        ui_cloud(x, 30 + (i & 1) * 22);     /* alternate clouds sit lower */
    }
    gfx_rect(0, RUN_GROUND_Y, PLAY_W, PLAY_H - RUN_GROUND_Y, COL_GREEN);
    gfx_rect(0, RUN_GROUND_Y, PLAY_W, 5, COL_LIME);
    /* Little brown marks on the ground slide by fastest of all */
    scroll = dist % 40;
    for (i = -1; i < 7; i++) {
        gfx_rect(i * 40 - scroll + 10, RUN_GROUND_Y + 18, 14, 4, COL_BROWN);
        gfx_rect(i * 40 - scroll + 30, RUN_GROUND_Y + 34, 10, 4, COL_BROWN);
    }

    /* The obstacles and stars */
    for (i = 0; i < RUN_MAX_OBS; i++) {
        if (obs[i].on) {
            if (obs[i].kind) {
                pic = &spr_cone;
            } else {
                pic = &spr_rock;
            }
            gfx_sprite(pic, obs[i].x, RUN_GROUND_Y - obs_h(&obs[i]),
                       RUN_SCALE, 0);
        }
    }
    for (i = 0; i < RUN_MAX_STARS; i++) {
        if (stars[i].on) {
            gfx_sprite(&spr_star, stars[i].x, stars[i].y, 2, 0);
        }
    }
    /* The runner flickers after a stumble. The legs alternate between the
     * two pictures every 5 frames, but only on the ground. */
    if (invincible == 0 || ((invincible / 4) & 1)) {
        gfx_sprite(player_sprite(((tick / 5) & 1) && on_ground),
                   RUN_KID_X, kid_top, RUN_SCALE, 0);
    }
    fx_step();

    /* Track progress along the top: a bar that fills as the run goes on */
    gfx_rect(RUN_BAR_X, RUN_BAR_Y, RUN_BAR_W, 8, COL_WHITE);
    gfx_rect(RUN_BAR_X + 2, RUN_BAR_Y + 2, RUN_BAR_W - 4, 4, COL_NAVY);
    goal_x = (int)((long)(RUN_BAR_W - 4) * dist / RUN_GOAL_DIST);
    gfx_rect(RUN_BAR_X + 2, RUN_BAR_Y + 2, goal_x, 4, COL_LIME);
    gfx_disc(RUN_BAR_X + 2 + goal_x, RUN_BAR_Y + 4, 7, COL_YELLOW);
    gfx_sprite(&spr_flag, RUN_BAR_X + RUN_BAR_W + 2, RUN_BAR_Y - 6, 1, 0);

    ui_strip_begin();
    ui_strip_score(star_count * RUN_POINTS_STAR);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: the runner about to meet a cone */
static void runner_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_SKY);
    gfx_disc(x + 76, y + 18, 11, COL_YELLOW);
    gfx_rect(x, y + 74, 96, 22, COL_GREEN);
    gfx_rect(x, y + 74, 96, 3, COL_LIME);
    gfx_sprite(player_sprite(0), x + 10, y + 26, 3, 0);
    gfx_sprite(&spr_cone, x + 66, y + 58, 2, 0);
}
