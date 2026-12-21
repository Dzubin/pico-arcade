/* blast.c: a rocket shoots the space bugs before they get down. Each bug
 * gives up a letter of the name when it pops.
 * Author: Thomas Dzubin.
 *
 * Bugs, shots and floating letters are kept in small fixed arrays. A slot
 * is free when its "on" flag (or "life" for letters) is zero, so starting
 * a new one means finding the first free slot. Bug heights are kept in
 * quarter pixels ("yq") so that slow speeds such as 5/4 pixel a frame are
 * possible with whole numbers only; divide by 4 to get screen pixels.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "blast.h"

static void blast_start(void);
static int blast_step(void);
static void blast_icon(int x, int y);

const Game game_blast = {
    NAME_BLAST, COL_CYAN, { HELP_BLAST_1, HELP_BLAST_2, HELP_BLAST_3 },
    blast_start, blast_step, blast_icon
};

/* A space bug coming down the screen */
typedef struct {
    int on;             /* 1 while the bug is alive */
    int x;              /* its middle column before the sway is added */
    int yq;             /* quarter pixels */
    int speed;          /* quarter pixels per frame */
    int phase;          /* where in the sway wave it starts */
} Bug;

/* A bullet going up */
typedef struct {
    int on;
    int x;
    int y;
} Shot;

/* A letter of the name drifting up from a popped bug */
typedef struct {
    int life;           /* frames left; 0 means the slot is free */
    int x;
    int y;
    char letter;
} Floater;

static const signed char sway[16] = BL_SWAY;

static Bug bugs[BL_MAX_BUGS];
static Shot shots[BL_MAX_SHOTS];
static Floater floaters[BL_MAX_FLOATERS];
static int star_x[BL_STARS];    /* the background stars: position and speed */
static int star_y[BL_STARS];
static int star_v[BL_STARS];
static int rx;                  /* the rocket's middle column and top edge */
static int ry;
static int fire_wait;           /* frames until the next shot is allowed */
static int score;
static int hearts;
static int invincible;          /* safe frames left after a hit */
static int frames_left;
static int spawn_timer;
static int popped;              /* bugs popped, which picks the next letter */
static int tick;

/* Set up a fresh game with nothing in the air */
static void blast_start(void)
{
    int i;

    /* Mark every bug, shot and floating letter as unused */
    for (i = 0; i < BL_MAX_BUGS; i++) {
        bugs[i].on = 0;
    }
    for (i = 0; i < BL_MAX_SHOTS; i++) {
        shots[i].on = 0;
    }
    for (i = 0; i < BL_MAX_FLOATERS; i++) {
        floaters[i].life = 0;
    }
    /* Stars for the background, each falling at its own speed */
    for (i = 0; i < BL_STARS; i++) {
        star_x[i] = rnd(PLAY_W);
        star_y[i] = rnd(PLAY_H);
        star_v[i] = 1 + rnd(3);
    }
    rx = PLAY_W / 2;
    ry = BL_ROCKET_Y;
    fire_wait = 0;
    score = 0;
    hearts = BL_HEARTS;
    invincible = 0;
    frames_left = BL_SECONDS * FPS;
    spawn_timer = BL_FIRST_SPAWN;
    popped = 0;
    tick = 0;
}

/* Bugs weave from side to side as they fall. The table gives -3 to 3; it is
 * stepped through every second frame and wraps after 16 entries ("& 15"). */
static int bug_x(const Bug *b)
{
    return b->x + sway[((b->phase + tick) >> 1) & 15] * 2;
}

/* Put a new bug just above the screen, if there is a free slot */
static void spawn_bug(void)
{
    int i;

    /* The first unused entry becomes the new bug */
    for (i = 0; i < BL_MAX_BUGS; i++) {
        /* A free entry has its on flag clear */
        if (!bugs[i].on) {
            bugs[i].on = 1;
            bugs[i].x = BL_BUG_MARGIN + rnd(PLAY_W - 2 * BL_BUG_MARGIN);
            bugs[i].yq = -BL_BUG_H * 4;
            bugs[i].speed = rnd_range(BL_SPEED_MIN, BL_SPEED_MAX);
            bugs[i].phase = rnd(32);
            return;
        }
    }
}

