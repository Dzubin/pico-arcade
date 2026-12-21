/* fish.h: Big Fish. The name, help card and tunables of this game.
 * Tables are brace lists so that fish.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_FISH_H
#define GAMES_FISH_H

#include "game.h"

/* The game's record, defined in fish.c */
extern const Game game_fish;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_FISH       "BIG FISH"
#define HELP_FISH_1     "EAT SMALL FISH"
#define HELP_FISH_2     "AVOID BIG ONES"
#define HELP_FISH_3     "GROW BIG"

/* Tunables. Sizes are radii in pixels. */
#define FS_MAX              8       /* other fish in the sea at once */
#define FS_START_R          8       /* your size at the start */
#define FS_GROW             3       /* pixels of radius gained per level */
#define FS_EAT_PER_LEVEL    3       /* fish to eat for each level */
#define FS_WIN_LEVEL        5       /* the level that wins */
#define FS_SPEED            3       /* how fast you swim, pixels a frame */
#define FS_HEARTS           3
#define FS_INVINCIBLE       60      /* safe frames after a bite */
#define FS_SPAWN_MIN        18      /* frames between new fish: at least */
#define FS_SPAWN_MAX        36      /* ...and at most */
#define FS_NSIZES           8       /* the number of sizes of other fish */
#define FS_SIZES { 4, 6, 9, 12, 16, 22, 28, 34 }
/* A colour for each of the sizes above */
#define FS_COLS { COL_LIME, COL_YELLOW, COL_ORANGE, COL_PINK, COL_MAGENTA, \
                  COL_WHITE, COL_GOLD, COL_PEACH }
#define FS_SMALL_PCT        65      /* chance a new fish is smaller than you */
#define FS_FISH_SPEED_MIN   1       /* pixels a frame */
#define FS_FISH_SPEED_MAX   3
#define FS_POINTS           10      /* score for each fish eaten */
#define FS_POINTS_HEART     10      /* bonus for each heart left on a win */
#define FS_SEA              RGB565(0, 70, 150)

#endif
