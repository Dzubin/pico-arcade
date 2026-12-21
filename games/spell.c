/* spell.c: the letters of a word are shuffled. Swap them about until the
 * word reads right. The first word is the name.
 * Author: Thomas Dzubin.
 *
 * The jumbled letters are kept in the plain C string "tiles". Picking two
 * tiles swaps two characters of that string, and the round is won when the
 * string equals the wanted word.
 */
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "spell.h"

static void spell_start(void);
static int spell_step(void);
static void spell_icon(int x, int y);

const Game game_spell = {
    NAME_SPELL, COL_YELLOW, { HELP_SPELL_1, HELP_SPELL_2, HELP_SPELL_3 },
    spell_start, spell_step, spell_icon
};

/* The words to make, the tile colours and the tile sizes for each word
 * length */
static const char *const words[SP_ROUNDS] = SP_WORDS;
static const unsigned short tile_cols[SP_MAX_LEN] = SP_TILE_COLS;
static const SpellTiles layouts[SP_LAYOUTS] = SP_LAYOUT;

/* The jumbled letters, then the tile under the frame and the one picked up
 * (-1 for none) */
static char tiles[SP_MAX_LEN + 1];
static char wanted[PLAYER_TEXT_MAX];    /* the word of this round */
static const SpellTiles *size;          /* the tile layout in use */
static int n;                           /* letters in the word */
static int round_no;
static int cursor;                      /* the tile under the frame */
static int picked;                      /* the tile picked up, or -1 */
static int moves;                       /* swaps made in the whole game */
static int celebrate;                   /* frames of cheering left */
static int tick;

/* Mix the letters until they no longer spell the word */
static void shuffle(void)
{
    int i;
    int j;
    char t;
    int same;

    /* Keep shuffling while the result is still the answer */
    do {
        /* Swap each tile with a random one at or before it */
        for (i = n - 1; i > 0; i--) {
            j = rnd(i + 1);
            t = tiles[i];
            tiles[i] = tiles[j];
            tiles[j] = t;
        }
        same = (strcmp(tiles, wanted) == 0);
        /* a word of one repeated letter cannot be mixed up, so give up
         * trying in that case (strspn counts leading characters that are
         * all found in the given set) */
    } while (same && strspn(wanted, tiles + n - 1) != (size_t)n);
}

/* Set up one word, with tiles sized to fit its length */
static void begin_round(void)
{
    int extra;                  /* how many letters beyond the usual few */

    player_text(wanted, words[round_no]);
    n = (int)strlen(wanted);
    /* Longer words use the next smaller tile layout */
    extra = 0;
    if (n > SP_FEW) {
        extra = n - SP_FEW;
    }
    size = &layouts[extra];
    strcpy(tiles, wanted);
    shuffle();
    cursor = 0;
    picked = -1;
    celebrate = 0;
}

/* Set up a fresh game: the first word */
static void spell_start(void)
{
    round_no = 0;
    moves = 0;
    tick = 0;
    begin_round();
}

/* The left edge of tile i: the row of tiles is centred on the screen */
static int tile_x(int i)
{
    int total = n * size->w + (n - 1) * size->gap;

    return (PLAY_W - total) / 2 + i * (size->w + size->gap);
}

