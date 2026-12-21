/*
 *  Button input for every game: Picosystem button backend (see buttons.h)
 *  This is the only file that reads the buttons. They are active low on
 *  pins with pull-ups. Every change of a button, once it has held for a few
 *  reads, becomes a press or a release event in a small queue.
 *  Author: Thomas Dzubin.
 */
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"

#include "buttons.h"
#include "buttonsmap.h"

static const button_map_t buttons[] = INPUT_BUTTON_TABLE;
#define BUTTON_COUNT  ((int)(sizeof buttons / sizeof buttons[0]))

static int      ready;
static int      stable[BUTTON_COUNT];       /* 1 while the button is down, as last reported */
static int      seen[BUTTON_COUNT];         /* the reading the last few polls agree on, or -1 */
static int      same[BUTTON_COUNT];         /* how many polls in a row gave `seen` */
static uint32_t polled_at;

static input_event_t queue[PS_EVENT_QUEUE];
static int           q_head, q_count;

static void init_buttons(void)
{
    int i;

    for (i = 0; i < BUTTON_COUNT; i++) {
        gpio_init((uint)buttons[i].pin);
        gpio_set_dir((uint)buttons[i].pin, GPIO_IN);
        gpio_pull_up((uint)buttons[i].pin);
        stable[i] = 0;
        seen[i] = 0;
        same[i] = 0;
    }
    ready = 1;
}

static void push(input_action_t action, input_phase_t phase)
{
    int at;

    if (q_count >= PS_EVENT_QUEUE)
        return;
    at = (q_head + q_count) % PS_EVENT_QUEUE;
    queue[at].action = action;
    queue[at].phase = phase;
    queue[at].value = 0;
    q_count++;
}

/* Read the buttons (not more often than PS_BUTTON_POLL_US) and queue changes */
static void scan(void)
{
    uint32_t now = time_us_32();
    uint32_t pins;
    int i;

    if (!ready)
        init_buttons();
    if ((uint32_t)(now - polled_at) < PS_BUTTON_POLL_US)
        return;
    polled_at = now;
    pins = gpio_get_all();
    for (i = 0; i < BUTTON_COUNT; i++) {
        int down = !((pins >> buttons[i].pin) & 1u);

        if (down == seen[i]) {
            if (same[i] < PS_BUTTON_DEBOUNCE)
                same[i]++;
        } else {
            seen[i] = down;
            same[i] = 1;
        }
        if (same[i] >= PS_BUTTON_DEBOUNCE && seen[i] != stable[i]) {
            stable[i] = seen[i];
            push(buttons[i].action, stable[i] ? PHASE_PRESS : PHASE_RELEASE);
        }
    }
}

int input_poll(input_event_t *ev)
{
    scan();
    if (q_count == 0)
        return 0;
    *ev = queue[q_head];
    q_head = (q_head + 1) % PS_EVENT_QUEUE;
    q_count--;
    return 1;
}

void input_drain(void)
{
    scan();
    q_count = 0;
}

input_event_t input_wait_press(void)
{
    input_event_t ev;

    input_drain();
    for (;;) {
        if (input_poll(&ev) && ev.phase == PHASE_PRESS) {
            input_drain();
            return ev;
        }
        sleep_ms(INPUT_WAIT_POLL_MS);
    }
}

int input_is_quit(const input_event_t *ev)
{
    return ev->action == ACT_QUIT || ev->action == ACT_EXIT;
}
