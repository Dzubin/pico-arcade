/* says.c: a memory game. Four pads carry letters of the name. Watch the
 * pads light up, then press the same directions in the same order.
 * Author: Thomas Dzubin.
 *
 * The round is run by a "phase" variable: the game is always in exactly one
 * phase (intro, showing the sequence, waiting for the player, right, wrong),
 * and each pass through says_step() does the work of the current phase. This
 * is a small state machine, the same idea as the shell's screens.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "says.h"

static void says_start(void);
static int says_step(void);
static void says_icon(int x, int y);

const Game game_says = {
    NAME_SAYS, COL_PURPLE, { HELP_SAYS_1, HELP_SAYS_2, HELP_SAYS_3 },
    says_start, says_step, says_icon
};

/* One of the four coloured pads: where it is, its colours, sound and button */
typedef struct {
    int x;                      /* top left corner */
    int y;
    int w;                      /* size */
    int h;
    unsigned short col;         /* the pad colour */
    unsigned short ink;         /* the letter colour */
    int tune;                   /* the SND_ number played when it lights */
    unsigned int button;        /* the direction button that matches it */
} Pad;

static const Pad pads[4] = SAYS_PADS;

/* The parts of a round: get ready, watch, repeat it, right or wrong */
enum {
    PH_INTRO,
    PH_SHOW,
    PH_INPUT,
    PH_GOOD,
    PH_BAD
};

/* The sequence to repeat, how long it is now and where we are in it */
static int seq[SAYS_MAX];       /* pad numbers 0 to 3, chosen at random */
static int len;                 /* how many of them are in use now */
static int phase;               /* which PH_ part of the round we are in */
static int timer;               /* frames left in the current pause */
static int idx;                 /* next step to show while replaying */
static int pos;                 /* next step the player must press */
static int lit;                 /* which pad is lit, or -1 for none */
static int lit_time;            /* frames until it goes dark */
static int hearts;              /* mistakes still allowed */
static int done_len;            /* the longest sequence done correctly */

/* Light one pad for a while and play its note */
static void light(int p, int frames)
{
    lit = p;
    lit_time = frames;
    snd_play(pads[p].tune);
}

/* Set up a fresh game with a new random sequence */
static void says_start(void)
{
    int i;

    /* The whole sequence is chosen now; only the first len steps are used
     * at first, and each success makes one more of them count */
    for (i = 0; i < SAYS_MAX; i++) {
        seq[i] = rnd(4);
    }
    len = SAYS_START_LEN;
    phase = PH_INTRO;
    timer = SAYS_INTRO_FRAMES;
    hearts = SAYS_HEARTS;
    done_len = 0;
    lit = -1;
    lit_time = 0;
}

/* Play the sequence back from the start */
static void begin_show(void)
{
    phase = PH_SHOW;
    idx = 0;
    timer = SAYS_GAP_FRAMES;
    lit = -1;
}

/* One frame of the game */
static int says_step(void)
{
    int i;
    int p;
    int cx;
    int cy;
    char buf[8];
    const char *msg = "";               /* the words on the status line */
    unsigned short msg_col = COL_WHITE;

    /* Put out the lit pad when its time is up */
    if (lit_time > 0) {
        lit_time--;
        if (lit_time == 0) {
            lit = -1;
        }
    }

    /* Each part of the round has its own rules */
    switch (phase) {
    case PH_INTRO:
        timer--;
        if (timer <= 0) {
            begin_show();
        }
        msg = "GET READY";
        msg_col = COL_YELLOW;
        break;
    /* Light the pads one after another, then hand over to the player */
    case PH_SHOW:
        msg = "WATCH";
        msg_col = COL_CYAN;
        timer--;
        /* Time for the next step of the playback */
        if (timer <= 0) {
            if (idx >= len) {
                /* All shown: now it is the player's turn */
                phase = PH_INPUT;
                pos = 0;
                lit = -1;
            } else {
                light(seq[idx], SAYS_ON_FRAMES);
                idx++;
                timer = SAYS_ON_FRAMES + SAYS_GAP_FRAMES;
            }
        }
        break;
    case PH_INPUT:
        msg = "YOUR TURN";
        msg_col = COL_LIME;
        /* See which pad's button was pressed */
        for (p = 0; p < 4; p++) {
            /* The first pad button found decides this frame */
            if (inp_pressed & pads[p].button) {
                light(p, SAYS_TAP_FRAMES);
                /* Right pad: on to the next, or the whole sequence is done */
                if (p == seq[pos]) {
                    pos++;
                    if (pos >= len) {
                        phase = PH_GOOD;
                        timer = SAYS_PAUSE_FRAMES;
                        done_len = len;
                    }
                } else {
                    /* Wrong pad: lose a heart */
                    snd_play(SND_BAD);
                    hearts--;
                    phase = PH_BAD;
                    timer = SAYS_PAUSE_FRAMES;
                }
                break;
            }
        }
        break;
    /* A round passed makes the sequence one longer */
    case PH_GOOD:
        msg = "GOOD!";
        msg_col = COL_LIME;
        timer--;
        /* The happy sound comes a few frames after the pad's own note, so
         * the two do not cut each other off */
        if (timer == SAYS_PAUSE_FRAMES - 4) {
            snd_play(SND_GOOD);
        }
        /* When the pause is over, win or make the sequence longer */
        if (timer <= 0) {
            if (len >= SAYS_GOAL) {
                game_score = done_len * SAYS_POINTS + hearts * SAYS_POINTS_HEART;
                return GAME_WIN;
            }
            len++;
            begin_show();
        }
        break;
    /* PH_BAD: show OOPS, then play the same sequence again */
    default:
        msg = "OOPS";
        msg_col = COL_ORANGE;
        timer--;
        /* Out of hearts ends the game */
        if (timer <= 0) {
            if (hearts <= 0) {
                game_score = done_len * SAYS_POINTS;
                return GAME_OVER;
            }
            begin_show();
        }
        break;
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* The four pads; the lit one is brighter and has a bigger letter */
    for (i = 0; i < 4; i++) {
        const Pad *pd = &pads[i];

        if (lit == i) {
            ui_tile(pd->x, pd->y, pd->w, pd->h, pd->col, COL_WHITE,
                    player_letter(i), SAYS_LETTER_SCALE + 1, pd->ink);
        } else {
            /* A dark pad is the same colour at 62 percent brightness */
            ui_tile(pd->x, pd->y, pd->w, pd->h, gfx_shade(pd->col, 62),
                    gfx_shade(pd->col, 62), player_letter(i),
                    SAYS_LETTER_SCALE, pd->ink);
        }
    }
    /* The ring in the middle shows the length of the sequence */
    cx = PLAY_W / 2;
    cy = PLAY_H / 2;
    gfx_disc(cx, cy, 26, COL_WHITE);
    gfx_disc(cx, cy, 23, COL_NAVY);
    sprintf(buf, "%d", len);
    gfx_text(cx - 8 * 4 / 2, cy - 16, buf, 4, COL_YELLOW);

    ui_strip_begin();
    ui_strip_text(STRIP_MSG_X, msg, msg_col);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: the four pads */
static void says_icon(int x, int y)
{
    static const int pos_xy[4][2] = SAYS_ICON_POS;
    int i;

    gfx_rect(x, y, 96, 96, COL_NAVY);
    for (i = 0; i < 4; i++) {
        ui_tile(x + pos_xy[i][0], y + pos_xy[i][1], SAYS_ICON_PAD,
                SAYS_ICON_PAD, pads[i].col, pads[i].col, player_letter(i), 2,
                pads[i].ink);
    }
}
