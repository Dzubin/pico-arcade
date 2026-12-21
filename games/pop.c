/* pop.c: balloons float up with a letter on each. Move the crosshair and
 * press A to pop the letters of the name in order.
 * Author: Thomas Dzubin.
 *
 * HOW A GAME IS BUILT (the same in every game file):
 *   - A Game record at the top names the game and points at three functions.
 *   - start() sets all the game's variables for a new round.
 *   - step() is called once a frame (30 times a second). It reads the
 *     buttons, moves things, draws the picture, and returns GAME_RUN to
 *     keep going, or GAME_WIN / GAME_OVER to end the round.
 *   - icon() draws the 96 by 96 picture shown on the menu.
 * The game's variables are "static", which keeps them private to this file
 * but keeps their values from one frame to the next.
 */
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "pop.h"

/* Forward declarations, so the Game record below can point at them */
static void pop_start(void);
static int pop_step(void);
static void pop_icon(int x, int y);

/* The game's record: name, menu frame colour, three help lines and the three
 * functions (see game.h) */
const Game game_pop = {
    NAME_POP, COL_BLUE, { HELP_POP_1, HELP_POP_2, HELP_POP_3 },
    pop_start, pop_step, pop_icon
};

/* One balloon and the letter it carries */
typedef struct {
    int x;              /* across the screen, in pixels */
    int yq;             /* centre, in quarter pixels */
    int speed;          /* quarter pixels per frame */
    int phase;          /* where in the sway this balloon starts */
    int wobble;         /* frames of shaking left after a wrong pop */
    char letter;        /* the letter on it */
    unsigned short col; /* its colour */
} Balloon;

/* The tables from pop.h become real arrays here */
static const char filler[] = POP_FILLER;
static const unsigned short balloon_cols[POP_NCOLS] = POP_COLS;
static const signed char sway[16] = POP_SWAY;
static const int cloud_pos[POP_NCLOUDS][2] = POP_CLOUDS;

/* The balloons, the crosshair and which letter of the name is wanted next */
static Balloon bal[POP_BALLOONS];
static int cur_x;               /* crosshair position */
static int cur_y;
static int target;              /* index of the wanted letter in the name */
static int words;               /* names finished so far */
static int score;
static int frames_left;         /* the clock, counted in frames */
static int banner;              /* frames left to show the name shout */
static int tick;                /* frames since the round began */

/* Is the wanted letter on any balloon other than number skip? */
static int has_target(int skip)
{
    int i;

    /* Look at each balloon in turn */
    for (i = 0; i < POP_BALLOONS; i++) {
        if (i != skip && bal[i].letter == player_letter(target)) {
            return 1;
        }
    }
    return 0;
}

/* Send up a balloon; at the start they are spread over the whole screen */
static void spawn(int i, int initial)
{
    Balloon *b = &bal[i];       /* a short name for the balloon being set up */

    b->x = POP_MARGIN + rnd(PLAY_W - 2 * POP_MARGIN);
    if (initial) {
        b->yq = (50 + rnd(PLAY_H - 60)) * 4;
    } else {
        /* A new balloon starts below the bottom edge and rises into view */
        b->yq = (PLAY_H + POP_R + rnd(POP_RESPAWN_SPREAD)) * 4;
    }
    b->speed = rnd_range(POP_SPEED_MIN, POP_SPEED_MAX);
    b->phase = rnd(64);
    b->wobble = 0;
    b->col = balloon_cols[rnd(POP_NCOLS)];
    if (rnd(100) < POP_FILLER_PCT) {
        /* a filler is never one of the name's own letters */
        do {
            b->letter = filler[rnd((int)sizeof(filler) - 1)];
        } while (strchr(player_name(), b->letter));
    } else {
        /* Otherwise one of the name's letters */
        b->letter = player_letter(rnd(player_length()));
    }
    /* There must always be a balloon that can be popped */
    if (!initial && !has_target(i)) {
        b->letter = player_letter(target);
    }
}

/* Set up a fresh game */
static void pop_start(void)
{
    int i;

    cur_x = PLAY_W / 2;
    cur_y = PLAY_H / 2;
    target = 0;
    words = 0;
    score = 0;
    banner = 0;
    tick = 0;
    frames_left = POP_SECONDS * FPS;
    /* Start every balloon spread over the screen */
    for (i = 0; i < POP_BALLOONS; i++) {
        spawn(i, 1);
    }
    /* Make sure the first wanted letter is on screen (-1 skips nothing) */
    if (!has_target(-1)) {
        bal[0].letter = player_letter(target);
    }
}

/* A balloon sways as it rises, and shakes after a wrong pop */
static int balloon_x(const Balloon *b)
{
    int shake = 0;

    /* While wobbling, jump 4 pixels one way then the other every 2 frames */
    if (b->wobble > 0) {
        if (b->wobble & 2) {
            shake = 4;
        } else {
            shake = -4;
        }
    }
    /* The sway table has 16 entries; ">> 2" makes it step every 4 frames
     * and "& 15" wraps the index round the table */
    return b->x + sway[((b->phase + tick) >> 2) & 15] + shake;
}

