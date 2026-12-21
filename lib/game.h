/* game.h: what every game provides, and what whoever runs it gives the game.
 * A game needs only this library; it knows nothing about the menu or about
 * any other game.
 * Author: Thomas Dzubin.
 *
 * For a beginner: this is the contract between the arcade and a game. The
 * arcade (shell.c) calls the three functions a game offers, and before each
 * frame it fills in the button variables below, so a game never has to ask the
 * hardware about buttons itself.
 */

/* Include guard: if this header is read twice in one file, the second time
 * everything between #ifndef and #endif is skipped, so nothing is declared
 * twice. Every header in the project starts this way. */
#ifndef GAME_H
#define GAME_H

#include "consts.h"

/* One Game record describes one game to the menu. Each game file builds one
 * of these (named for the game) and the list of games in arcade.h points at
 * them.
 *
 * In the name and help lines PLAYER_MARK stands for the chosen name (see
 * player.h) */
typedef struct {
    const char *name;               /* the name shown on the menu */
    unsigned short colour;          /* frame colour on the menu */
    const char *help[3];            /* three lines for the help card */

    /* The next three are FUNCTION POINTERS: variables that hold the address
     * of a function. The shell calls them without knowing which game they
     * belong to. "void (*start)(void)" reads as: start is a pointer to a
     * function that takes nothing and returns nothing. */
    void (*start)(void);            /* begin a new round */
    int (*step)(void);              /* one frame: update, draw, GAME_ result */
    void (*icon)(int x, int y);     /* draws a 96 by 96 picture */
} Game;

/* Buttons for this frame, set before each call to step. Each is a set of
 * bits, one bit for each button (the BTN_ values in consts.h). To test one
 * button a game writes, for example, "if (inp_held & BTN_LEFT)". "extern"
 * means the variable lives in game.c; this line only tells other files that it
 * exists. */
extern unsigned int inp_held;       /* down now */
extern unsigned int inp_pressed;    /* went down this frame */
extern unsigned int inp_rep;        /* pressed, or a direction repeating */

/* A game sets this before it returns GAME_WIN or GAME_OVER, so the result
 * screen can show it */
extern int game_score;

#endif
