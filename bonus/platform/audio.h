/*
 *  audio.h: sound for the Pimoroni Picosystem (one piezo on a PWM pin).
 *  The names, the pitch table and audio_note_t match the audio driver the
 *  game was written against. The Picosystem has one speaker, so where the
 *  game asks for a left and a right frequency, the left one is played.
 *  Author: Thomas Dzubin.
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>
#include <stdint.h>

/* Octave 3 */
#define PITCH_C3  (131)
#define PITCH_D3  (147)
#define PITCH_E3  (165)
#define PITCH_F3  (175)
#define PITCH_G3  (196)
#define PITCH_A3  (220)
#define PITCH_B3  (247)

/* Octave 4 */
#define PITCH_C4  (262)
#define PITCH_D4  (294)
#define PITCH_E4  (330)
#define PITCH_F4  (349)
#define PITCH_G4  (392)
#define PITCH_A4  (440)
#define PITCH_B4  (494)

/* Octave 5 */
#define PITCH_C5  (523)
#define PITCH_D5  (587)
#define PITCH_E5  (659)
#define PITCH_F5  (698)
#define PITCH_G5  (784)
#define PITCH_A5  (880)
#define PITCH_B5  (988)

/* Octave 6 */
#define PITCH_C6  (1047)
#define PITCH_D6  (1175)
#define PITCH_E6  (1319)
#define PITCH_F6  (1397)
#define PITCH_G6  (1568)
#define PITCH_A6  (1760)
#define PITCH_B6  (1976)

#define SILENCE   (0)

typedef struct {
    uint16_t left_frequency;
    uint16_t right_frequency;
    uint32_t duration_ms;
} audio_note_t;

void audio_init(void);
void audio_play_sound(uint32_t left_frequency, uint32_t right_frequency);
void audio_play_sound_blocking(uint32_t left_frequency, uint32_t right_frequency, uint32_t duration_ms);
void audio_stop(void);

#endif