/* One frame of the game */
static int spell_step(void)
{
    int i;
    int y;
    char buf[32];
    unsigned short tile_face;   /* the lighter colour of a tile */
    unsigned short frame_col;
    unsigned short banner_col;

    tick++;
    /* While celebrating nothing can be pressed; then on to the next word */
    if (celebrate > 0) {
        celebrate--;
        if (celebrate == 0) {
            /* After the last word the score is higher the fewer swaps it
             * took */
            round_no++;
            if (round_no >= SP_ROUNDS) {
                game_score = util_clamp(SP_SCORE_BASE - moves * SP_SCORE_PER_MOVE,
                                        SP_SCORE_MIN, SP_SCORE_BASE);
                return GAME_WIN;
            }
            begin_round();
        }
    } else {
        /* Left and Right move the frame */
        if ((inp_rep & BTN_LEFT) && cursor > 0) {
            cursor--;
            snd_play(SND_BLIP);
        }
        if ((inp_rep & BTN_RIGHT) && cursor < n - 1) {
            cursor++;
            snd_play(SND_BLIP);
        }
        /* A picks a tile up, puts it back, or swaps it with another */
        if (inp_pressed & BTN_A) {
            if (picked < 0) {
                picked = cursor;
                snd_play(SND_FLIP);
            } else if (picked == cursor) {
                picked = -1;
                snd_play(SND_BLIP);
            } else {
                /* Swap the two tiles and see whether the word is now right */
                char t = tiles[picked];

                tiles[picked] = tiles[cursor];
                tiles[cursor] = t;
                picked = -1;
                moves++;
                snd_play(SND_STAMP);
                /* Spelled correctly: celebrate with a burst from every tile */
                if (strcmp(tiles, wanted) == 0) {
                    celebrate = SP_CELEBRATE_FRAMES;
                    snd_play(SND_FANFARE);
                    for (i = 0; i < n; i++) {
                        fx_burst(tile_x(i) + size->w / 2, SP_TILE_Y + 30,
                                 tile_cols[i], 8);
                    }
                }
            }
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    gfx_text_c_sh(SP_LABEL_Y, "MAKE THE WORD", 2, COL_CYAN);
    gfx_text_c_sh(SP_WORD_Y, wanted, 4, COL_YELLOW);
    /* Draw the tiles: the picked one is raised and they bounce on success */
    for (i = 0; i < n; i++) {
        y = SP_TILE_Y;
        if (i == picked) {
            y -= SP_LIFT;
        }
        /* While cheering, every other tile hops up 6 pixels, and the pattern
         * swaps over every 3 frames */
        if (celebrate > 0) {
            if (((tick / 3) + i) & 1) {
                y -= 6;
            }
        }
        /* The picked tile is drawn with a white face */
        if (i == picked) {
            tile_face = COL_WHITE;
        } else {
            tile_face = tile_cols[i];
        }
        ui_tile(tile_x(i), y, size->w, SP_TILE_H, tile_cols[i],
                tile_face, tiles[i], size->scale, COL_WHITE);
        /* The flashing frame shows which tile is under the cursor */
        if (celebrate == 0 && i == cursor) {
            if ((tick / 6) & 1) {
                frame_col = COL_YELLOW;
            } else {
                frame_col = COL_WHITE;
            }
            gfx_frame(tile_x(i) - 4, y - 4, size->w + 8, SP_TILE_H + 8, 4,
                      frame_col);
        }
    }
    fx_step();
    sprintf(buf, "MOVES %d", moves);
    gfx_text_c_sh(SP_MOVES_Y, buf, 2, COL_WHITE);
    /* The cheer, with the name, flashing between green and white */
    if (celebrate > 0) {
        player_text(buf, "@!");
        if ((tick / 4) & 1) {
            banner_col = COL_LIME;
        } else {
            banner_col = COL_WHITE;
        }
        gfx_text_c_sh(SP_BANNER_Y, buf, ui_wide_scale(buf, 4), banner_col);
    }

    ui_strip_begin();
    sprintf(buf, "WORD %d/%d", round_no + 1, SP_ROUNDS);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    ui_strip_text(PLAY_W - 6 - gfx_text_w("A PICK", 2), "A PICK", COL_CYAN);
    return GAME_RUN;
}

/* Menu picture: four letters and a swap sign */
static void spell_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, COL_NAVY);
    /* Four tiles, every other one a little lower */
    for (i = 0; i < 4; i++) {
        ui_tile(x + 1 + i * 24, y + 28 + (i & 1) * 8, 22, 28, tile_cols[i],
                tile_cols[i], player_letter(i), 2, COL_WHITE);
    }
    gfx_text(x + 20, y + 70, "<=>", 3, COL_WHITE);
}
