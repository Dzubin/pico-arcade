/* bash.h: Button Bash. The name, help card and tunables of this game.
 * Tables are brace lists so that bash.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_BASH_H
#define GAMES_BASH_H

#include "game.h"

/* The game's record, defined in bash.c */
extern const Game game_bash;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_BASH       "BUTTON BASH"
#define HELP_BASH_1     "HIT THE BUTTON"
#define HELP_BASH_2     "SHOWN ON SCREEN"
#define HELP_BASH_3     "BEAT THE TIMER"

/* Tunables. The three tables below line up: entry n of each describes the
 * same target. The first four are the direction keys, drawn as a cross. */
#define BS_TARGETS          7       /* the number of different buttons asked for */
#define BS_BUTTONS { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, \
                     BTN_X }
#define BS_COLS { COL_BLUE, COL_PURPLE, COL_GREEN, COL_ORANGE, COL_MAGENTA, \
                  COL_CYAN, COL_PINK }
#define BS_LABELS { "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "X" }
#define BS_GOAL             20      /* right hits needed to win */
#define BS_HEARTS           3       /* misses allowed */
#define BS_TIME0            75      /* frames allowed for the first button */
#define BS_TIME_MIN         36      /* the shortest time ever allowed */
#define BS_TIME_STEP        2       /* time lost after each right hit */
#define BS_FEEDBACK         12      /* how long GREAT or OOPS is shown */
#define BS_POINTS           10      /* score for each hit */
#define BS_POINTS_HEART     10      /* bonus for each heart left on a win */
#define BS_CX               120     /* the centre of the big picture */
#define BS_CY               104
#define BS_R                56      /* its radius */

#endif
