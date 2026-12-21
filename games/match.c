/* match.c: sixteen cards lie face down. Turn two at a time and find the
 * pairs: the letters of the name and four pictures.
 * Author: Thomas Dzubin.
 *
 * There are 16 cards, which is 8 pairs. Each card has a "face" number: the
 * numbers 0 to 7 each appear twice. A face below num_letters is a letter of
 * the name, and the higher faces are pictures. The cards are shuffled once
 * at the start, so the positions are random.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "match.h"

static void match_start(void);
static int match_step(void);
static void match_icon(int x, int y);

const Game game_match = {
    NAME_MATCH, COL_PINK, { HELP_MATCH_1, HELP_MATCH_2, HELP_MATCH_3 },
    match_start, match_step, match_icon
};

/* A card is face down, turned up, or matched and finished with */
enum {
    C_DOWN,
    C_UP,
    C_DONE
};

static const unsigned short letter_cols[PLAYER_MAX_LEN] = MT_LETTER_COLS;
static const MatchPicture pictures[MT_PICTURE_COUNT] = MT_PICTURES;

static char letters[PLAYER_MAX_LEN + 1];    /* different letters in the name */
static int num_letters;

/* For each card: its picture and its state; then the frame's position and
 * the two cards turned up */
static int face[MT_CARDS];      /* the face number of each card */
static int state[MT_CARDS];     /* C_DOWN, C_UP or C_DONE */
static int cur;                 /* the card the frame is on */
static int first;               /* the first card turned (-1 when none) */
static int second;              /* the second card turned (-1 when none) */
static int wait;                /* frames left of looking at two cards */
static int tries;               /* pairs of cards turned so far */
static int pairs;               /* pairs found */
static int tick;

/* Set up a fresh game with the cards shuffled */
static void match_start(void)
{
    int i;
    int j;
    int t;

    num_letters = player_letters(letters);
    /* Two of each face, all face down (i / 2 is 0, 0, 1, 1, 2, 2...) */
    for (i = 0; i < MT_CARDS; i++) {
        face[i] = i / 2;
        state[i] = C_DOWN;
    }
    /* Shuffle: swap each card with a random one at or before it. This is
     * the Fisher-Yates shuffle, which makes every order equally likely. */
    for (i = MT_CARDS - 1; i > 0; i--) {
        j = rnd(i + 1);
        t = face[i];
        face[i] = face[j];
        face[j] = t;
    }
    cur = 0;
    first = -1;
    second = -1;
    wait = 0;
    tries = 0;
    pairs = 0;
    tick = 0;
}

/* Faces below num_letters are letters, the rest are pictures */
static void draw_face(int f, int x, int y)
{
    const MatchPicture *p;

    if (f < num_letters) {
        gfx_char(x + (MT_W - 32) / 2, y + (MT_H - 32) / 2, letters[f], 4,
                 letter_cols[f]);
        return;
    }
    /* A picture: centred on the card */
    p = &pictures[f - num_letters];
    gfx_sprite(p->sprite, x + (MT_W - p->sprite->w * p->scale) / 2,
               y + (MT_H - p->sprite->h * p->scale) / 2, p->scale, 0);
}

/* Turn a card up; the second of a pair starts the time to look at them */
static void flip(int i)
{
    state[i] = C_UP;
    snd_play(SND_FLIP);
    if (first < 0) {
        first = i;
    } else {
        second = i;
        tries++;
        wait = MT_LOOK_FRAMES;
    }
}

