/* main.c: one game on its own, with its splash, help card and result screen
 * but no menu. The build chooses the game: ONE_GAME is its Game (for
 * example game_pong) and ONE_GAME_HEADER its header ("games/pong.h").
 * Author: Thomas Dzubin.
 *
 * Both names are given to the compiler on its command line (for example
 * -DONE_GAME=game_pong), so the same file builds any one game.
 */
#include "shell.h"
#include ONE_GAME_HEADER

/* A list of just the one game chosen at build time. With a count of one the
 * shell skips the menu. */
static const Game *const games[1] = { &ONE_GAME };

int main(void)
{
    shell_run(games, 1);
    return 0;
}
