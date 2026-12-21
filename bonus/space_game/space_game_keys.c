/*
 *  space_game_keys.c: the buttons as key events for the space game
 *  The flight code reads (state << 8) | key events, like a keyboard. This
 *  turns each button press or release from buttons.h into one, using the map
 *  in space_game.h (SG_KEY_MAP), and also hands out keys the pause menu has
 *  pushed. Author: Thomas Dzubin.
 */
#include "space_game.h"

typedef struct {
    input_action_t action;
    uint8_t        key;
} sg_key_map_t;

static const sg_key_map_t key_map[] = SG_KEY_MAP;
#define KEY_MAP_COUNT  ((int)(sizeof key_map / sizeof key_map[0]))

static uint8_t pushed[SG_KEY_QUEUE];
static int     pushed_count;

void sg_key_push(uint8_t code)
{
    if (pushed_count < SG_KEY_QUEUE)
        pushed[pushed_count++] = code;
}

uint16_t sg_key_read(void)
{
    input_event_t ev;

    if (pushed_count > 0) {                       /* a key from the pause menu */
        uint8_t code = pushed[0];
        int i;

        for (i = 1; i < pushed_count; i++)
            pushed[i - 1] = pushed[i];
        pushed_count--;
        return (uint16_t)((KEY_STATE_PRESSED << 8) | code);
    }
    while (input_poll(&ev)) {
        int i;
        uint8_t state;

        if (ev.phase == PHASE_PRESS)
            state = KEY_STATE_PRESSED;
        else if (ev.phase == PHASE_RELEASE)
            state = KEY_STATE_RELEASED;
        else
            continue;
        for (i = 0; i < KEY_MAP_COUNT; i++)
            if (key_map[i].action == ev.action)
                return (uint16_t)((state << 8) | key_map[i].key);
    }
    return 0;
}
