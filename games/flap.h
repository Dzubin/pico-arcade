/* flap.h: Flap Bird. The name, help card and tunables of this game.
 * Tables are brace lists so that flap.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_FLAP_H
#define GAMES_FLAP_H

#include "game.h"

/* The game's record, defined in flap.c */
extern const Game game_flap;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_FLAP       "FLAP BIRD"
#define HELP_FLAP_1     "A FLAPS WINGS"
#define HELP_FLAP_2     "FLY THRU GAPS"
#define HELP_FLAP_3     "PASS 15 PIPES"

/* Tunables. The bird's height and speed are in sixteenths of a pixel. */
#define FL_BIRD_X           60      /* the bird stays at this column */
#define FL_BIRD_R           9       /* its radius */
#define FL_GRAVITY          10      /* 1/16 pixel per frame, each frame */
#define FL_FLAP             140     /* upward speed given by a flap */
#define FL_MAXFALL          176     /* the fastest it can fall */
#define FL_PIPE_W           40      /* width of a pipe */
#define FL_GAP              80      /* height of the gap between the pipes */
#define FL_SPACING          130     /* pixels of travel between pipes */
#define FL_SPEED            3       /* how fast the world scrolls, pixels a frame */
#define FL_MAX_PIPES        4       /* pipe pairs on screen at once */
#define FL_GROUND_Y         202     /* the top of the ground */
#define FL_MARGIN           24      /* a gap keeps this far from the edges */
#define FL_GOAL             15      /* pipes to pass to win */
#define FL_HEARTS           3
#define FL_INVINCIBLE       60      /* safe frames after a bump */
#define FL_POINTS           10      /* score for each pipe passed */
#define FL_POINTS_HEART     10      /* bonus for each heart left on a win */

#endif
