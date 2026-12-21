/* fish.c: Big Fish. Swim around and eat the fish that are smaller than
 * you. Each meal makes you grow. Bigger fish bump you, so keep clear of
 * them. Reach the fifth size to win.
 * Author: Thomas Dzubin.
 *
 * Every fish, yours included, is drawn as an ellipse with a tail. A fish's
 * size is its radius. When two fish touch, the bigger one wins: you eat a
 * smaller fish, and a bigger fish bites you. Touching is tested by
 * comparing the squared distance between centres with the squared sum of
 * radii, which avoids a square root.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "fish.h"

static void fish_start(void);
static int fish_step(void);
static void fish_icon(int x, int y);

const Game game_fish = {
    NAME_FISH, COL_SKY, { HELP_FISH_1, HELP_FISH_2, HELP_FISH_3 },
    fish_start, fish_step, fish_icon
};

static const int sizes[FS_NSIZES] = FS_SIZES;
static const unsigned short size_cols[FS_NSIZES] = FS_COLS;

/* One of the other fish; col also picks its colour */
typedef struct {
    int on;             /* 1 while the fish is in the sea */
    int x;              /* its centre */
    int y;
    int r;              /* its size (radius) */
    int col;            /* its number in the size table, which gives colour */
    int dx;             /* speed: positive swims right, negative left */
} Fish;

static Fish fish[FS_MAX];
static int px;                  /* your fish: centre, */
static int py;
static int pr;                  /* radius, */
static int facing;              /* and which way it faces (1 right, -1 left) */
static int level;               /* your size level, 1 up to FS_WIN_LEVEL */
static int eaten;               /* fish eaten towards the next level */
static int eaten_total;
static int hearts;
static int invincible;          /* safe frames left after a bite */
static int spawn_timer;
static int tick;

/* Set up a fresh game with a small fish of your own */
static void fish_start(void)
{
    int i;

    for (i = 0; i < FS_MAX; i++) {
        fish[i].on = 0;
    }
    px = PLAY_W / 2;
    py = PLAY_H / 2;
    pr = FS_START_R;
    facing = 1;
    level = 1;
    eaten = 0;
    eaten_total = 0;
    hearts = FS_HEARTS;
    invincible = 0;
    spawn_timer = 10;
    tick = 0;
    fx_clear();
}

/* Bring a new fish in from one side of the screen */
static void spawn(void)
{
    int i;
    int k;
    int n;
    int idx[FS_NSIZES];         /* the sizes that suit, as table numbers */
    int want_small = rnd(100) < FS_SMALL_PCT;

    /* Look for a free slot; only the first one found is filled */
    for (i = 0; i < FS_MAX; i++) {
        if (fish[i].on) {
            continue;
        }
        n = 0;
        /* List the sizes that are smaller, or not smaller, than you, as
         * wanted */
        for (k = 0; k < FS_NSIZES; k++) {
            if ((sizes[k] < pr) == want_small) {
                idx[n++] = k;
            }
        }
        /* There may be no size of the wanted kind */
        if (n == 0) {
            return;
        }
        k = idx[rnd(n)];
        fish[i].on = 1;
        fish[i].r = sizes[k];
        fish[i].col = k;
        fish[i].dx = rnd_range(FS_FISH_SPEED_MIN, FS_FISH_SPEED_MAX);
        /* Half of them swim in from the left, the rest from the right */
        if (rnd(2)) {
            fish[i].x = -sizes[k] * 2;
        } else {
            fish[i].x = PLAY_W + sizes[k] * 2;
            fish[i].dx = -fish[i].dx;
        }
        fish[i].y = rnd_range(sizes[k] + 4, PLAY_H - sizes[k] - 4);
        return;
    }
}

/* A fish: body, tail on the side it came from, and an eye at the front.
 * dir is 1 for a fish facing right and -1 for one facing left. */
static void draw_fish(int x, int y, int r, int dir, unsigned short col,
                      unsigned short fin)
{
    int ry = r * 2 / 3 + 1;     /* the body is flatter than it is long */

    gfx_ellipse(x, y, r, ry, col);
    gfx_disc(x - dir * (r + r / 2), y, r / 2 + 1, fin);     /* the tail */
    gfx_disc(x + dir * r / 2, y - ry / 3, r / 5 + 1, COL_WHITE);    /* the eye */
    gfx_pixel(x + dir * r / 2 + dir, y - ry / 3, COL_BLACK);
}

