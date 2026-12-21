/* snd.h: sound effects and jingles on the speaker, and the LED that
 * flashes with them (portable ISO C on top of platform.h).
 * Author: Thomas Dzubin.
 *
 * A game plays a sound with one call, for example snd_play(SND_POP). The
 * tune numbers (the SND_ names) are in consts.h and the notes are in
 * tune_data.h. The call returns at once; the notes are stepped through by
 * snd_update, which the shell calls every frame.
 */
#ifndef SND_H
#define SND_H

/* Set up: silence and the LED off */
void snd_init(void);

/* Start tune id (an SND_ number); it replaces any tune still playing */
void snd_play(int id);

/* Call once a frame to step through the notes */
void snd_update(void);

/* Stop the tune and the LED now */
void snd_stop(void);

/* Sound on or off. A muted tune still runs, so the LED still flashes. */
void snd_set_mute(int on);
int snd_is_muted(void);

#endif
