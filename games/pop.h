/* pop.h: the name, help card and tunables of the balloon game.
 * Tables are brace lists so that pop.c declares its own arrays.
 * Author: Thomas Dzubin.
 *
 * Every game has a header like this one. It holds the words shown on the
 * menu and help card, and the numbers that set how the game plays, so a
 * game can be made easier or harder here without touching pop.c.
 */
#ifndef GAMES_POP_H
#define GAMES_POP_H

#include "game.h"

/* The game's record, defined in pop.c. arcade.h lists it in the menu. */
extern const Game game_pop;

/* Menu name and help card: three lines of 15 characters or fewer. An @ is
 * replaced by the chosen name when the text is shown. */
#define NAME_POP        "POP @"
#define HELP_POP_1      "POP @"
#define HELP_POP_2      "IN ORDER"
#define HELP_POP_3      "A POPS BALLOON"

/* Tunables */
#define POP_FILLER          "BCDFGHKMNOPRST"    /* letters for spare balloons */
#define POP_FILLER_PCT      25      /* chance a new balloon is a spare one */
#define POP_BALLOONS        6       /* balloons on screen at once */
#define POP_MARGIN          24      /* keep new balloons this far from the sides */
#define POP_R               19      /* balloon radius, for hit testing */
#define POP_AIM             6       /* extra reach of the crosshair, in pixels */
#define POP_AIM_RING        13      /* radius of the crosshair circle */
#define POP_RESPAWN_SPREAD  100     /* how far below the screen a new one starts */
#define POP_SPEED_MIN       3       /* quarter pixels per frame */
#define POP_SPEED_MAX       7
#define POP_WOBBLE          12      /* frames a balloon shakes after a wrong pop */
#define POP_CURSOR_SPEED    4       /* pixels a frame the crosshair moves */
#define POP_SECONDS         60      /* time allowed */
#define POP_WORDS_GOAL      3       /* names to spell to win */
#define POP_WORDS_GOAL_LONG 2       /* for a long name */
#define POP_POINTS_LETTER   10      /* score for a right letter */
#define POP_POINTS_WORD     50      /* bonus for finishing the name */
#define POP_POINTS_SECOND   2       /* bonus for each second left on a win */
#define POP_BANNER_FRAMES   40      /* how long the name shout stays up */
#define POP_NCOLS           5
#define POP_COLS { COL_YELLOW, COL_LIME, COL_CYAN, COL_PINK, COL_ORANGE }
/* Sideways offsets, one per step of the sway as a balloon rises. They rise
 * and fall like a wave, so the balloon swings gently left and right. */
#define POP_SWAY { 0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1 }
#define POP_NCLOUDS         4
#define POP_CLOUDS { { 10, 80 }, { 150, 100 }, { 70, 160 }, { 180, 170 } }

#endif
