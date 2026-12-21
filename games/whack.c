/* whack.c: moles pop up out of nine holes, each wearing a sign with one of
 * the letters of the name. Move the frame and press A to whack.
 * Author: Thomas Dzubin.
 *
 * The nine holes are numbered 0 to 8 in a 3 by 3 grid, row by row. For a
 * hole number h, "h % 3" is its column and "h / 3" is its row. Each mole is
 * a little state machine: empty, rising, up, falling or hit.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "whack.h"

static void whack_start(void);
static int whack_step(void);
static void whack_icon(int x, int y);

const Game game_whack = {
    NAME_WHACK, COL_BROWN, { HELP_WHACK_1, HELP_WHACK_2, HELP_WHACK_3 },
    whack_start, whack_step, whack_icon
};

/* What a hole is doing: empty, or a mole on its way up, up, going down or
 * hit */
enum {
    M_EMPTY,
    M_RISING,
    M_UP,
    M_FALLING,
    M_HIT
};

/* One hole and the mole in it */
typedef struct {
    int state;          /* one of the M_ values above */
    int up;             /* how far out of the hole, in pixels */
    int timer;          /* frames left in the present state */
    int gold;           /* 1 for a gold mole, which scores more */
    char letter;        /* the letter on its sign */
    int bonk;           /* frames left of the BONK text */
} Mole;


static Mole moles[WH_HOLES];
static int cur;                 /* the hole the frame is on */
static int score;
static int frames_left;
static int next_letter;         /* the next letter of the name to put on a sign */
static int tick;

/* Set up a fresh game */
static void whack_start(void)
{
    int i;

    for (i = 0; i < WH_HOLES; i++) {
        moles[i].state = M_EMPTY;
        moles[i].up = 0;
        moles[i].bonk = 0;
    }
    cur = WH_HOLES / 2;         /* the middle hole */
    score = 0;
    next_letter = 0;
    tick = 0;
    frames_left = WH_SECONDS * FPS;
}

/* How many holes have a mole in them */
static int active_count(void)
{
    int i;
    int n = 0;

    for (i = 0; i < WH_HOLES; i++) {
        if (moles[i].state != M_EMPTY) {
            n++;
        }
    }
    return n;
}

/* Maybe send up another mole; more may be out at once as time goes on */
static void spawn_mole(void)
{
    int tries;
    int h;
    /* One mole at first, and one more for each WH_RAMP_FRAMES played */
    int max_active = 1 + (WH_SECONDS * FPS - frames_left) / WH_RAMP_FRAMES;

    if (max_active > WH_MAX_ACTIVE) {
        max_active = WH_MAX_ACTIVE;
    }
    /* Too many already, or not this frame (a chance of WH_SPAWN_PCT in 100) */
    if (active_count() >= max_active || rnd(100) >= WH_SPAWN_PCT) {
        return;
    }
    /* Pick an empty hole at random */
    for (tries = 0; tries < 12; tries++) {
        h = rnd(WH_HOLES);
        /* The new mole takes the next letter of the name */
        if (moles[h].state == M_EMPTY) {
            moles[h].state = M_RISING;
            moles[h].up = 0;
            moles[h].timer = rnd_range(WH_STAY_MIN, WH_STAY_MAX);
            moles[h].gold = (rnd(100) < WH_GOLD_PCT);
            moles[h].letter = player_letter(next_letter);
            next_letter++;
            return;
        }
    }
}

/* A pressed: bonk the mole under the frame, if enough of it is showing */
static void whack(void)
{
    Mole *m = &moles[cur];
    int hx = (cur % 3) * WH_CELL_W + WH_CELL_W / 2;    /* the hole's centre */
    int hy = (cur / 3) * WH_CELL_H + WH_HOLE_Y;

    /* A mole can be hit while rising, up or falling */
    if ((m->state == M_RISING || m->state == M_UP || m->state == M_FALLING) &&
        m->up > WH_HIT_MIN_UP) {
        m->state = M_HIT;
        m->timer = WH_HIT_FRAMES;
        m->bonk = WH_BONK_FRAMES;
        /* A gold mole is worth more and has its own sound and sparkle */
        if (m->gold) {
            score += WH_POINTS_GOLD;
            fx_burst(hx, hy - 24, COL_GOLD, 14);
            snd_play(SND_FANFARE);
        } else {
            score += 1;
            fx_burst(hx, hy - 24, COL_YELLOW, 14);
            snd_play(SND_HIT);
        }
    } else {
        snd_play(SND_MISS);
    }
}

/* Move every mole on by one frame */
static void update_moles(void)
{
    int i;
    Mole *m;

    /* Each hole in turn */
    for (i = 0; i < WH_HOLES; i++) {
        m = &moles[i];
        if (m->bonk > 0) {
            m->bonk--;
        }
        /* What happens next depends on what the mole is doing */
        switch (m->state) {
        case M_RISING:
            m->up += WH_RISE_SPEED;
            if (m->up >= WH_MOLE_H) {
                m->up = WH_MOLE_H;
                m->state = M_UP;
            }
            break;
        case M_UP:
            m->timer--;
            if (m->timer <= 0) {
                m->state = M_FALLING;
            }
            break;
        case M_FALLING:
            m->up -= WH_RISE_SPEED;
            if (m->up <= 0) {
                m->up = 0;
                m->state = M_EMPTY;
            }
            break;
        case M_HIT:
            if (m->timer > 0) {
                m->timer--;
            } else {
                /* Once the hit has been shown, the mole drops away quickly */
                m->up -= WH_RISE_SPEED * 2;
                if (m->up <= 0) {
                    m->up = 0;
                    m->state = M_EMPTY;
                }
            }
            break;
        default:
            break;
        }
    }
}

