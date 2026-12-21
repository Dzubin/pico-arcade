/* snd.c: plays the tunes of tune_data.h one note at a time.
 * Author: Thomas Dzubin.
 *
 * A tune is a short list of notes; each note has a pitch in hertz and a
 * length in milliseconds (see tune_data.h). The speaker can only play one
 * note at a time, so the program plays a note, remembers when it should end,
 * and once every frame snd_update() checks the clock and moves on to the next
 * note. Nothing here waits, so the game keeps running while a tune plays.
 */
#include "consts.h"
#include "platform.h"
#include "snd.h"
#include "tune_data.h"

/* The tune playing now (none when 0), the note it has reached and the time
 * that note ends. A pointer holding 0 (a "null pointer") means "no tune". */
static const Tune *current;
static int note_index;          /* which note of the tune is sounding */
static unsigned long note_end;  /* pf_millis() value at which it ends */
static int muted;               /* 1 when the sound is switched off */

/* Declared here because snd_play, above its definition, calls it */
static void start_note(void);

/* Silence everything and switch the LED off */
void snd_init(void)
{
    current = 0;
    muted = 0;
    pf_tone(0);
    pf_led(0, 0, 0);
}

/* Start a tune, cutting off any other */
void snd_play(int id)
{
    /* Ignore a number that is not one of the tunes */
    if (id < 0 || id >= SND_COUNT) {
        return;
    }
    current = &tunes[id];       /* & is "the address of": point at the tune */
    note_index = 0;
    /* Each tune has its own LED colour, which flashes while it plays */
    pf_led(current->r, current->g, current->b);
    start_note();
}

/* Called once a frame to move on to the next note when it is time */
void snd_update(void)
{
    /* No tune playing: nothing to do */
    if (current == 0) {
        return;
    }
    /* Comparing the difference as signed still works when the millisecond
     * clock wraps round */
    if ((long)(pf_millis() - note_end) >= 0) {
        note_index++;
        /* That was the last note: finish the tune */
        if (note_index >= current->count) {
            snd_stop();
        } else {
            start_note();
        }
    }
}

/* Stop at once: no tune, no tone, LED off */
void snd_stop(void)
{
    current = 0;
    pf_tone(0);
    pf_led(0, 0, 0);
}

/* Muting keeps the tune running silently, so the light still flashes */
void snd_set_mute(int on)
{
    muted = on;
    if (on) {
        pf_tone(0);
    }
}

/* 1 when muted, 0 when not */
int snd_is_muted(void)
{
    return muted;
}

/* Sound the note the tune has reached, and note when it should end */
static void start_note(void)
{
    const Note *n = &current->notes[note_index];

    note_end = pf_millis() + n->ms;
    /* A tone of 0 hertz is silence, which is how muting is done */
    pf_tone(muted ? 0 : n->hz);
}
