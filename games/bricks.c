/* bricks.c: a bat and ball game where the bricks spell the name. Knock out
 * every brick; the ball may be lost five times.
 * Author: Thomas Dzubin.
 *
 * The ball's position and speed are kept in 1/16 pixels ("fixed point"):
 * whole numbers cannot hold a fraction, so a position of 160 means 10
 * pixels. Dividing by 16 gives the pixel to draw at. This allows slow,
 * smooth movement without floating point.
 *
 * The wall is built from letter patterns: each letter of the name is a 5 by
 * 7 grid of marks (see BR_FONT in bricks.h) and every mark becomes a brick.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "bricks.h"

static void bricks_start(void);
static int bricks_step(void);
static void bricks_icon(int x, int y);

const Game game_bricks = {
    NAME_BRICKS, COL_ORANGE, { HELP_BRICKS_1, HELP_BRICKS_2, HELP_BRICKS_3 },
    bricks_start, bricks_step, bricks_icon
};

/* The brick alphabet, a colour for each letter and the ball's sideways
 * speeds. font[letter][row][column] is a character: '#' for a brick. */
static const char *const font[26][BR_LETTER_H] = BR_FONT;
static const unsigned short letter_cols[PLAYER_MAX_LEN] = BR_LETTER_COLS;
static const int launch_vx[BR_ANGLES] = BR_ANGLE_VX;

/* Which bricks are still standing and what colour each one is */
static unsigned char alive[BR_ROWS][BR_MAX_COLS];
static unsigned short colour[BR_ROWS][BR_MAX_COLS];
static int cols;                /* columns of bricks for this name */
static int brick_w;             /* width of one brick in pixels */
static int wall_x;              /* left edge of the wall */
/* Bricks left, where the bat is, and the ball */
static int remaining;
static int pad_x;               /* centre of the bat */
static long bx;                 /* ball centre in 1/16 pixel */
static long by;
static long vx;                 /* ball speed in 1/16 pixel per frame */
static long vy;
static int stuck;               /* 1 while the ball rides on the bat */
static int lives;
static int score;
static int tick;

/* Lay out the wall so that the bricks spell the name */
static void build_bricks(void)
{
    int l;                      /* which letter of the name */
    int r;                      /* row within the letter */
    int c;                      /* column within the letter */

    /* Five columns a letter and one between; longer names get narrower
     * bricks */
    cols = player_length() * (BR_LETTER_W + 1) - 1;
    brick_w = BR_FIELD_W / cols;
    if (brick_w > BR_W) {
        brick_w = BR_W;
    }
    wall_x = (PLAY_W - cols * brick_w) / 2;     /* centre the wall */

    remaining = 0;
    /* Start with an empty wall */
    for (r = 0; r < BR_ROWS; r++) {
        for (c = 0; c < BR_MAX_COLS; c++) {
            alive[r][c] = 0;
        }
    }
    /* For each letter of the name, */
    for (l = 0; l < player_length(); l++) {
        /* go through the 5 by 7 pattern of that letter */
        for (r = 0; r < BR_LETTER_H; r++) {
            for (c = 0; c < BR_LETTER_W; c++) {
                /* and put a brick wherever the pattern has a mark. The
                 * letter 'A' is entry 0, so subtracting 'A' from a letter
                 * gives its place in the font. */
                if (font[player_letter(l) - 'A'][r][c] == '#') {
                    alive[r][l * (BR_LETTER_W + 1) + c] = 1;
                    colour[r][l * (BR_LETTER_W + 1) + c] = letter_cols[l];
                    remaining++;
                }
            }
        }
    }
}

/* Park the ball on the bat, waiting to be launched */
static void serve(void)
{
    stuck = 1;
    bx = (long)pad_x * 16;
    by = (long)(BR_PAD_Y - BR_BALL) * 16;
    vx = 0;
    vy = 0;
}

/* Set up a fresh game */
static void bricks_start(void)
{
    build_bricks();
    pad_x = PLAY_W / 2;
    /* A long name has more bricks, so it gets more balls */
    if (player_length() >= PLAYER_LONG) {
        lives = BR_LIVES_LONG;
    } else {
        lives = BR_LIVES;
    }
    score = 0;
    tick = 0;
    serve();
}

