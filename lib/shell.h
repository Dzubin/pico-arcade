/* shell.h: the program around the games: splash screen, menu, help card,
 * result screen, input, battery message and idle standby.
 * Author: Thomas Dzubin.
 */
#ifndef SHELL_H
#define SHELL_H

#include "game.h"

/* list is an array of pointers to the games, in menu order, and count says
 * how many there are.
 * Runs the program with these games and never returns. With one game there
 * is no menu: the help card stands in for it. At most MAX_GAMES. */
void shell_run(const Game *const *list, int count);

/* Gives the title screen a second combination (SPLASH_SECRET_KEYS): entering
 * it calls run(), which has the screen, speaker and buttons to itself until
 * it returns, and then the title screen comes back. Call before shell_run. */
void shell_set_secret(void (*run)(void));

#endif
