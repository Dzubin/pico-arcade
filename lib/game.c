/* game.c: the values passed between a game and whoever runs it.
 * Author: Thomas Dzubin.
 *
 * These are the variables that game.h declared with "extern". The definition
 * is here, once; every other file that includes game.h shares these same
 * variables. Global variables start at zero in C, so nothing is held down and
 * the score is 0 until the shell sets them.
 */
#include "game.h"

unsigned int inp_held;      /* buttons down right now */
unsigned int inp_pressed;   /* buttons that went down this frame */
unsigned int inp_rep;       /* pressed, or a direction button repeating */
int game_score;             /* the score a finished game reports */
