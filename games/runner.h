/* runner.h: the name, help card and tunables of the running game.
 * Tables are brace lists so that runner.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_RUNNER_H
#define GAMES_RUNNER_H

#include "game.h"

/* The game's record, defined in runner.c */
extern const Game game_runner;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_RUNNER     "@ RUNS"
#define HELP_RUN_1      "@ RUNS"
#define HELP_RUN_2      "A JUMPS"
#define HELP_RUN_3      "GET THE STARS"

/* Tunables. Distances are pixels; the track length is in "distance units"
 * that grow by the running speed every frame. */
#define RUN_GROUND_Y        170     /* the row the runner's feet stand on */
#define RUN_KID_H          32       /* the runner's height (16 rows, scale 2) */
#define RUN_KID_X          40       /* the runner stays at this column */
#define RUN_SCALE           2       /* sprites are drawn double size */
#define RUN_MAX_OBS         4       /* obstacles on the track at once */
#define RUN_MAX_STARS       6       /* stars in the air at once */
#define RUN_STAR_PCT        70      /* chance an obstacle brings a star */
#define RUN_STAR_HIGH       90      /* heights above the ground of the stars */
#define RUN_STAR_LOW        50
#define RUN_FIRST_GAP       120     /* distance before the first obstacle */
#define RUN_GAP_MIN         170     /* distance between obstacles: at least */
#define RUN_GAP_VAR         120     /* ...plus up to this much more */
#define RUN_SPEED0          3       /* starting speed, pixels a frame */
#define RUN_SPEED_STEP      1400    /* distance after which it speeds up */
#define RUN_SPEED_MAX       5
#define RUN_JUMP_V4         36      /* quarter pixels per frame */
#define RUN_GRAVITY4        3       /* pull down, quarter pixels per frame */
#define RUN_HEARTS          3       /* stumbles allowed */
#define RUN_INVINCIBLE      60      /* frames of safety after a stumble */
#define RUN_BOX_X           8       /* the runner's hit box inside its picture */
#define RUN_BOX_Y           4
#define RUN_BOX_W           16
#define RUN_BOX_H           26
#define RUN_GOAL_DIST       4200    /* distance to run to win */
#define RUN_POINTS_STAR     10      /* score for a star */
#define RUN_POINTS_HEART    20      /* bonus for each heart left on a win */
#define RUN_BAR_X           24      /* the progress bar along the top */
#define RUN_BAR_Y           8
#define RUN_BAR_W           180

#endif
