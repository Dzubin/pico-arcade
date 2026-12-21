/* add.h: Add Up. The name, help card and tunables of this game.
 * Tables are brace lists so that add.c declares its own arrays.
 * Author: Thomas Dzubin.
 */
#ifndef GAMES_ADD_H
#define GAMES_ADD_H

#include "game.h"

/* The game's record, defined in add.c */
extern const Game game_add;

/* Menu name and help card: three lines of 15 characters or fewer */
#define NAME_ADD        "ADD UP"
#define HELP_ADD_1      "DO THE SUMS"
#define HELP_ADD_2      "PICK THE ANSWER"
#define HELP_ADD_3      "A CONFIRMS"

/* Tunables */
#define AD_QUESTIONS        10      /* sums asked */
#define AD_GOAL             7       /* right answers needed to win */
#define AD_REVEAL_FRAMES    50      /* how long the right answer is shown */
#define AD_POINTS           10      /* score for each right answer */
#define AD_CHOICE_Y         160     /* the row of answer boxes */
#define AD_DOT_R            6       /* the radius of a counting dot */
#define AD_DOT_STEP         16      /* the distance from one dot to the next */
#define AD_MAX_FIRST        5       /* the biggest number in the first sum... */
#define AD_MAX_LAST         9       /* ...rising to this in the last */
#define AD_Q_Y              22      /* the row of the sum */
#define AD_DOT_Y1           84      /* the rows of the two lines of dots */
#define AD_DOT_Y2           106

#endif
