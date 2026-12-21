/* main.c: the whole collection of short, easy games, all behind one menu.
 * Author: Thomas Dzubin.
 *
 * This is where the program starts: every C program begins at main(). All
 * it does is hand the list of games to the shell (lib/shell.c), which runs
 * the title screen, the menu and the games, and never comes back.
 */
#include "shell.h"
#include "arcade.h"
/* The second set of games is only built into some versions: the build sets
 * ARCADE_BONUS for them, and the lines between #ifdef and #endif are skipped
 * by the compiler otherwise. */
#ifdef ARCADE_BONUS
#include "bonus.h"
#endif

/* The list of every game, in menu order. ARCADE_GAMES (arcade.h) expands to
 * a list of pointers, one for each Game record. */
static const Game *const games[] = ARCADE_GAMES;

/* Hand the whole list to the shell, which runs for ever */
int main(void)
{
#ifdef ARCADE_BONUS
    /* Up, Up, Right, Up on the title screen opens the second set of games */
    shell_set_secret(bonus_run);
#endif
    /* The second argument is how many games there are: the size of the whole
     * array divided by the size of one entry */
    shell_run(games, (int)(sizeof(games) / sizeof(games[0])));
    return 0;
}