/* One frame of the game */
static int match_step(void)
{
    int i;
    int x;
    int y;
    int col = cur % MT_COLS;    /* the frame's column and row */
    int row = cur / MT_COLS;
    unsigned short edge_col;    /* the colour of a card's outer border */
    unsigned short inner_col;   /* the colour of its face */
    unsigned short frame_col;

    tick++;
    /* Two cards are up: wait, then keep them or turn them back */
    if (wait > 0) {
        wait--;
        if (wait == 0) {
            /* A match stays turned up */
            if (face[first] == face[second]) {
                state[first] = C_DONE;
                state[second] = C_DONE;
                pairs++;
                snd_play(SND_MATCH);
                fx_burst(MT_X0 + (first % MT_COLS) * MT_STEP_X + MT_W / 2,
                         MT_Y0 + (first / MT_COLS) * MT_STEP_Y + MT_H / 2,
                         COL_YELLOW, 10);
                fx_burst(MT_X0 + (second % MT_COLS) * MT_STEP_X + MT_W / 2,
                         MT_Y0 + (second / MT_COLS) * MT_STEP_Y + MT_H / 2,
                         COL_YELLOW, 10);
            } else {
                /* No match: both go back face down */
                state[first] = C_DOWN;
                state[second] = C_DOWN;
                snd_play(SND_MISS);
            }
            first = -1;
            second = -1;
        }
    } else {
        /* Otherwise the arrows move the frame and A turns a card */
        if ((inp_rep & BTN_LEFT) && col > 0) {
            cur--;
        }
        if ((inp_rep & BTN_RIGHT) && col < MT_COLS - 1) {
            cur++;
        }
        if ((inp_rep & BTN_UP) && row > 0) {
            cur -= MT_COLS;
        }
        if ((inp_rep & BTN_DOWN) && row < MT_ROWS - 1) {
            cur += MT_COLS;
        }
        if ((inp_pressed & BTN_A) && state[cur] == C_DOWN) {
            flip(cur);
        }
    }

    /* All pairs found; fewer tries make a higher score */
    if (pairs >= MT_CARDS / 2) {
        game_score = util_clamp(MT_SCORE_BASE - tries * MT_SCORE_PER_TRY,
                                MT_SCORE_MIN, MT_SCORE_BASE);
        return GAME_WIN;
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* Draw each card: its back, or its face on a light or finished colour */
    for (i = 0; i < MT_CARDS; i++) {
        x = MT_X0 + (i % MT_COLS) * MT_STEP_X;
        y = MT_Y0 + (i / MT_COLS) * MT_STEP_Y;
        /* A face down card shows only a question mark */
        if (state[i] == C_DOWN) {
            gfx_rect(x, y, MT_W, MT_H, COL_WHITE);
            gfx_rect(x + 3, y + 3, MT_W - 6, MT_H - 6, COL_PURPLE);
            gfx_char(x + (MT_W - 24) / 2, y + (MT_H - 24) / 2, '?', 3,
                     COL_WHITE);
        } else {
            /* Turned up or matched, so its face shows. A finished pair has
             * a green border and a cream face so it stands out. */
            if (state[i] == C_DONE) {
                edge_col = COL_LIME;
                inner_col = COL_CREAM;
            } else {
                edge_col = COL_WHITE;
                inner_col = COL_WHITE;
            }
            gfx_rect(x, y, MT_W, MT_H, edge_col);
            gfx_rect(x + 3, y + 3, MT_W - 6, MT_H - 6, inner_col);
            draw_face(face[i], x, y);
        }
    }
    fx_step();
    /* The frame around the chosen card flashes between yellow and cyan */
    x = MT_X0 + (cur % MT_COLS) * MT_STEP_X;
    y = MT_Y0 + (cur / MT_COLS) * MT_STEP_Y;
    if ((tick / 6) & 1) {
        frame_col = COL_YELLOW;
    } else {
        frame_col = COL_CYAN;
    }
    gfx_frame(x - 3, y - 3, MT_W + 6, MT_H + 6, 3, frame_col);

    ui_strip_begin();
    /* The braces are there so buf can be declared here */
    {
        char buf[16];

        sprintf(buf, "TRIES %d", tries);
        ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
        sprintf(buf, "%d/%d", pairs, MT_CARDS / 2);
        ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_YELLOW);
    }
    return GAME_RUN;
}

/* Menu picture: one card up and one face down */
static void match_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_NAVY);
    gfx_rect(x + 6, y + 18, 40, 60, COL_WHITE);
    gfx_rect(x + 9, y + 21, 34, 54, COL_WHITE);
    gfx_char(x + 11, y + 32, player_letter(0), 4, COL_RED);
    gfx_rect(x + 52, y + 18, 40, 60, COL_WHITE);
    gfx_rect(x + 55, y + 21, 34, 54, COL_PURPLE);
    gfx_char(x + 61, y + 36, '?', 3, COL_WHITE);
}
