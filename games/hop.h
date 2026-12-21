/* hop.h: Road Hop. The name, help card and tunables of this game.
 * Tables are brace lists so that hop.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_HOP_H
#define GAMES_HOP_H

#include "game.h"

/* The game's record, defined in hop.c */
extern const Game game_hop;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_HOP        "ROAD HOP"
#define HELP_HOP_1      "CROSS THE ROAD"
#define HELP_HOP_2      "D-PAD HOPS"
#define HELP_HOP_3      "DO IT 4 TIMES"

/* Tunables. The screen is a grid of HP_COLS by HP_ROWS squares; the runner
 * hops one square at a time. Row 0 is the top (the goal) and the last row
 * is the start. */
#define HP_CELL             24      /* a square's size in pixels */
#define HP_COLS             10
#define HP_ROWS             9
#define HP_LANES            6       /* the number of traffic lanes */
#define HP_LANE_ROWS { 1, 2, 3, 5, 6, 7 }   /* the row each lane is in */
#define HP_LANE_DIR { 1, -1, 1, -1, 1, -1 } /* 1 right, -1 left */
#define HP_LANE_SPEED { 2, 3, 1, 2, 3, 2 }  /* pixels a frame */
#define HP_LANE_W { 36, 48, 36, 60, 36, 48 }    /* car lengths */
#define HP_CAR_COLS { COL_YELLOW, COL_ORANGE, COL_CYAN, COL_MAGENTA, \
                      COL_WHITE, COL_LIME }
#define HP_CARS_PER_LANE    3
#define HP_SPAN             300     /* distance before a car wraps round */
#define HP_CAR_H            16      /* the height of a car */
#define HP_HEARTS           3
#define HP_ROAD             RGB565(30, 30, 50)
#define HP_GOAL             4       /* crossings needed to win */
#define HP_POINTS_CROSS     25      /* score for each crossing */
#define HP_POINTS_HEART     10      /* bonus for each heart left on a win */
#define HP_SHRINK           4       /* pixels forgiven on each side of a hit */

#endif
