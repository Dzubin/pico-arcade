/*
 *  Which button gives which action (Picosystem backend, all games)
 *  The table is read by buttons.c. Each button gives one action; two
 *  buttons may give the same one. Author: Thomas Dzubin.
 */
#ifndef BUTTONSMAP_H
#define BUTTONSMAP_H

#include "buttons.h"
#include "picosystemconsts.h"

typedef struct {
    int           pin;
    input_action_t action;
} button_map_t;

/* Each game gives the actions its own meaning: the D-pad moves, A is the main
 * action button, X pauses or confirms, B is the extra button, Y asks to quit. */
#define INPUT_BUTTON_TABLE { \
    { PS_PIN_LEFT,  ACT_LEFT    }, \
    { PS_PIN_RIGHT, ACT_RIGHT   }, \
    { PS_PIN_UP,    ACT_UP      }, \
    { PS_PIN_A,     ACT_JUMP    }, \
    { PS_PIN_DOWN,  ACT_DOWN    }, \
    { PS_PIN_X,     ACT_CONFIRM }, \
    { PS_PIN_B,     ACT_LEVEL   }, \
    { PS_PIN_Y,     ACT_QUIT    } \
}

#define INPUT_WAIT_POLL_MS  3      /* poll interval while waiting for a press */

#endif