/* A pressed: pop the balloon under the crosshair, if it has the right letter */
static void try_pop(void)
{
    int i;
    int best = -1;              /* the nearest balloon found, or -1 for none */
    long bd = 0x7FFFFFFFL;      /* its distance squared; starts as huge */
    long d;
    long dx;
    long dy;
    long reach = POP_R + POP_AIM;
    int bx;
    int by;
    unsigned short col;

    /* Find the nearest balloon within reach of the crosshair. Distances are
     * compared squared (dx*dx + dy*dy), which avoids a square root. */
    for (i = 0; i < POP_BALLOONS; i++) {
        dx = cur_x - balloon_x(&bal[i]);
        dy = cur_y - bal[i].yq / 4;
        d = dx * dx + dy * dy;
        if (d <= reach * reach && d < bd) {
            bd = d;
            best = i;
        }
    }
    /* Nothing near the crosshair */
    if (best < 0) {
        snd_play(SND_MISS);
        return;
    }
    /* The wrong letter only makes it shake */
    if (bal[best].letter != player_letter(target)) {
        bal[best].wobble = POP_WOBBLE;
        snd_play(SND_BAD);
        return;
    }

    /* Right letter: burst it, score it and move on to the next letter */
    bx = balloon_x(&bal[best]);
    by = bal[best].yq / 4;
    col = bal[best].col;
    fx_burst(bx, by, col, 16);
    fx_burst(bx, by, COL_WHITE, 6);
    score += POP_POINTS_LETTER;
    target++;
    /* The whole name is done: bonus, banner and start again */
    if (target >= player_length()) {
        target = 0;
        words++;
        score += POP_POINTS_WORD;
        banner = POP_BANNER_FRAMES;
        snd_play(SND_FANFARE);
    } else {
        snd_play(SND_POP);
    }
    spawn(best, 0);
}

/* A long name takes longer to pop, so it need not be done as often */
static int words_goal(void)
{
    if (player_length() >= PLAYER_LONG) {
        return POP_WORDS_GOAL_LONG;
    }
    return POP_WORDS_GOAL;
}

/* One frame of the game */
static int pop_step(void)
{
    int i;
    int y;
    char shout[PLAYER_TEXT_MAX];
    unsigned short shout_col;

    tick++;
    /* Move the crosshair while a direction is held */
    if (inp_held & BTN_LEFT) {
        cur_x -= POP_CURSOR_SPEED;
    }
    if (inp_held & BTN_RIGHT) {
        cur_x += POP_CURSOR_SPEED;
    }
    if (inp_held & BTN_UP) {
        cur_y -= POP_CURSOR_SPEED;
    }
    if (inp_held & BTN_DOWN) {
        cur_y += POP_CURSOR_SPEED;
    }
    /* and keep it on the screen */
    cur_x = util_clamp(cur_x, 0, PLAY_W - 1);
    cur_y = util_clamp(cur_y, 0, PLAY_H - 1);

    /* Balloons rise; one that leaves the top comes round again */
    for (i = 0; i < POP_BALLOONS; i++) {
        bal[i].yq -= bal[i].speed;
        if (bal[i].wobble > 0) {
            bal[i].wobble--;
        }
        if (bal[i].yq < -(POP_R + 30) * 4) {
            spawn(i, 0);
        }
    }
    if (inp_pressed & BTN_A) {
        try_pop();
    }
    if (banner > 0) {
        banner--;
    }

    /* Enough names spelled wins; the clock running out loses */
    if (words >= words_goal()) {
        game_score = score + util_seconds(frames_left) * POP_POINTS_SECOND;
        return GAME_WIN;
    }
    frames_left--;
    if (frames_left <= 0) {
        game_score = score;
        return GAME_OVER;
    }

    /* Draw. The picture is built up from the back to the front: sky, clouds,
     * balloons, bursts, the name boxes, then the crosshair on top. */
    gfx_clear(COL_SKY);
    for (i = 0; i < POP_NCLOUDS; i++) {
        ui_cloud(cloud_pos[i][0], cloud_pos[i][1]);
    }
    /* Draw the balloons */
    for (i = 0; i < POP_BALLOONS; i++) {
        y = bal[i].yq / 4;
        ui_balloon(balloon_x(&bal[i]), y, bal[i].col, bal[i].letter);
    }
    fx_step();
    ui_name_boxes(4, 3, target, tick);
    /* The name shout flashes between yellow and white */
    if (banner > 0) {
        player_text(shout, "@!");
        if (banner & 4) {
            shout_col = COL_YELLOW;
        } else {
            shout_col = COL_WHITE;
        }
        gfx_text_c_sh(100, shout, ui_wide_scale(shout, 6), shout_col);
    }

    /* The crosshair: white lines and rings edged in black so it shows on
     * anything */
    gfx_ring(cur_x, cur_y, POP_AIM_RING + 1, COL_BLACK);
    gfx_ring(cur_x, cur_y, POP_AIM_RING, COL_WHITE);
    gfx_ring(cur_x, cur_y, POP_AIM_RING - 1, COL_BLACK);
    gfx_rect(cur_x - 22, cur_y - 1, 14, 3, COL_BLACK);
    gfx_rect(cur_x + 9, cur_y - 1, 14, 3, COL_BLACK);
    gfx_rect(cur_x - 1, cur_y - 22, 3, 14, COL_BLACK);
    gfx_rect(cur_x - 1, cur_y + 9, 3, 14, COL_BLACK);
    gfx_hline(cur_x - 21, cur_y, 12, COL_WHITE);
    gfx_hline(cur_x + 10, cur_y, 12, COL_WHITE);
    gfx_vline(cur_x, cur_y - 21, 12, COL_WHITE);
    gfx_vline(cur_x, cur_y + 10, 12, COL_WHITE);

    /* The status line at the bottom: score and seconds left */
    ui_strip_begin();
    ui_strip_score(score);
    ui_strip_time(util_seconds(frames_left));
    return GAME_RUN;
}

/* Menu picture: two balloons with the first two letters */
static void pop_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_SKY);
    ui_cloud(x + 54, y + 12);
    ui_balloon(x + 28, y + 34, COL_YELLOW, player_letter(0));
    ui_balloon(x + 68, y + 48, COL_LIME, player_letter(1));
}
