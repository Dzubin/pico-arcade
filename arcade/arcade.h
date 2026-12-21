/* arcade.h: the games on the menu, in menu order. To add a game, include
 * its header here and put it in the list.
 * Author: Thomas Dzubin.
 */
#ifndef ARCADE_H
#define ARCADE_H

#include "games/pop.h"
#include "games/says.h"
#include "games/bricks.h"
#include "games/runner.h"
#include "games/snake.h"
#include "games/whack.h"
#include "games/paint.h"
#include "games/maze.h"
#include "games/catch.h"
#include "games/match.h"
#include "games/blast.h"
#include "games/spell.h"
#include "games/pong.h"
#include "games/flap.h"
#include "games/tictac.h"
#include "games/invade.h"
#include "games/hop.h"
#include "games/racer.h"
#include "games/dig.h"
#include "games/bash.h"
#include "games/slide.h"
#include "games/fish.h"
#include "games/count.h"
#include "games/add.h"

/* The menu order. ARCADE_GAMES expands to the inside of an array of pointers,
 * one for each game's Game record (declared in that game's header). The
 * first twelve are built round the player's name and the second twelve are
 * plain games. arcade/main.c turns this list into an array and passes it to
 * the shell. The menu shows a dot for every entry, so the number of games
 * is simply the number of entries here. */
#define ARCADE_GAMES { \
    &game_runner, &game_bricks, &game_maze, &game_pop, \
    &game_says, &game_snake, &game_whack, &game_paint, \
    &game_catch, &game_match, &game_blast, &game_spell, \
    &game_pong, &game_flap, &game_tictac, &game_invade, \
    &game_hop, &game_racer, &game_dig, &game_bash, \
    &game_slide, &game_fish, &game_count, &game_add \
}

#endif
