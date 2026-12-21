/* says.h: the name, help card and tunables of the memory game.
 * Tables are brace lists so that says.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_SAYS_H
#define GAMES_SAYS_H

#include "game.h"

/* The game's record, defined in says.c */
extern const Game game_says;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_SAYS       "@ SAYS"
#define HELP_SAYS_1     "WATCH THE PADS"
#define HELP_SAYS_2     "COPY THEM WITH"
#define HELP_SAYS_3     "THE D-PAD"

/* Tunables (times are in frames; 30 frames are one second) */
#define SAYS_MAX            12      /* longest sequence the game can hold */
#define SAYS_START_LEN      2       /* length of the first sequence */
#define SAYS_GOAL           7       /* length to reach to win */
#define SAYS_HEARTS         3       /* mistakes allowed */
#define SAYS_INTRO_FRAMES   45      /* "GET READY" pause */
#define SAYS_GAP_FRAMES     6       /* dark gap between two lit pads */
#define SAYS_ON_FRAMES      14      /* how long a pad stays lit when shown */
#define SAYS_TAP_FRAMES     10      /* how long it stays lit when tapped */
#define SAYS_PAUSE_FRAMES   30      /* pause after a right or wrong answer */
#define SAYS_LETTER_SCALE   5       /* size of the letter on each pad */
#define SAYS_POINTS         10      /* score for each step of the sequence */
#define SAYS_POINTS_HEART   10      /* bonus for each heart left on a win */
/* Up, right, down, left: the pads carry the first four letters of the name,
 * clockwise from the top. Each pad is: x, y, width, height, colour, letter
 * colour, tune number, button. */
#define SAYS_PADS { \
    { 84, 2, 72, 72, COL_MAGENTA, COL_WHITE, SND_PAD_A, BTN_UP }, \
    { 164, 70, 72, 76, COL_BLUE, COL_WHITE, SND_PAD_L, BTN_RIGHT }, \
    { 84, 142, 72, 72, COL_GREEN, COL_WHITE, SND_PAD_E, BTN_DOWN }, \
    { 4, 70, 72, 76, COL_YELLOW, COL_BLACK, SND_PAD_X, BTN_LEFT } \
}
#define SAYS_ICON_PAD       30      /* size of a pad in the menu picture */
#define SAYS_ICON_POS { { 33, 3 }, { 63, 33 }, { 33, 63 }, { 3, 33 } }

#endif