/* One frame of the game */
static int fish_step(void)
{
    int i;
    int dx;                     /* the gap between a fish's centre and yours */
    int dy;
    int lim;                    /* how close counts as touching */
    int dir;
    char buf[16];

    tick++;
    /* The arrows swim; Left and Right also turn the fish round */
    if (inp_held & BTN_LEFT) {
        px -= FS_SPEED;
        facing = -1;
    }
    if (inp_held & BTN_RIGHT) {
        px += FS_SPEED;
        facing = 1;
    }
    if (inp_held & BTN_UP) {
        py -= FS_SPEED;
    }
    if (inp_held & BTN_DOWN) {
        py += FS_SPEED;
    }
    px = util_clamp(px, pr, PLAY_W - pr);
    py = util_clamp(py, pr, PLAY_H - pr);

    /* Time for another fish */
    spawn_timer--;
    if (spawn_timer <= 0) {
        spawn();
        spawn_timer = rnd_range(FS_SPAWN_MIN, FS_SPAWN_MAX);
    }
    if (invincible > 0) {
        invincible--;
    }
    /* Move each fish and see whether you have touched it */
    for (i = 0; i < FS_MAX; i++) {
        if (!fish[i].on) {
            continue;           /* an empty slot */
        }
        fish[i].x += fish[i].dx;
        /* It has swum off the screen */
        if (fish[i].x < -fish[i].r * 3 || fish[i].x > PLAY_W + fish[i].r * 3) {
            fish[i].on = 0;
            continue;
        }
        dx = fish[i].x - px;
        dy = fish[i].y - py;
        lim = (fish[i].r + pr) * 3 / 4;
        /* Compare squared distances, which saves taking a square root */
        if (dx * dx + dy * dy >= lim * lim) {
            continue;           /* too far apart to touch */
        }
        /* A smaller fish is eaten, a bigger one bites */
        if (fish[i].r < pr) {
            fish[i].on = 0;
            eaten++;
            eaten_total++;
            snd_play(SND_POP);
            fx_burst(fish[i].x, fish[i].y, size_cols[fish[i].col], 8);
            /* Enough eaten: grow to the next size */
            if (eaten >= FS_EAT_PER_LEVEL) {
                eaten = 0;
                level++;
                pr += FS_GROW;
                snd_play(SND_LETTER);
                fx_burst(px, py, COL_YELLOW, 16);
                if (level >= FS_WIN_LEVEL) {
                    game_score = eaten_total * FS_POINTS +
                                 hearts * FS_POINTS_HEART;
                    return GAME_WIN;
                }
            }
        } else if (invincible == 0) {
            /* Bitten; for a moment afterwards nothing can hurt */
            hearts--;
            invincible = FS_INVINCIBLE;
            snd_play(SND_OUCH);
            fx_burst(px, py, COL_ORANGE, 12);
            if (hearts <= 0) {
                game_score = eaten_total * FS_POINTS;
                return GAME_OVER;
            }
        }
    }

    /* Draw */
    gfx_clear(FS_SEA);
    /* Bubbles rising, each at its own speed; "% PLAY_H" brings a bubble back
     * to the bottom after it leaves the top */
    for (i = 0; i < 12; i++) {
        gfx_ring(20 + i * 20, PLAY_H - ((tick * (1 + i % 3) + i * 37) % PLAY_H),
                 2 + i % 3, COL_SKY);
    }
    gfx_rect(0, PLAY_H - 10, PLAY_W, 10, COL_BROWN);
    /* The other fish: each faces the way it swims */
    for (i = 0; i < FS_MAX; i++) {
        if (fish[i].on) {
            if (fish[i].dx > 0) {
                dir = 1;
            } else {
                dir = -1;
            }
            draw_fish(fish[i].x, fish[i].y, fish[i].r, dir,
                      size_cols[fish[i].col], size_cols[fish[i].col]);
        }
    }
    /* Your fish flickers while it cannot be hurt again */
    if (invincible == 0 || ((invincible / 4) & 1)) {
        draw_fish(px, py, pr, facing, COL_RED, COL_ORANGE);
        gfx_ring(px, py, pr + 3, COL_WHITE);    /* a ring marks which is yours */
    }
    fx_step();

    ui_strip_begin();
    sprintf(buf, "SIZE %d/%d", level, FS_WIN_LEVEL);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: a big fish, yours and a tiddler */
static void fish_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, FS_SEA);
    draw_fish(x + 28, y + 62, 16, 1, COL_RED, COL_ORANGE);
    draw_fish(x + 72, y + 26, 22, -1, size_cols[5], size_cols[5]);
    draw_fish(x + 60, y + 78, 6, 1, size_cols[1], size_cols[1]);
    gfx_rect(x, y + 88, 96, 8, COL_BROWN);
}
