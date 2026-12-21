/* catch.c: the runner carries a basket. Catch the stars, the apples and the
 * letters of the name in order. Dodge the falling rocks.
 * Author: Thomas Dzubin.
 *
 * Things fall from the top of the screen. Each one lives in a slot of the
 * "items" array; the "on" field says whether the slot is in use. Every
 * frame each live item moves down, and if it overlaps the basket it is
 * caught (and does whatever its kind does), or if it reaches the ground it
 * is simply forgotten.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "catch.h"

static void catch_start(void);
static int catch_step(void);
static void catch_icon(int x, int y);

const Game game_catch = {
    NAME_CATCH, COL_TEAL, { HELP_CATCH_1, HELP_CATCH_2, HELP_CATCH_3 },
    catch_start, catch_step, catch_icon
};

/* The kinds of thing that fall */
enum {
    I_STAR,
    I_APPLE,
    I_ROCK,
    I_LETTER
};

/* One falling thing */
typedef struct {
    int on;             /* 1 while this slot holds a live item */
    int kind;           /* one of the I_ values above */
    int x;              /* left edge */
    int y;              /* top edge */
    int speed;          /* pixels moved down each frame */
    char letter;        /* for a letter: which one */
} Item;


static Item items[CA_MAX_ITEMS];
static int px;                  /* the runner's middle column */
static int next;                /* which letter of the name is wanted next */
static int score;
static int hearts;
static int frames_left;
static int spawn_timer;         /* frames until the next drop */
static int walk;                /* steps taken, for the leg animation */
static int tick;

/* Set up a fresh game */
static void catch_start(void)
{
    int i;

    for (i = 0; i < CA_MAX_ITEMS; i++) {
        items[i].on = 0;
    }
    px = PLAY_W / 2;
    next = 0;
    score = 0;
    hearts = CA_HEARTS;
    frames_left = CA_SECONDS * FPS;
    spawn_timer = CA_FIRST_SPAWN;
    walk = 0;
    tick = 0;
}

/* Drop something new from the top, if there is room for it */
static void spawn(void)
{
    int i;
    int r;
    Item *it = 0;               /* the slot we will use; 0 means none found */

    /* Find an unused slot */
    for (i = 0; i < CA_MAX_ITEMS; i++) {
        if (!items[i].on) {
            it = &items[i];
            break;
        }
    }
    if (it == 0) {
        return;                 /* all slots busy: skip this drop */
    }
    r = rnd(100);
    /* Pick what it is by percentage: a star, an apple, a rock or a letter.
     * The ranges are stacked: 0 to 21 star, then the next 25 apple, and so
     * on, so r falls in one of them. */
    if (r < CA_PCT_STAR) {
        it->kind = I_STAR;
    } else if (r < CA_PCT_STAR + CA_PCT_APPLE) {
        it->kind = I_APPLE;
    } else if (r < CA_PCT_STAR + CA_PCT_APPLE + CA_PCT_ROCK) {
        it->kind = I_ROCK;
    } else {
        it->kind = I_LETTER;
        /* Mostly the letter that is needed next, sometimes any letter */
        if (rnd(100) < CA_NEEDED_PCT) {
            it->letter = player_letter(next);
        } else {
            it->letter = player_letter(rnd(player_length()));
        }
    }
    /* Start it just above the screen in a random column */
    it->on = 1;
    it->x = rnd(PLAY_W - CA_ITEM_W);
    it->y = -CA_ITEM_H;
    it->speed = rnd_range(CA_SPEED_MIN, CA_SPEED_MAX);
}

/* Draw one falling thing according to its kind */
static void draw_item(const Item *it)
{
    /* A different picture for each kind */
    switch (it->kind) {
    case I_STAR:
        gfx_sprite(&spr_star, it->x, it->y, CA_ITEM_SCALE, 0);
        break;
    case I_APPLE:
        gfx_sprite(&spr_apple, it->x, it->y, CA_ITEM_SCALE, 0);
        break;
    case I_ROCK:
        gfx_sprite(&spr_rock, it->x, it->y + 2, CA_ITEM_SCALE, 0);
        break;
    default:
        /* A letter: a coloured tile with the letter on it */
        ui_tile(it->x - 2, it->y - 2, CA_ITEM_W + 4, CA_ITEM_H + 4,
                COL_MAGENTA, COL_WHITE, it->letter, 2, COL_WHITE);
        break;
    }
}

