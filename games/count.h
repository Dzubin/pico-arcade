/* count.h: Star Count. The name, help card and tunables of this game.
 * Tables are brace lists so that count.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_COUNT_H
#define GAMES_COUNT_H

#include "game.h"

/* The game's record, defined in count.c */
extern const Game game_count;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_COUNT      "STAR COUNT"
#define HELP_COUNT_1    "COUNT THE STARS"
#define HELP_COUNT_2    "PICK THE NUMBER"
#define HELP_COUNT_3    "A CONFIRMS"

/* Tunables. The stars sit in a grid of CN_COLS across by CN_ROWS down. */
#define CN_ROUNDS           8       /* questions asked */
#define CN_GOAL             6       /* right answers needed to win */
#define CN_COLS             5
#define CN_ROWS             3
#define CN_CELLS            (CN_COLS * CN_ROWS)
#define CN_CELL_W           48      /* the space for each star */
#define CN_CELL_H           46
#define CN_Y0               6       /* the grid's top edge */
#define CN_CHOICE_Y         166     /* the row of answer boxes */
#define CN_REVEAL_FRAMES    50      /* how long the right answer is shown */
#define CN_POINTS           10      /* score for each right answer */
#define CN_MIN_STARS        2       /* the fewest stars in a round */
#define CN_MAX_FIRST        6       /* the most stars in the first round... */
#define CN_MAX_LAST         12      /* ...rising to this in the last round */

#endif
