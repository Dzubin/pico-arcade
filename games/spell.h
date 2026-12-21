/* spell.h: the name, help card and tunables of the spelling game.
 * Tables are brace lists so that spell.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_SPELL_H
#define GAMES_SPELL_H

#include "game.h"

/* The game's record, defined in spell.c */
extern const Game game_spell;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_SPELL      "SPELL @"
#define HELP_SPELL_1    "SWAP LETTERS"
#define HELP_SPELL_2    "A PICK, A SWAP"
#define HELP_SPELL_3    "SPELL THE WORD"

/* Tunables */
#define SP_ROUNDS           4       /* words to spell */
#define SP_WORDS { "@", "STAR", "FUN", "@" }    /* @ is the name */
#define SP_MAX_LEN          6       /* longest word the tiles can hold */
#define SP_TILE_COLS { COL_TEAL, COL_BLUE, COL_GREEN, COL_PURPLE, \
                       COL_BROWN, COL_MAGENTA }
#define SP_TILE_H           60      /* height of a tile */
/* Tile width, gap and letter size: for up to SP_FEW letters, for one more,
 * for two more. Longer words get smaller tiles so that they still fit. */
typedef struct {
    int w;
    int gap;
    int scale;
} SpellTiles;

#define SP_FEW              4
#define SP_LAYOUTS          3
#define SP_LAYOUT { { 52, 8, 5 }, { 42, 5, 4 }, { 34, 5, 3 } }
#define SP_TILE_Y           96      /* the tiles' top edge */
#define SP_LIFT             12      /* how far a picked up tile is raised */
#define SP_LABEL_Y          12      /* the rows of the texts */
#define SP_WORD_Y           40
#define SP_BANNER_Y         158
#define SP_MOVES_Y          196
#define SP_CELEBRATE_FRAMES 50      /* how long the cheering lasts */
/* The score is the base minus a little for each swap, but not below the
 * minimum */
#define SP_SCORE_BASE       200
#define SP_SCORE_PER_MOVE   4
#define SP_SCORE_MIN        10

#endif
