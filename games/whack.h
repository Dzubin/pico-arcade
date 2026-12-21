/* whack.h: the name, help card and tunables of the mole game.
 * Tables are brace lists so that whack.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_WHACK_H
#define GAMES_WHACK_H

#include "game.h"

/* The game's record, defined in whack.c */
extern const Game game_whack;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_WHACK      "@ WHACK"
#define HELP_WHACK_1    "WHACK THE MOLES"
#define HELP_WHACK_2    "D-PAD MOVES"
#define HELP_WHACK_3    "A WHACKS"

/* Tunables. The holes are in a grid of 3 across and 3 down, and each hole
 * has a cell of WH_CELL_W by WH_CELL_H pixels. */
#define WH_HOLES            9       /* number of holes */
#define WH_CELL_W           80      /* width of a hole's cell */
#define WH_CELL_H           72      /* height of a hole's cell */
#define WH_HOLE_Y           58      /* the hole's row inside its cell */
#define WH_MOLE_H           42      /* how far a mole rises */
#define WH_SCALE            3       /* the mole picture is drawn triple size */
#define WH_SIGN_Y           26      /* the letter sign's row on the mole */
#define WH_RISE_SPEED       6       /* pixels a frame a mole rises or sinks */
#define WH_STAY_MIN         30      /* frames a mole stays up: at least */
#define WH_STAY_MAX         55      /* ...and at most */
#define WH_SPAWN_PCT        12      /* chance each frame a new mole may come */
#define WH_MAX_ACTIVE       3       /* most moles out at once */
#define WH_RAMP_FRAMES      270     /* frames for each extra mole allowed */
#define WH_GOLD_PCT         12      /* chance a mole is gold */
#define WH_POINTS_GOLD      3       /* a gold mole scores this much */
#define WH_HIT_MIN_UP       12      /* it must be this far out to be hit */
#define WH_HIT_FRAMES       8       /* how long a hit mole is shown */
#define WH_BONK_FRAMES      14      /* how long the BONK text stays */
#define WH_SECONDS          30      /* time allowed */
#define WH_GOAL             12      /* score needed to win */

#endif
