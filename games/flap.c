/* flap.c: Flap Bird. Press A to flap and fly the little bird through
 * the gaps between the pipes. Three hearts, fifteen pipes to pass.
 * Author: Thomas Dzubin.
 *
 * The bird stays at the same column. Every frame gravity adds a little to
 * its downward speed, and a flap throws the speed back up. The pipes slide
 * past on the left. The bird's height and speed are kept in sixteenths of a
 * pixel ("by" and "vy") so that gravity can be a small number such as 10/16
 * of a pixel a frame; divide by 16 to get the pixel row.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "flap.h"

static void flap_start(void);
static int flap_step(void);
static void flap_icon(int x, int y);

const Game game_flap = {
    NAME_FLAP, COL_SKY, { HELP_FLAP_1, HELP_FLAP_2, HELP_FLAP_3 },
    flap_start, flap_step, flap_icon
};

/* A pair of pipes with a gap between them */
typedef struct {
    int on;             /* 1 while this entry is in use */
    int x;              /* left edge */
    int gap_y;          /* centre of the gap */
    int passed;         /* 1 once the bird has got past (and been counted) */
} Pipe;

static Pipe pipes[FL_MAX_PIPES];
static long by;                 /* bird height in 1/16 pixel */
static long vy;                 /* its speed, positive is downward */
/* started is 0 until the first flap; since measures the distance from the
 * last pipe */
static int started;
static int since;
static int passed_count;
static int hearts;
static int invincible;          /* safe frames left after a bump */
static int scroll;              /* total distance travelled, for the clouds */
static int tick;

/* Bring in a new pair of pipes at the right hand edge */
static void add_pipe(void)
{
    int i;

    /* The first free entry is used, with the gap at a random height */
    for (i = 0; i < FL_MAX_PIPES; i++) {
        /* This entry is not in use, so the new pipes go here */
        if (!pipes[i].on) {
            pipes[i].on = 1;
            pipes[i].x = PLAY_W;
            pipes[i].gap_y = rnd_range(FL_GAP / 2 + FL_MARGIN,
                                       FL_GROUND_Y - FL_GAP / 2 - FL_MARGIN);
            pipes[i].passed = 0;
            return;
        }
    }
}

/* Set up a fresh game */
static void flap_start(void)
{
    int i;

    for (i = 0; i < FL_MAX_PIPES; i++) {
        pipes[i].on = 0;
    }
    by = (long)(PLAY_H / 2) * 16;
    vy = 0;
    started = 0;
    since = FL_SPACING - 60;    /* the first pipe comes fairly soon */
    passed_count = 0;
    hearts = FL_HEARTS;
    invincible = 0;
    scroll = 0;
    tick = 0;
}

/* After a bump the bird goes back into the gap of the next pipe */
static void recover(void)
{
    int i;
    int y = PLAY_H / 2;         /* the middle, if there is no pipe about */
    int nearest = PLAY_W * 2;   /* the column of the nearest pipe found */

    /* Of the pipes not yet behind the bird, find the nearest one: the table is
     * not kept in order of distance */
    for (i = 0; i < FL_MAX_PIPES; i++) {
        if (pipes[i].on && pipes[i].x + FL_PIPE_W > FL_BIRD_X - FL_BIRD_R &&
            pipes[i].x < nearest) {
            nearest = pipes[i].x;
            y = pipes[i].gap_y;
        }
    }
    by = (long)y * 16;
    vy = 0;
}

/* One pair of pipes with their caps and highlights */
static void draw_pipe(const Pipe *p)
{
    int top = p->gap_y - FL_GAP / 2;        /* the bottom of the upper pipe */
    int bottom = p->gap_y + FL_GAP / 2;     /* the top of the lower pipe */

    /* The upper pipe: body, light stripe, then the wider cap at its end */
    gfx_rect(p->x, 0, FL_PIPE_W, top, COL_GREEN);
    gfx_rect(p->x + 4, 0, 6, top, COL_LIME);
    gfx_rect(p->x - 3, top - 12, FL_PIPE_W + 6, 12, COL_GREEN);
    gfx_rect(p->x, top - 12, 6, 12, COL_LIME);
    /* The lower pipe is the same, upside down */
    gfx_rect(p->x, bottom, FL_PIPE_W, FL_GROUND_Y - bottom, COL_GREEN);
    gfx_rect(p->x + 4, bottom, 6, FL_GROUND_Y - bottom, COL_LIME);
    gfx_rect(p->x - 3, bottom, FL_PIPE_W + 6, 12, COL_GREEN);
    gfx_rect(p->x, bottom, 6, 12, COL_LIME);
}

