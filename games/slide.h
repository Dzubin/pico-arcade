/* slide.h: Slide Puzzle. The name, help card and tunables of this game.
 * Tables are brace lists so that slide.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_SLIDE_H
#define GAMES_SLIDE_H

#include "game.h"

/* The game's record, defined in slide.c */
extern const Game game_slide;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_SLIDE      "SLIDE PUZZLE"
#define HELP_SLIDE_1    "SLIDE THE TILES"
#define HELP_SLIDE_2    "NUMBER ORDER"
#define HELP_SLIDE_3    "D-PAD SLIDES"

/* Tunables. The box is SL_N by SL_N cells; one cell is left empty. */
#define SL_N                3
#define SL_CELLS            (SL_N * SL_N)
#define SL_TILE             64      /* a tile's size in pixels */
#define SL_PITCH            68      /* distance from one tile to the next */
#define SL_X0               18      /* top left corner of the box */
#define SL_Y0               6
#define SL_SHUFFLE          30      /* slides made to mix up a new puzzle */
#define SL_WIN_FRAMES       60      /* how long the solved puzzle is shown */
/* The score starts at the base, loses a few points for each move, and never
 * drops below the minimum */
#define SL_SCORE_BASE       250
#define SL_PER_MOVE         3
#define SL_SCORE_MIN        20
#define SL_ICON_ORDER { 3, 1, 2, 4, 6, 5, 7, 8 }    /* the menu picture */
#define SL_TILE_COLS { COL_TEAL, COL_ORANGE, COL_GREEN, COL_BLUE, \
                       COL_PURPLE, COL_MAGENTA, COL_BROWN, COL_NAVY }

#endif