/* Is there a brick under the pixel (x, y)? Removes it if so. */
static int brick_at(int x, int y)
{
    /* Which column and row of the wall the pixel is in */
    int c = (x - wall_x) / brick_w;
    int r = (y - BR_Y0) / BR_H;

    /* Outside the wall altogether */
    if (x < wall_x || y < BR_Y0 || c >= cols || r >= BR_ROWS) {
        return 0;
    }
    /* Already knocked out */
    if (!alive[r][c]) {
        return 0;
    }
    alive[r][c] = 0;
    remaining--;
    score += BR_POINTS;
    fx_burst(wall_x + c * brick_w + brick_w / 2, BR_Y0 + r * BR_H + BR_H / 2,
             colour[r][c], 3);
    snd_play(SND_STEP);
    return 1;
}

/* Test the four corners of the ball at the pixel position (px, py) */
static int ball_hits_brick(int px, int py)
{
    int hit = 0;
    int h = BR_BALL / 2;        /* half the ball's size */

    /* "|=" sets hit if any corner hit a brick. All four are always tested,
     * so a ball touching two bricks knocks out both. */
    hit |= brick_at(px - h, py - h);
    hit |= brick_at(px + h, py - h);
    hit |= brick_at(px - h, py + h);
    hit |= brick_at(px + h, py + h);
    return hit;
}

/* Send the ball off at a random angle */
static void launch(void)
{
    int a = rnd(BR_ANGLES);

    /* Never straight up, or it would only go up and down */
    if (launch_vx[a] == 0) {
        a = BR_ANGLES - 1;
    }
    vx = launch_vx[a];
    /* Choose the upward speed so the total speed is always the same: by
     * Pythagoras, speed squared = vx squared + vy squared. The minus sign
     * makes it go up the screen. */
    vy = -util_isqrt(BR_SPEED * BR_SPEED - vx * vx);
    stuck = 0;
}

/* Move the ball and bounce it off walls, bricks and the bat */
static void ball_and_bat(void)
{
    long nx;                    /* the ball's new position */
    long ny;
    int idx;                    /* where on the bat the ball landed */

    /* Sideways first: bounce off a side wall or the side of a brick. The
     * ball is moved one direction at a time so a bounce knows which way to
     * turn. */
    nx = bx + vx;
    if (nx < (BR_BALL / 2) * 16 || nx > (PLAY_W - BR_BALL / 2) * 16) {
        vx = -vx;
        nx = bx + vx;
    } else if (ball_hits_brick((int)(nx / 16), (int)(by / 16))) {
        vx = -vx;
        nx = bx;
    }
    bx = nx;

    ny = by + vy;
    /* Then up or down: the ceiling, or the top or bottom of a brick */
    if (ny < (BR_BALL / 2) * 16) {
        vy = -vy;
        ny = by + vy;
    } else if (ball_hits_brick((int)(bx / 16), (int)(ny / 16))) {
        vy = -vy;
        ny = by;
    }
    by = ny;

    /* The bat: the ball must be moving down, level with the bat, and
     * between its two ends */
    if (vy > 0 && by / 16 + BR_BALL / 2 >= BR_PAD_Y &&
        by / 16 <= BR_PAD_Y + BR_PAD_H &&
        bx / 16 >= pad_x - BR_PAD_W / 2 - BR_BALL / 2 &&
        bx / 16 <= pad_x + BR_PAD_W / 2 + BR_BALL / 2) {
        /* Where it lands on the bat sets the angle it leaves at: the bat is
         * split into BR_ANGLES zones, left to right */
        idx = (int)((bx / 16 - (pad_x - BR_PAD_W / 2)) * BR_ANGLES /
                    BR_PAD_W);
        idx = util_clamp(idx, 0, BR_ANGLES - 1);
        vx = launch_vx[idx];
        vy = -util_isqrt(BR_SPEED * BR_SPEED - vx * vx);
        by = (long)(BR_PAD_Y - BR_BALL / 2) * 16;
        snd_play(SND_BLIP);
    }
}