/* The bird; wing picks which of two positions the wing is drawn in */
static void draw_bird(int cx, int cy, int wing)
{
    int wing_dy;                /* the wing's offset: up or down */

    if (wing) {
        wing_dy = -2;
    } else {
        wing_dy = 3;
    }
    gfx_disc(cx, cy, FL_BIRD_R + 1, COL_BLACK);     /* the outline */
    gfx_disc(cx, cy, FL_BIRD_R, COL_YELLOW);        /* the body */
    gfx_ellipse(cx - 4, cy + wing_dy, 5, 3, COL_ORANGE);
    gfx_disc(cx + 3, cy - 3, 3, COL_WHITE);         /* the eye */
    gfx_rect(cx + 4, cy - 3, 2, 2, COL_BLACK);
    gfx_rect(cx + 8, cy, 7, 4, COL_ORANGE);         /* the beak */
}

/* One frame of the game */
static int flap_step(void)
{
    int i;
    int y;                      /* the bird's height in whole pixels */
    int hit = 0;                /* set when something is struck this frame */
    int x;
    int bob;                    /* the waiting bird's up and down offset */

    tick++;
    /* Before the first flap the bird just bobs and waits */
    if (!started) {
        if ((tick / 8) & 1) {
            bob = 4;
        } else {
            bob = -4;
        }
        by = (long)(PLAY_H / 2 + bob) * 16;
        if (inp_pressed & (BTN_A | BTN_UP)) {
            started = 1;
            vy = -FL_FLAP;
            snd_play(SND_JUMP);
        }
    } else {
        /* A flap replaces the falling speed with an upward one */
        if (inp_pressed & (BTN_A | BTN_UP)) {
            vy = -FL_FLAP;
            snd_play(SND_JUMP);
        }
        /* Gravity, up to a top falling speed */
        vy += FL_GRAVITY;
        if (vy > FL_MAXFALL) {
            vy = FL_MAXFALL;
        }
        by += vy;
        scroll += FL_SPEED;
        since += FL_SPEED;
        /* A new pipe after every FL_SPACING pixels of travel */
        if (since >= FL_SPACING) {
            add_pipe();
            since = 0;
        }
        /* Slide the pipes left and drop those that have gone by */
        for (i = 0; i < FL_MAX_PIPES; i++) {
            /* Only the pipes in use move */
            if (pipes[i].on) {
                pipes[i].x -= FL_SPEED;
                if (pipes[i].x < -FL_PIPE_W - 4) {
                    pipes[i].on = 0;
                }
            }
        }
    }

    y = (int)(by / 16);
    /* The sky has a ceiling: stop there, without a penalty */
    if (y < FL_BIRD_R) {
        y = FL_BIRD_R;
        by = (long)y * 16;
        if (vy < 0) {
            vy = 0;
        }
    }
    /* The ground is solid too. Without this a bird that cannot be hurt just
     * after a bump would sink out of sight */
    if (y > FL_GROUND_Y - FL_BIRD_R) {
        y = FL_GROUND_Y - FL_BIRD_R;
        by = (long)y * 16;
        vy = 0;
    }
    if (invincible > 0) {
        invincible--;
    }
    /* See whether the bird has hit the ground or a pipe */
    if (invincible == 0) {
        if (y + FL_BIRD_R >= FL_GROUND_Y) {
            hit = 1;
        }
        /* Touching a pipe means overlapping it sideways while above or below
         * its gap */
        for (i = 0; i < FL_MAX_PIPES; i++) {
            /* Check the bird against this pair */
            if (pipes[i].on && FL_BIRD_X + FL_BIRD_R > pipes[i].x &&
                FL_BIRD_X - FL_BIRD_R < pipes[i].x + FL_PIPE_W &&
                (y - FL_BIRD_R < pipes[i].gap_y - FL_GAP / 2 ||
                 y + FL_BIRD_R > pipes[i].gap_y + FL_GAP / 2)) {
                hit = 1;
            }
        }
    }
    /* A bump costs a heart and puts the bird back in a safe place */
    if (hit) {
        hearts--;
        invincible = FL_INVINCIBLE;
        snd_play(SND_OUCH);
        fx_burst(FL_BIRD_X, y, COL_YELLOW, 12);
        if (hearts <= 0) {
            game_score = passed_count * FL_POINTS;
            return GAME_OVER;
        }
        recover();
        y = (int)(by / 16);
    }
    /* Count each pipe once, as the bird gets past it */
    for (i = 0; i < FL_MAX_PIPES; i++) {
        /* A pipe not yet counted whose right edge is behind the bird */
        if (pipes[i].on && !pipes[i].passed &&
            pipes[i].x + FL_PIPE_W < FL_BIRD_X - FL_BIRD_R) {
            pipes[i].passed = 1;
            passed_count++;
            snd_play(SND_GOOD);
        }
    }
    if (passed_count >= FL_GOAL) {
        game_score = passed_count * FL_POINTS + hearts * FL_POINTS_HEART;
        return GAME_WIN;
    }

    /* Draw */
    gfx_clear(COL_SKY);
    /* Clouds drift at a third of the pipes' speed, which makes them look far
     * away. They repeat every 120 pixels, so "% 120" hides the wrap. */
    for (i = -1; i < 3; i++) {
        x = i * 120 - (scroll / 3) % 120 + 40;
        ui_cloud(x, 40 + (i & 1) * 50);
    }
    for (i = 0; i < FL_MAX_PIPES; i++) {
        if (pipes[i].on) {
            draw_pipe(&pipes[i]);
        }
    }
    gfx_rect(0, FL_GROUND_Y, PLAY_W, PLAY_H - FL_GROUND_Y, COL_BROWN);
    gfx_rect(0, FL_GROUND_Y, PLAY_W, 4, COL_LIME);
    /* The bird flickers while it cannot be hurt; its wing flaps every 5
     * frames */
    if (invincible == 0 || ((invincible / 4) & 1)) {
        draw_bird(FL_BIRD_X, y, (tick / 5) & 1);
    }
    fx_step();
    /* A flashing prompt until the first flap */
    if (!started && ((tick / 10) & 1)) {
        gfx_text_c_sh(150, "PRESS A", 3, COL_WHITE);
    }

    /* The braces are there so buf can be declared here */
    ui_strip_begin();
    {
        char buf[16];

        sprintf(buf, "PIPES %d/%d", passed_count, FL_GOAL);
        ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    }
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: the bird about to fly between pipes */
static void flap_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_SKY);
    /* The two pipes, each with a cap, and the ground */
    gfx_rect(x + 62, y, 26, 34, COL_GREEN);
    gfx_rect(x + 59, y + 28, 32, 8, COL_GREEN);
    gfx_rect(x + 62, y + 60, 26, 36, COL_GREEN);
    gfx_rect(x + 59, y + 60, 32, 8, COL_GREEN);
    gfx_rect(x, y + 88, 96, 8, COL_BROWN);
    gfx_rect(x, y + 88, 96, 3, COL_LIME);
    /* The bird: outline, body, wing, eye and beak */
    gfx_disc(x + 30, y + 48, 14, COL_BLACK);
    gfx_disc(x + 30, y + 48, 12, COL_YELLOW);
    gfx_ellipse(x + 24, y + 52, 7, 4, COL_ORANGE);
    gfx_disc(x + 36, y + 43, 4, COL_WHITE);
    gfx_rect(x + 37, y + 43, 3, 3, COL_BLACK);
    gfx_rect(x + 41, y + 49, 9, 5, COL_ORANGE);
}