/* One frame of the game */
static int catch_step(void)
{
    int i;
    Item *it;
    int bx0;                    /* left edge of the basket */
    int by0;                    /* top edge of the basket */
    int ground;

    tick++;
    /* Left and Right move the runner; walk counts steps for the animation */
    if (inp_held & BTN_LEFT) {
        px -= CA_SPEED;
        walk++;
    }
    if (inp_held & BTN_RIGHT) {
        px += CA_SPEED;
        walk++;
    }
    px = util_clamp(px, CA_BASKET_W / 2, PLAY_W - CA_BASKET_W / 2);

    spawn_timer--;
    /* Time to drop something else; things come faster as the game goes on */
    if (spawn_timer <= 0) {
        spawn();
        spawn_timer = rnd_range(CA_SPAWN_MIN, CA_SPAWN_MAX) -
                      (CA_SECONDS * FPS - frames_left) / CA_RAMP;
        if (spawn_timer < CA_SPAWN_FLOOR) {
            spawn_timer = CA_SPAWN_FLOOR;
        }
    }

    ground = CA_GROUND_Y;
    bx0 = px - CA_BASKET_W / 2;
    by0 = CA_BASKET_Y;
    /* Move everything down and see what lands in the basket */
    for (i = 0; i < CA_MAX_ITEMS; i++) {
        it = &items[i];
        if (!it->on) {
            continue;           /* an empty slot: nothing to do */
        }
        it->y += it->speed;
        /* Overlapping the top of the basket counts as caught */
        if (it->x < bx0 + CA_BASKET_W && it->x + CA_ITEM_W > bx0 &&
            it->y + CA_ITEM_H > by0 && it->y < by0 + CA_BASKET_CATCH_H) {
            it->on = 0;
            /* What happens depends on what was caught */
            switch (it->kind) {
            case I_STAR:
                score += CA_POINTS_STAR;
                snd_play(SND_GOOD);
                fx_burst(it->x + 12, by0, COL_YELLOW, 8);
                break;
            case I_APPLE:
                score += CA_POINTS_APPLE;
                snd_play(SND_GOOD);
                fx_burst(it->x + 12, by0, COL_RED, 8);
                break;
            case I_ROCK:
                hearts--;
                snd_play(SND_OUCH);
                fx_burst(it->x + 12, by0, COL_ORANGE, 12);
                break;
            default:
                /* Only the next letter of the name counts towards spelling
                 * it */
                if (it->letter == player_letter(next)) {
                    next++;
                    score += CA_POINTS_LETTER;
                    /* The whole name collected: a bonus, and start it again */
                    if (next >= player_length()) {
                        next = 0;
                        score += CA_POINTS_WORD;
                        snd_play(SND_FANFARE);
                    } else {
                        snd_play(SND_LETTER);
                    }
                    fx_burst(it->x + 12, by0, COL_MAGENTA, 12);
                } else {
                    /* The wrong letter is worth one point, nothing more */
                    score += 1;
                    snd_play(SND_BLIP);
                }
                break;
            }
        } else if (it->y > ground) {
            /* Missed: it has reached the ground */
            it->on = 0;
        }
    }

    /* Out of hearts loses; lasting until the clock runs out wins */
    if (hearts <= 0) {
        game_score = score;
        return GAME_OVER;
    }
    frames_left--;
    if (frames_left <= 0) {
        game_score = score + hearts * CA_POINTS_HEART;
        return GAME_WIN;
    }

    /* Draw */
    gfx_clear(COL_SKY);
    ui_cloud(30, 60);
    ui_cloud(150, 90);
    gfx_rect(0, ground, PLAY_W, PLAY_H - ground, COL_GREEN);
    gfx_rect(0, ground, PLAY_W, 4, COL_LIME);
    /* Draw whatever is still falling */
    for (i = 0; i < CA_MAX_ITEMS; i++) {
        if (items[i].on) {
            draw_item(&items[i]);
        }
    }
    /* The runner swaps legs every 4 steps ((walk / 4) & 1 is 0, 1, 0, 1...) */
    gfx_sprite(player_sprite((walk / 4) & 1), px - 16,
               ground - 28, 2, 0);
    gfx_sprite(&spr_basket, px - CA_BASKET_W / 2, CA_BASKET_Y, 3, 0);
    fx_step();
    ui_name_boxes(4, 2, next, tick);

    ui_strip_begin();
    ui_strip_points(score);
    i = ui_strip_time(util_seconds(frames_left));
    ui_strip_hearts(hearts, i - 6);
    return GAME_RUN;
}

/* Menu picture: the runner with a basket, catching a star and an apple */
static void catch_icon(int x, int y)
{
    gfx_rect(x, y, 96, 96, COL_SKY);
    gfx_rect(x, y + 80, 96, 16, COL_GREEN);
    gfx_sprite(&spr_star, x + 12, y + 8, 2, 0);
    gfx_sprite(&spr_apple, x + 62, y + 22, 2, 0);
    gfx_sprite(player_sprite(0), x + 30, y + 48, 2, 0);
    gfx_sprite(&spr_basket, x + 24, y + 36, 3, 0);
}
