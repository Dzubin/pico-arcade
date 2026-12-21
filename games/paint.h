/* paint.h: the name, help card and tunables of the paint pad.
 * Tables are brace lists so that paint.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_PAINT_H
#define GAMES_PAINT_H

#include "game.h"

/* The game's record, defined in paint.c */
extern const Game game_paint;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_PAINT      "@ PAINT"
#define HELP_PAINT_1    "A STAMPS"
#define HELP_PAINT_2    "B COLOR X SHAPE"
#define HELP_PAINT_3    "HOLD B = NEW"

/* Tunables. The picture is a grid of cells, each PT_CELL pixels square. */
#define PT_CW               120     /* cells across */
#define PT_CH               108     /* cells down */
#define PT_CELL             2       /* pixels in each cell's side */
#define PT_NCOL             13      /* colours in the palette */
#define PT_COLS { COL_WHITE, COL_RED, COL_ORANGE, COL_YELLOW, COL_LIME, \
                  COL_GREEN, COL_CYAN, COL_BLUE, COL_PURPLE, COL_MAGENTA, \
                  COL_PINK, COL_BROWN, COL_BLACK }
/* The stamps are a dot, each different letter of the name, then these two */
#define PT_NAME_DOT         "DOT"
#define PT_NAME_STAR        "STAR"
#define PT_NAME_HEART       "HEART"
#define PT_GLYPH_SCALE      2       /* a letter stamp: cells per font pixel */
#define PT_SPRITE_SCALE     2       /* a star or heart: cells per picture pixel */
#define PT_DOT_R            3       /* radius of the dot, in cells */
#define PT_TITLE_COLS { 1, 7, 5, 2, 8, 9 }    /* palette numbers */
#define PT_TITLE_STEP       20      /* cells between title letters */
#define PT_TITLE_Y          6       /* where the name is written on a new page */
#define PT_ACCEL_FRAMES     10      /* frames of holding for each speed up */
#define PT_SPEED_MAX        3       /* fastest the brush moves, cells a frame */
#define PT_HOLD_FRAMES      30      /* frames B is held to clear the page */
#define PT_BAR_X            60      /* the warning bar shown while holding B */
#define PT_BAR_Y            4
#define PT_BAR_W            120
#define PT_HINT_1           "A STAMP  X SHAPE"
#define PT_HINT_2           "B COLOR HOLD=NEW"

#endif
