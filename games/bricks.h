/* bricks.h: the name, help card and tunables of the brick game.
 * Tables are brace lists so that bricks.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_BRICKS_H
#define GAMES_BRICKS_H

#include "game.h"

/* The game's record, defined in bricks.c */
extern const Game game_bricks;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_BRICKS     "@ BRICKS"
#define HELP_BRICKS_1   "BREAK @"
#define HELP_BRICKS_2   "LEFT RIGHT BAT"
#define HELP_BRICKS_3   "A LAUNCHES"

/* Tunables. Sizes and positions are in pixels. */
#define BR_MAX_COLS         35      /* six letters and the gaps */
#define BR_ROWS             7       /* rows of bricks (each letter is 7 high) */
#define BR_LETTER_W         5       /* each letter is 5 bricks wide */
#define BR_LETTER_H         7
#define BR_FIELD_W          232     /* widest the wall may be */
#define BR_Y0               26      /* top of the wall */
#define BR_W                10      /* brick width, less for long names */
#define BR_H                7       /* brick height */
#define BR_PAD_Y            196     /* the bat's row */
#define BR_PAD_W            40      /* the bat's size */
#define BR_PAD_H            8
#define BR_PAD_SPEED        5       /* pixels a frame the bat moves */
#define BR_BALL             5       /* ball size */
#define BR_SPEED            56      /* 1/16 pixel per frame */
#define BR_LIVES            5       /* balls allowed */
#define BR_LIVES_LONG       7       /* a long name has more bricks */
#define BR_POINTS           10      /* score for each brick */
#define BR_POINTS_LIFE      20      /* bonus for each ball left on a win */
#define BR_HINT_Y           150     /* where PRESS A is shown */
#define BR_ANGLES           9       /* ways the ball can leave the bat */
/* Sideways speed for each of the nine angles, left to right across the bat.
 * The upward speed is worked out from it so the total speed stays equal. */
#define BR_ANGLE_VX { -46, -34, -22, -11, 0, 11, 22, 34, 46 }
#define BR_LETTER_COLS { COL_RED, COL_YELLOW, COL_LIME, COL_CYAN, \
                         COL_ORANGE, COL_MAGENTA }
/* The brick alphabet, A to Z: rows of BR_LETTER_W by BR_LETTER_H. A # is a
 * brick and a dot is empty, so each letter can be seen in the text. */
#define BR_FONT { \
    { ".###.", "#...#", "#...#", "#####", \
      "#...#", "#...#", "#...#" }, \
    { "####.", "#...#", "#...#", "####.", \
      "#...#", "#...#", "####." }, \
    { ".###.", "#...#", "#....", "#....", \
      "#....", "#...#", ".###." }, \
    { "####.", "#...#", "#...#", "#...#", \
      "#...#", "#...#", "####." }, \
    { "#####", "#....", "#....", "####.", \
      "#....", "#....", "#####" }, \
    { "#####", "#....", "#....", "####.", \
      "#....", "#....", "#...." }, \
    { ".###.", "#...#", "#....", "#.###", \
      "#...#", "#...#", ".###." }, \
    { "#...#", "#...#", "#...#", "#####", \
      "#...#", "#...#", "#...#" }, \
    { "#####", "..#..", "..#..", "..#..", \
      "..#..", "..#..", "#####" }, \
    { "..###", "...#.", "...#.", "...#.", \
      "...#.", "#..#.", ".##.." }, \
    { "#...#", "#..#.", "#.#..", "##...", \
      "#.#..", "#..#.", "#...#" }, \
    { "#....", "#....", "#....", "#....", \
      "#....", "#....", "#####" }, \
    { "#...#", "##.##", "#.#.#", "#.#.#", \
      "#...#", "#...#", "#...#" }, \
    { "#...#", "##..#", "##..#", "#.#.#", \
      "#..##", "#..##", "#...#" }, \
    { ".###.", "#...#", "#...#", "#...#", \
      "#...#", "#...#", ".###." }, \
    { "####.", "#...#", "#...#", "####.", \
      "#....", "#....", "#...." }, \
    { ".###.", "#...#", "#...#", "#...#", \
      "#.#.#", "#..#.", ".##.#" }, \
    { "####.", "#...#", "#...#", "####.", \
      "#.#..", "#..#.", "#...#" }, \
    { ".####", "#....", "#....", ".###.", \
      "....#", "....#", "####." }, \
    { "#####", "..#..", "..#..", "..#..", \
      "..#..", "..#..", "..#.." }, \
    { "#...#", "#...#", "#...#", "#...#", \
      "#...#", "#...#", ".###." }, \
    { "#...#", "#...#", "#...#", "#...#", \
      "#...#", ".#.#.", "..#.." }, \
    { "#...#", "#...#", "#...#", "#.#.#", \
      "#.#.#", "#.#.#", ".#.#." }, \
    { "#...#", "#...#", ".#.#.", "..#..", \
      ".#.#.", "#...#", "#...#" }, \
    { "#...#", "#...#", ".#.#.", "..#..", \
      "..#..", "..#..", "..#.." }, \
    { "#####", "....#", "...#.", "..#..", \
      ".#...", "#....", "#####" } \
}

#endif
