/* invade.h: Invaders. The name, help card and tunables of this game.
 * Tables are brace lists so that invade.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_INVADE_H
#define GAMES_INVADE_H

#include "game.h"

/* The game's record, defined in invade.c */
extern const Game game_invade;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_INVADE     "INVADERS"
#define HELP_INVADE_1   "SHOOT ALL BUGS"
#define HELP_INVADE_2   "MOVE LEFT RIGHT"
#define HELP_INVADE_3   "A FIRES"

/* Tunables. The invaders form a block of IV_ROWS by IV_COLS cells. */
#define IV_COLS             8
#define IV_ROWS             3
#define IV_CELL_W           24      /* the space each invader has */
#define IV_CELL_H           20
#define IV_Y0               20      /* the block's starting top edge */
#define IV_STEP_X           4       /* pixels the block moves each step */
#define IV_STEP_DOWN        10      /* pixels it drops at an edge */
#define IV_STEP_BASE        2       /* frames between steps with few left... */
#define IV_STEP_DIV         3       /* ...plus one frame for each 3 alive */
#define IV_PLAYER_Y         184     /* the ship's top edge */
#define IV_PLAYER_SPEED     3
#define IV_SHOT_SPEED       6
#define IV_MAX_SHOTS        2       /* your shots in flight at once */
#define IV_MAX_BOMBS        3       /* bombs falling at once */
#define IV_BOMB_SPEED       3
#define IV_BOMB_PCT         3       /* chance each frame that a bomb drops */
#define IV_HEARTS           3
#define IV_INVINCIBLE       60      /* safe frames after a hit */
#define IV_POINTS           10      /* score for each invader */
#define IV_POINTS_HEART     20      /* bonus for each heart left on a win */
#define IV_ROW_COLS { COL_MAGENTA, COL_CYAN, COL_LIME }     /* by row */

#endif
