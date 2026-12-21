/* dig.h: Treasure. The name, help card and tunables of this game.
 * Tables are brace lists so that dig.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_DIG_H
#define GAMES_DIG_H

#include "game.h"

/* The game's record, defined in dig.c */
extern const Game game_dig;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_DIG        "TREASURE"
#define HELP_DIG_1      "DIG FOR CHESTS"
#define HELP_DIG_2      "HOT MEANS CLOSE"
#define HELP_DIG_3      "12 DIGS ONLY"

/* Tunables. The beach is a grid of boxes, DG_COLS across by DG_ROWS down. */
#define DG_COLS             6
#define DG_ROWS             5
#define DG_CELLS            (DG_COLS * DG_ROWS)
#define DG_CELL             36      /* a box's size in pixels */
#define DG_X0               12      /* top left corner of the grid */
#define DG_Y0               12
#define DG_CHESTS           4       /* chests buried */
#define DG_DIGS             12      /* digs allowed */
#define DG_POINTS_CHEST     25      /* score for each chest */
#define DG_POINTS_DIG       5       /* bonus for each dig left on a win */
#define DG_SAND             RGB565(240, 210, 120)
#define DG_HOLE             RGB565(120, 70, 20)
#define DG_FOUND_FRAMES     40      /* the pause after the last chest */
#define DG_END_FRAMES       60      /* the pause after the last dig */
/* The hint colours and words, from the hottest to the coldest */
#define DG_HINT_COLS { COL_ORANGE, COL_YELLOW, COL_CYAN }
#define DG_HINT_TEXT { "HOT!", "WARM", "COLD" }
#define DG_MSG_Y            196     /* where the hint word is written */

#endif
