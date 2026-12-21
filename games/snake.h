/* snake.h: the name, help card and tunables of the snake game.
 * Tables are brace lists so that snake.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_SNAKE_H
#define GAMES_SNAKE_H

#include "game.h"

/* The game's record, defined in snake.c */
extern const Game game_snake;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_SNAKE      "@ SNAKE"
#define HELP_SNAKE_1    "EAT @"
#define HELP_SNAKE_2    "IN ORDER"
#define HELP_SNAKE_3    "AVOID YOUR TAIL"

/* Tunables. The play area is a grid of square cells. */
#define SN_COLS             20      /* cells across */
#define SN_ROWS             18      /* cells down */
#define SN_CELL             12      /* a cell is 12 by 12 pixels */
#define SN_MAX              40      /* longest the snake can be */
#define SN_START_LEN        3       /* its length at the start */
#define SN_HEARTS           3       /* tail bumps allowed */
#define SN_MOVE_FRAMES      7       /* frames between steps at the start */
#define SN_MOVE_MIN         4       /* ...and the fewest, at top speed */
#define SN_SPEED_EVERY      4       /* letters eaten for each speed up */
#define SN_TURNS            2       /* turns remembered between steps */
#define SN_GOAL             12      /* letters to eat, rounded to whole names */
#define SN_POINTS           10      /* score for each letter */
#define SN_POINTS_HEART     10      /* bonus for each heart left on a win */
#define SN_BODY_COLS { COL_YELLOW, COL_ORANGE }     /* stripes of the body */
#define SN_FLOOR            RGB565(0, 26, 6)    /* very dark green */

#endif
