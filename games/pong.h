/* pong.h: Ping Pong. The name, help card and tunables of this game.
 * Tables are brace lists so that pong.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_PONG_H
#define GAMES_PONG_H

#include "game.h"

/* The game's record, defined in pong.c */
extern const Game game_pong;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_PONG       "PING PONG"
#define HELP_PONG_1     "BEAT THE CPU"
#define HELP_PONG_2     "UP DOWN MOVES"
#define HELP_PONG_3     "FIRST TO 5"

/* Tunables */
#define PG_PAD_W            8       /* a bat's width and height */
#define PG_PAD_H            40
#define PG_PAD_X            10      /* the player's bat, left edge */
#define PG_CPU_X            222     /* the computer's bat, left edge */
#define PG_PAD_SPEED        4       /* pixels a frame, the player's bat */
#define PG_CPU_SPEED        3       /* the computer's bat is a bit slower */
#define PG_CPU_DEAD         6       /* the computer ignores smaller gaps */
#define PG_CPU_REACT_X      80      /* it starts to follow past this column */
#define PG_BALL             8       /* the ball is a square of this size */
#define PG_SPEED0           48      /* 1/16 pixel per frame */
#define PG_SPEED_STEP       5       /* speed gained on each hit of a rally */
#define PG_SPEED_MAX        96
#define PG_WIN_POINTS       5       /* points that win the match */
#define PG_SERVE_FRAMES     45      /* the pause before each serve */
#define PG_POINTS_WON       20      /* score for each point won... */
#define PG_POINTS_LOST      5       /* ...less this for each point lost */
#define PG_COURT            RGB565(0, 60, 40)

#endif
