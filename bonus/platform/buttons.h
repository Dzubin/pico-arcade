/*
 *  Input seam for every game
 *  ===========================
 *  The game never looks at keys. It asks this module for actions (move left,
 *  jump, pause, ...) and a phase (pressed, held, released). Today the actions
 *  come from the PicoCalc keyboard (also the desktop build's keyboard); a touch
 *  screen backend would produce the same events from taps, swipes and on-screen
 *  buttons, and nothing else in the game would change. The wording of the
 *  prompts that name buttons is kept by each game. Author: Thomas Dzubin.
 */
#ifndef BUTTONS_H
#define BUTTONS_H

typedef enum {
    ACT_NONE = 0,
    ACT_LEFT,        /* walk left (press and release matter) */
    ACT_RIGHT,       /* walk right */
    ACT_JUMP,        /* jump; also a double jump or a climb in fog */
    ACT_UP,          /* the up button */
    ACT_DOWN,        /* step down in fog */
    ACT_PAUSE,       /* pause or resume */
    ACT_QUIT,        /* ask to quit (the game asks "QUIT?") */
    ACT_LEVEL,       /* choose a level */
    ACT_EXIT,        /* leave at once; also "cancel" in a menu */
    ACT_BOOTSEL,     /* developer: reboot into the USB boot loader */
    ACT_YES,         /* answer yes */
    ACT_CONFIRM,     /* confirm or select (ENTER); in the game it also pauses */
    ACT_BACK,        /* erase the last digit */
    ACT_DIGIT,       /* a digit, in input_event_t.value */
    ACT_OTHER        /* anything else: counts as "any key" on the prompts */
} input_action_t;

typedef enum {
    PHASE_NONE = 0,  /* an event the game ignores */
    PHASE_PRESS,     /* just pressed or touched */
    PHASE_HOLD,      /* still held (repeats) */
    PHASE_RELEASE    /* let go */
} input_phase_t;

typedef struct {
    input_action_t action;
    input_phase_t  phase;
    int            value;      /* the digit of ACT_DIGIT, 0 to 9 */
} input_event_t;

/* The next event, or 0 if there is none waiting. Keys that mean nothing on
 * their own (shift, control, alt) never come out.                          */
int input_poll(input_event_t *ev);

/* Throw away everything waiting */
void input_drain(void);

/* Empty the queue, then wait for a fresh press (a release or a held key does
 * not count) and return it, with the queue emptied again.                  */
input_event_t input_wait_press(void);

/* True if the event is one that leaves the game: ACT_QUIT or ACT_EXIT */
int input_is_quit(const input_event_t *ev);

#endif
