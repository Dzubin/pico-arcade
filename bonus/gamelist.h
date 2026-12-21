/*
 *  gamelist.h: the games in the menu
 *  To add a game, give it a function that plays until the player quits and
 *  then returns, declare it here and add a row to GAME_LIST.
 *  Author: Thomas Dzubin.
 */
#ifndef GAMELIST_H
#define GAMELIST_H

typedef struct {
    const char *name;            /* shown in the menu, at most 24 characters */
    void      (*run)(void);      /* plays the game; returns when the player quits */
} game_t;

void rats_and_ravens_run(void);
void tetris_run(void);
void space_game_run(void);
void icy_bubble_run(void);

#define GAME_LIST { \
    { "RATS AND RAVENS",  rats_and_ravens_run }, \
    { "TETRIS",           tetris_run          }, \
    { "SPACE ALIEN GAME", space_game_run      }, \
    { "ICY BUBBLE",       icy_bubble_run      } \
}

#endif