/* Fire one shot from the nose of the rocket */
static void fire(void)
{
    int i;

    /* Nothing happens when all the shots are already in flight */
    for (i = 0; i < BL_MAX_SHOTS; i++) {
        /* This shot is not in flight, so it can be used */
        if (!shots[i].on) {
            shots[i].on = 1;
            shots[i].x = rx;
            shots[i].y = ry - 4;
            snd_play(SND_SHOOT);
            return;
        }
    }
}

/* Start a letter floating up from where a bug popped */
static void add_floater(int x, int y, char letter)
{
    int i;

    /* Use the first floater that has finished */
    for (i = 0; i < BL_MAX_FLOATERS; i++) {
        /* A finished floater has no life left */
        if (floaters[i].life <= 0) {
            floaters[i].life = BL_FLOAT_FRAMES;
            floaters[i].x = x;
            floaters[i].y = y;
            floaters[i].letter = letter;
            return;
        }
    }
}

/* Do two rectangles overlap? They do when each starts before the other
 * ends, both across and down. */
static int overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw,
                   int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

/* The rocket was hit or a bug got past: lose a heart */
static void hurt(int x, int y)
{
    hearts--;
    invincible = BL_INVINCIBLE;
    snd_play(SND_OUCH);
    fx_burst(x, y, COL_ORANGE, 14);
}