/* One frame of the game */
static int bricks_step(void)
{
    int r;
    int c;
    int i;

    tick++;
    /* Move the bat and keep it on the screen */
    if (inp_held & BTN_LEFT) {
        pad_x -= BR_PAD_SPEED;
    }
    if (inp_held & BTN_RIGHT) {
        pad_x += BR_PAD_SPEED;
    }
    pad_x = util_clamp(pad_x, BR_PAD_W / 2, PLAY_W - BR_PAD_W / 2);

    /* Waiting on the bat the ball follows it, until A serves */
    if (stuck) {
        bx = (long)pad_x * 16;
        if (inp_pressed & (BTN_A | BTN_UP)) {
            launch();
            snd_play(SND_JUMP);
        }
    } else {
        /* Otherwise it is in play: move it and see whether it is lost */
        ball_and_bat();
        /* Off the bottom of the screen: one ball fewer */
        if (by / 16 > PLAY_H + BR_BALL) {
            lives--;
            snd_play(SND_OUCH);
            if (lives <= 0) {
                game_score = score;
                return GAME_OVER;
            }
            serve();
        }
    }
    /* Every brick gone: a bonus for the balls left over */
    if (remaining <= 0) {
        game_score = score + lives * BR_POINTS_LIFE;
        return GAME_WIN;
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* Draw the bricks still standing, each with a light top edge */
    for (r = 0; r < BR_ROWS; r++) {
        /* Every brick position in the wall */
        for (c = 0; c < cols; c++) {
            /* Knocked out bricks are simply not drawn */
            if (alive[r][c]) {
                gfx_rect(wall_x + c * brick_w, BR_Y0 + r * BR_H, brick_w - 1,
                         BR_H - 1, colour[r][c]);
                gfx_rect(wall_x + c * brick_w, BR_Y0 + r * BR_H, brick_w - 1,
                         1, COL_WHITE);
            }
        }
    }
    fx_step();
    /* The bat: a white outline with a cyan middle */
    gfx_rect(pad_x - BR_PAD_W / 2, BR_PAD_Y, BR_PAD_W, BR_PAD_H, COL_WHITE);
    gfx_rect(pad_x - BR_PAD_W / 2 + 2, BR_PAD_Y + 2, BR_PAD_W - 4,
             BR_PAD_H - 4, COL_CYAN);
    /* The ball, from its 1/16 pixel position back to whole pixels */
    i = (int)(bx / 16);
    gfx_disc(i, (int)(by / 16), BR_BALL / 2 + 1, COL_YELLOW);
    /* A blinking reminder while the ball is waiting */
    if (stuck && ((tick / 10) & 1)) {
        gfx_text_c_sh(BR_HINT_Y, "PRESS A", 2, COL_WHITE);
    }

    ui_strip_begin();
    ui_strip_score(score);
    ui_strip_hearts(lives, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: the name in little bricks */
static void bricks_icon(int x, int y)
{
    int l;
    int r;
    int c;
    /* Shrink the cells until the whole name fits in the picture */
    int across = player_length() * (BR_LETTER_W + 1) - 1;
    int cell;
    int dot;
    int left;

    cell = 94 / across;
    if (cell > 4) {
        cell = 4;               /* never bigger than 4 pixels */
    }
    /* Leave a gap between bricks when there is room for one */
    if (cell > 2) {
        dot = cell - 1;
    } else {
        dot = cell;
    }
    left = x + (96 - across * cell) / 2;

    gfx_rect(x, y, 96, 96, COL_NAVY);
    /* The same walk through the letter patterns as when building the wall */
    for (l = 0; l < player_length(); l++) {
        /* Each row of the letter's pattern, */
        for (r = 0; r < BR_LETTER_H; r++) {
            /* then each mark across that row */
            for (c = 0; c < BR_LETTER_W; c++) {
                if (font[player_letter(l) - 'A'][r][c] == '#') {
                    gfx_rect(left + (l * (BR_LETTER_W + 1) + c) * cell,
                             y + 12 + r * 4, dot, 3, letter_cols[l]);
                }
            }
        }
    }
    gfx_rect(x + 30, y + 82, 36, 6, COL_WHITE);     /* the bat */
    gfx_disc(x + 56, y + 62, 4, COL_YELLOW);        /* the ball */
}
