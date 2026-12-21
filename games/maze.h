/* maze.h: the name, help card and tunables of the maze game.
 * Tables are brace lists so that maze.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_MAZE_H
#define GAMES_MAZE_H

#include "game.h"

/* The game's record, defined in maze.c */
extern const Game game_maze;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_MAZE       "@ MAZE"
#define HELP_MAZE_1     "FIND THE FLAG"
#define HELP_MAZE_2     "D-PAD WALKS"
#define HELP_MAZE_3     "GET THE STARS"

/* Tunables */
#define MZ_ROUNDS           3       /* mazes to solve to win */
/* cols, rows and cell size for each round (each round's maze is bigger) */
#define MZ_SIZES { { 6, 5, 36 }, { 9, 8, 24 }, { 12, 10, 18 } }
#define MZ_MAX_CELLS        120     /* room for the biggest maze (12 by 10) */
/* Passages are stored as bits, set when the way out of the cell is open.
 * One byte per cell can then hold any mix of the four sides. */
#define MZ_OPEN_N           1
#define MZ_OPEN_E           2
#define MZ_OPEN_S           4
#define MZ_OPEN_W           8
#define MZ_STARS_PER_ROUND  3       /* stars hidden in each maze */
#define MZ_WALL             3       /* wall thickness in pixels */
#define MZ_WALL_COL         COL_BLUE
/* The floor is light, so the stars and the flag are strong dark colours */
#define MZ_FLOOR_COL        COL_CREAM
#define MZ_STAR_COL         COL_MAGENTA
#define MZ_FLAG_COL         COL_RED
#define MZ_PAUSE_FRAMES     45      /* the GREAT! pause after each maze */
#define MZ_BANNER_Y         80      /* where GREAT! is written */
#define MZ_POINTS_STAR      10      /* score for each star */
#define MZ_POINTS_ROUND     30      /* score for each maze finished */

#endif