/* One frame of the game */
static int blast_step(void)
{
    int i;
    int j;
    int bxp;                    /* a bug's screen position this frame */
    int byp;
    unsigned short star_col;

    tick++;
    if (inp_held & BTN_LEFT) {
        rx -= BL_ROCKET_SPEED;
    }
    if (inp_held & BTN_RIGHT) {
        rx += BL_ROCKET_SPEED;
    }
    if (inp_held & BTN_UP) {
        ry -= BL_ROCKET_SPEED;
    }
    if (inp_held & BTN_DOWN) {
        ry += BL_ROCKET_SPEED;
    }
    /* Keep the rocket inside its part of the screen */
    rx = util_clamp(rx, BL_ROCKET_W / 2, PLAY_W - BL_ROCKET_W / 2);
    ry = util_clamp(ry, BL_ROCKET_MIN_Y, BL_ROCKET_MAX_Y);

    if (fire_wait > 0) {
        fire_wait--;
    }
    /* Holding A fires again every BL_FIRE_FRAMES */
    if ((inp_held & BTN_A) && fire_wait == 0) {
        fire();
        fire_wait = BL_FIRE_FRAMES;
    }
    /* Move the shots up and drop those that have left the screen */
    for (i = 0; i < BL_MAX_SHOTS; i++) {
        /* Only the shots in flight move */
        if (shots[i].on) {
            shots[i].y -= BL_SHOT_SPEED;
            if (shots[i].y < -12) {
                shots[i].on = 0;
            }
        }
    }

    spawn_timer--;
    /* Time for another bug; the gap shrinks as the game goes on */
    if (spawn_timer <= 0) {
        spawn_bug();
        spawn_timer = rnd_range(BL_SPAWN_MIN, BL_SPAWN_MAX) -
                      (BL_SECONDS * FPS - frames_left) / BL_RAMP;
        if (spawn_timer < BL_SPAWN_FLOOR) {
            spawn_timer = BL_SPAWN_FLOOR;
        }
    }
    if (invincible > 0) {
        invincible--;
    }

    /* Move each bug and see what it has run into */
    for (i = 0; i < BL_MAX_BUGS; i++) {
        if (!bugs[i].on) {
            continue;           /* an empty slot: nothing to do */
        }
        bugs[i].yq += bugs[i].speed;
        bxp = bug_x(&bugs[i]);
        byp = bugs[i].yq / 4;

        /* Check it against every shot in flight */
        for (j = 0; j < BL_MAX_SHOTS; j++) {
            /* A hit removes both and frees a letter of the name */
            if (shots[j].on &&
                overlap(shots[j].x - 2, shots[j].y, 4, 12, bxp, byp,
                        BL_BUG_W, BL_BUG_H)) {
                shots[j].on = 0;
                bugs[i].on = 0;
                score += BL_POINTS;
                add_floater(bxp + BL_BUG_W / 2 - 8, byp, player_letter(popped));
                popped++;
                fx_burst(bxp + BL_BUG_W / 2, byp + BL_BUG_H / 2, COL_MAGENTA,
                         14);
                snd_play(SND_HIT);
                break;          /* this bug is gone: stop checking shots */
            }
        }
        if (!bugs[i].on) {
            continue;
        }
        /* A bug can also crash into the rocket, or reach the bottom */
        if (invincible == 0 &&
            overlap(rx - BL_ROCKET_W / 2 + 3, ry, BL_ROCKET_W - 6,
                    BL_ROCKET_H, bxp, byp, BL_BUG_W, BL_BUG_H)) {
            bugs[i].on = 0;
            hurt(rx, ry);
        } else if (byp > PLAY_H - BL_BUG_H) {
            bugs[i].on = 0;
            /* The safe moment after a hit covers this as well */
            if (invincible == 0) {
                hurt(bxp + BL_BUG_W / 2, PLAY_H - 10);
            }
        }
    }

    /* Out of hearts loses; lasting until the clock runs out wins */
    if (hearts <= 0) {
        game_score = score;
        return GAME_OVER;
    }
    frames_left--;
    if (frames_left <= 0) {
        game_score = score + hearts * BL_POINTS_HEART;
        return GAME_WIN;
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* Scroll the stars, sending each back to the top with a new column.
     * The faster ones are white and the slowest are cyan. */
    for (i = 0; i < BL_STARS; i++) {
        star_y[i] += star_v[i];
        if (star_y[i] >= PLAY_H) {
            star_y[i] = 0;
            star_x[i] = rnd(PLAY_W);
        }
        if (star_v[i] > 1) {
            star_col = COL_WHITE;
        } else {
            star_col = COL_CYAN;
        }
        gfx_rect(star_x[i], star_y[i], 2, 2, star_col);
    }
    /* The bugs, then the shots */
    for (i = 0; i < BL_MAX_BUGS; i++) {
        if (bugs[i].on) {
            gfx_sprite(&spr_bug, bug_x(&bugs[i]), bugs[i].yq / 4, BL_SCALE, 0);
        }
    }
    /* Only the shots in flight are drawn */
    for (i = 0; i < BL_MAX_SHOTS; i++) {
        if (shots[i].on) {
            gfx_rect(shots[i].x - 2, shots[i].y, 4, 12, COL_YELLOW);
            gfx_rect(shots[i].x - 1, shots[i].y, 2, 12, COL_WHITE);
        }
    }
    /* The rocket flickers while it cannot be hurt again */
    if (invincible == 0 || ((invincible / 3) & 1)) {
        gfx_sprite(&spr_rocket, rx - BL_ROCKET_W / 2, ry, BL_SCALE, 0);
    }
    /* The floating letters rise until their time is up */
    for (i = 0; i < BL_MAX_FLOATERS; i++) {
        /* Draw each floating letter that still has time left */
        if (floaters[i].life > 0) {
            floaters[i].life--;
            floaters[i].y -= 2;
            gfx_char(floaters[i].x, floaters[i].y, floaters[i].letter, 2,
                     COL_YELLOW);
        }
    }
    fx_step();

    ui_strip_begin();
    ui_strip_points(score);
    i = ui_strip_time(util_seconds(frames_left));
    ui_strip_hearts(hearts, i - 6);
    return GAME_RUN;
}

/* Menu picture: two bugs and the rocket */
static void blast_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, COL_NAVY);
    /* A scatter of stars; the multipliers just spread them about */
    for (i = 0; i < 12; i++) {
        gfx_rect(x + (i * 37) % 92, y + (i * 53) % 90, 2, 2, COL_WHITE);
    }
    gfx_sprite(&spr_bug, x + 12, y + 8, 2, 0);
    gfx_sprite(&spr_bug, x + 52, y + 22, 2, 0);
    gfx_sprite(&spr_rocket, x + 36, y + 56, 2, 0);
    gfx_rect(x + 47, y + 40, 3, 12, COL_YELLOW);
}
