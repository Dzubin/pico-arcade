/* match.h: the name, help card and tunables of the pairs game.
 * Tables are brace lists so that match.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_MATCH_H
#define GAMES_MATCH_H

#include "game.h"
#include "sprites.h"

/* The game's record, defined in match.c */
extern const Game game_match;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_MATCH      "@ MATCH"
#define HELP_MATCH_1    "FIND THE PAIRS"
#define HELP_MATCH_2    "D-PAD MOVES"
#define HELP_MATCH_3    "A TURNS CARDS"

/* Tunables. The cards lie in a grid of MT_COLS across by MT_ROWS down. */
#define MT_CARDS            16      /* the number of cards (8 pairs) */
#define MT_COLS             4
#define MT_ROWS             4
#define MT_W                52      /* a card's width and height in pixels */
#define MT_H                46
#define MT_STEP_X           56      /* distance from one card to the next */
#define MT_STEP_Y           52
#define MT_X0               10      /* top left corner of the first card */
#define MT_Y0               4
#define MT_LOOK_FRAMES      36      /* how long two turned cards stay shown */
#define MT_LETTER_COLS { COL_RED, COL_BLUE, COL_GREEN, COL_ORANGE, \
                         COL_PURPLE, COL_MAGENTA }
/* Pictures for the pairs that are not letters, used from the first on; there
 * are enough for a name with a single letter */
typedef struct {
    const Sprite *sprite;
    int scale;          /* how many times bigger than the sprite it is drawn */
} MatchPicture;

#define MT_PICTURE_COUNT    7
#define MT_PICTURES { \
    { &spr_star, 3 }, { &spr_heart, 3 }, { &spr_apple, 3 }, \
    { &spr_rocket, 2 }, { &spr_rock, 3 }, { &spr_flag, 2 }, \
    { &spr_bug, 2 } \
}
/* The score starts at the base and drops for each try (a try is two cards
 * turned), but never below the minimum */
#define MT_SCORE_BASE       130
#define MT_SCORE_PER_TRY    5
#define MT_SCORE_MIN        20

#endif
