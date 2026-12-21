/* tictac.h: Tic Tac Toe. The name, help card and tunables of this game.
 * Tables are brace lists so that tictac.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_TICTAC_H
#define GAMES_TICTAC_H

#include "game.h"

/* The game's record, defined in tictac.c */
extern const Game game_tictac;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_TICTAC     "TIC TAC TOE"
#define HELP_TICTAC_1   "GET 3 IN A ROW"
#define HELP_TICTAC_2   "D-PAD, A PLACES"
#define HELP_TICTAC_3   "WIN 2 ROUNDS"

/* Tunables. The cells are numbered 0 to 8, row by row:
 *   0 1 2
 *   3 4 5
 *   6 7 8
 */
#define TT_CELL             64      /* the size of a cell in pixels */
#define TT_X0               24      /* top left corner of the board */
#define TT_Y0               8
#define TT_ROUNDS_TO_WIN    2       /* rounds to win to take the match */
#define TT_MISTAKE_PCT      30      /* chance the computer plays a random cell */
#define TT_BANNER_FRAMES    60      /* how long the round result is shown */
#define TT_THINK_FRAMES     20      /* the computer's pause before a move */
#define TT_POINTS_WIN       50      /* score for each round won */
#define TT_POINTS_DRAW      10      /* score for each round drawn */
/* The cells in the order the computer likes them: the middle, the corners,
 * then the sides */
#define TT_PREFER { 4, 0, 2, 6, 8, 1, 3, 5, 7 }
/* The eight lines that win: three rows, three columns, two diagonals */
#define TT_LINES { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, \
                   { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } }

#endif
