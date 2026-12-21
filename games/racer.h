/* racer.h: Racer. The name, help card and tunables of this game.
 * Tables are brace lists so that racer.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_RACER_H
#define GAMES_RACER_H

#include "game.h"

/* The game's record, defined in racer.c */
extern const Game game_racer;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_RACER      "RACER"
#define HELP_RACER_1    "DODGE THE CARS"
#define HELP_RACER_2    "STEER WITH PAD"
#define HELP_RACER_3    "GRAB THE STARS"

/* Tunables. The road has three lanes side by side. */
#define RC_ROAD_X           36      /* left edge of the road */
#define RC_ROAD_W           168     /* its width */
#define RC_LANE_W           56      /* the width of one lane */
#define RC_CAR_W            28      /* a car's size */
#define RC_CAR_H            44
#define RC_PLAYER_Y         160     /* your car's top edge */
#define RC_MOVE             4       /* pixels a frame when steering */
#define RC_MAX_CARS         5       /* cars and stars on the road at once */
#define RC_SPEED_BASE       3       /* road speed at the start, pixels a frame */
#define RC_SPEED_MAX        6       /* ...and at the end */
#define RC_RAMP             300
#define RC_SPAWN_MIN        34      /* spacing of new arrivals: at least */
#define RC_SPAWN_MAX        70      /* ...and at most (before scaling by speed) */
#define RC_HEARTS           3
#define RC_INVINCIBLE       50      /* safe frames after a crash */
#define RC_SECONDS          40      /* length of the race */
#define RC_STAR_PCT         35      /* chance an arrival is a star, not a car */
#define RC_POINTS_STAR      5       /* score for a star */
#define RC_POINTS_HEART     10      /* bonus for each heart left on a win */
#define RC_ROAD             RGB565(30, 30, 50)
#define RC_CAR_COLS { COL_CYAN, COL_MAGENTA, COL_ORANGE, COL_LIME, COL_WHITE }

#endif
