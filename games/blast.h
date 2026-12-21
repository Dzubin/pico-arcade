/* blast.h: the name, help card and tunables of the rocket game.
 * Tables are brace lists so that blast.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_BLAST_H
#define GAMES_BLAST_H

#include "game.h"

/* The game's record, defined in blast.c */
extern const Game game_blast;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_BLAST      "@ BLAST"
#define HELP_BLAST_1    "SHOOT THE BUGS"
#define HELP_BLAST_2    "D-PAD FLIES"
#define HELP_BLAST_3    "HOLD A TO FIRE"

/* Tunables */
/* Side to side sway of a bug, in 16 steps (a table of a sine wave) */
#define BL_SWAY { 0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1 }
#define BL_MAX_BUGS         8       /* bugs on screen at once */
#define BL_MAX_SHOTS        6       /* shots in flight at once */
#define BL_MAX_FLOATERS     6       /* letters floating up at once */
#define BL_STARS            30      /* background stars */
#define BL_ROCKET_Y         180     /* where the rocket starts */
#define BL_ROCKET_W         24
#define BL_ROCKET_H         32
#define BL_ROCKET_SPEED     4       /* pixels a frame */
#define BL_ROCKET_MIN_Y     110     /* the highest it may fly */
#define BL_ROCKET_MAX_Y     182     /* the lowest */
#define BL_SCALE            2       /* sprites are drawn double size */
#define BL_FIRE_FRAMES      7       /* frames between shots with A held */
#define BL_SHOT_SPEED       8       /* pixels a frame */
#define BL_HEARTS           3
#define BL_SECONDS          45      /* length of the game */
#define BL_FIRST_SPAWN      20      /* frames before the first bug */
#define BL_SPAWN_MIN        24      /* frames between bugs: at least */
#define BL_SPAWN_MAX        40      /* ...and at most */
#define BL_RAMP             100     /* frames of play that shorten the wait by 1 */
#define BL_SPAWN_FLOOR      12      /* the wait is never shorter than this */
#define BL_SPEED_MIN        5       /* quarter pixels per frame */
#define BL_SPEED_MAX        10
#define BL_BUG_W            32      /* a bug's size on screen */
#define BL_BUG_H            24
#define BL_BUG_MARGIN       20      /* bugs start this far in from the sides */
#define BL_POINTS           10      /* score for a bug */
#define BL_POINTS_HEART     20      /* bonus for each heart left at the end */
#define BL_FLOAT_FRAMES     20      /* how long a floating letter lasts */
#define BL_INVINCIBLE       45      /* safe frames after a hit */

#endif