/* Draw a mole, clipped so that only the part above its hole shows */
static void draw_mole(const Mole *m, int hx, int hy)
{
    const Sprite *s;
    int top = hy - m->up;       /* the mole's top edge */
    char one[2];

    /* A hit mole has a dizzy picture */
    if (m->state == M_HIT) {
        s = &spr_mole_hit;
    } else {
        s = &spr_mole;
    }
    /* Anything drawn outside this box is not shown, so the mole seems to
     * come up out of the ground */
    gfx_clip(hx - WH_CELL_W / 2, hy - WH_MOLE_H - 6, hx + WH_CELL_W / 2, hy);
    if (m->gold) {
        /* A gold mole is the same picture with its brown swapped for gold */
        gfx_sprite_ex(s, hx - s->w * WH_SCALE / 2, top, WH_SCALE, 0, 'N',
                      COL_GOLD);
    } else {
        gfx_sprite(s, hx - s->w * WH_SCALE / 2, top, WH_SCALE, 0);
    }
    /* The sign with its letter */
    gfx_rect(hx - 8, top + WH_SIGN_Y, 16, 14, COL_WHITE);
    one[0] = m->letter;
    one[1] = 0;
    gfx_char(hx - 4, top + WH_SIGN_Y + 3, one[0], 1, COL_BLACK);
    gfx_noclip();
}

/* One frame of the game */
static int whack_step(void)
{
    int i;
    int hx;
    int hy;
    int cx;
    int cy;
    unsigned short frame_col;

    tick++;
    /* Move the frame one hole at a time, staying inside the 3 by 3 grid */
    if ((inp_rep & BTN_LEFT) && (cur % 3) > 0) {
        cur--;
    }
    if ((inp_rep & BTN_RIGHT) && (cur % 3) < 2) {
        cur++;
    }
    if ((inp_rep & BTN_UP) && cur >= 3) {
        cur -= 3;
    }
    if ((inp_rep & BTN_DOWN) && cur < 6) {
        cur += 3;
    }
    if (inp_pressed & BTN_A) {
        whack();
    }
    spawn_mole();
    update_moles();

    /* Time up: win with enough points, lose with fewer */
    frames_left--;
    if (frames_left <= 0) {
        game_score = score;
        if (score >= WH_GOAL) {
            return GAME_WIN;
        }
        return GAME_OVER;
    }

    /* Draw */
    gfx_clear(COL_GRASS);
    /* Draw the nine holes and their moles */
    for (i = 0; i < WH_HOLES; i++) {
        cx = (i % 3) * WH_CELL_W;
        cy = (i / 3) * WH_CELL_H;
        hx = cx + WH_CELL_W / 2;
        hy = cy + WH_HOLE_Y;
        /* The hole: a brown rim, a black inside, and the mole between */
        gfx_ellipse(hx, hy + 2, 38, 13, COL_BROWN);
        gfx_ellipse(hx, hy, 30, 9, COL_BLACK);
        if (moles[i].state != M_EMPTY) {
            draw_mole(&moles[i], hx, hy);
        }
        /* The front lip of the hole hides the mole's feet */
        gfx_ellipse(hx, hy + 4, 30, 5, COL_BROWN);
        if (moles[i].bonk > 0) {
            gfx_text_sh(hx - 40, hy - WH_MOLE_H - 14, "BONK!", 2, COL_YELLOW);
        }
    }
    fx_step();
    /* The selection frame flashes between yellow and white */
    cx = (cur % 3) * WH_CELL_W;
    cy = (cur / 3) * WH_CELL_H;
    if ((tick / 6) & 1) {
        frame_col = COL_YELLOW;
    } else {
        frame_col = COL_WHITE;
    }
    gfx_frame(cx + 3, cy + 3, WH_CELL_W - 6, WH_CELL_H - 6, 4, frame_col);

    ui_strip_begin();
    ui_strip_score(score);
    ui_strip_time(util_seconds(frames_left));
    return GAME_RUN;
}

/* Menu picture: one mole out of its hole */
static void whack_icon(int x, int y)
{
    Mole m;                     /* a mole made up just for the picture */

    gfx_rect(x, y, 96, 96, COL_GRASS);
    gfx_ellipse(x + 48, y + 82, 38, 13, COL_BROWN);
    gfx_ellipse(x + 48, y + 80, 30, 9, COL_BLACK);
    m.state = M_UP;
    m.up = WH_MOLE_H;
    m.gold = 0;
    m.letter = player_letter(0);
    m.bonk = 0;
    draw_mole(&m, x + 48, y + 80);
    gfx_ellipse(x + 48, y + 84, 30, 5, COL_BROWN);
}
