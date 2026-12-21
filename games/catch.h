/* catch.h: the name, help card and tunables of the catching game.
 * Tables are brace lists so that catch.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_CATCH_H
#define GAMES_CATCH_H

#include "game.h"

/* The game's record, defined in catch.c */
extern const Game game_catch;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_CATCH      "@ CATCH"
#define HELP_CATCH_1    "CATCH STARS"
#define HELP_CATCH_2    "AVOID THE ROCKS"
#define HELP_CATCH_3    "GET @"

/* Tunables */
#define CA_MAX_ITEMS        8       /* things falling at once */
#define CA_HEARTS           3       /* rocks that may hit the basket */
#define CA_SECONDS          45      /* length of the game */
#define CA_FIRST_SPAWN      20      /* frames before the first thing drops */
#define CA_SPAWN_MIN        22      /* frames between drops: at least */
#define CA_SPAWN_MAX        36      /* ...and at most */
#define CA_RAMP             90      /* frames of play that shorten the wait by 1 */
#define CA_SPAWN_FLOOR      12      /* the wait is never shorter than this */
#define CA_PCT_STAR         22      /* chance a drop is a star (percent) */
#define CA_PCT_APPLE        25      /* ...an apple */
#define CA_PCT_ROCK         23      /* ...a rock; the rest are letters */
#define CA_NEEDED_PCT       60      /* chance a letter is the one needed next */
#define CA_ITEM_W           24      /* size of a falling thing */
#define CA_ITEM_H           24
#define CA_ITEM_SCALE       2       /* its picture is drawn double size */
#define CA_SPEED_MIN        3       /* fall speed, pixels a frame: slowest */
#define CA_SPEED_MAX        5       /* ...and fastest */
#define CA_SPEED            5       /* how fast the runner walks */
#define CA_BASKET_W         48      /* the basket's width */
#define CA_BASKET_Y         154     /* the basket's top edge */
#define CA_BASKET_CATCH_H   14      /* depth of the part that catches */
#define CA_GROUND_Y         196     /* things that fall past this are missed */
#define CA_POINTS_STAR      2       /* score for a star */
#define CA_POINTS_APPLE     1       /* ...an apple */
#define CA_POINTS_LETTER    5       /* ...the right letter */
#define CA_POINTS_WORD      20      /* ...a whole name spelled */
#define CA_POINTS_HEART     10      /* bonus for each heart left at the end */

#endif
