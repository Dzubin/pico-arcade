/* tune_data.h: note frequencies and the sound effects and jingles.
 * A note is a frequency in Hz (0 is a rest) and a length in milliseconds.
 * Each tune also says what colour the LED shows while it plays.
 * Included by snd.c only.
 * Author: Thomas Dzubin.
 */
#ifndef TUNE_DATA_H
#define TUNE_DATA_H

/* Note names and their pitch in hertz (vibrations a second): C4 is middle C,
 * and the number is the octave. A rest is a silent note. */
#define N_REST  0
#define N_C4    262
#define N_G4    392
#define N_C5    523
#define N_D5    587
#define N_E5    659
#define N_F5    698
#define N_G5    784
#define N_A5    880
#define N_B5    988
#define N_C6    1047
#define N_D6    1175
#define N_E6    1319
#define N_G6    1568
#define N_A6    1760
#define N_C7    2093
#define N_E7    2637
#define N_G7    3136

/* One note: how high it sounds and how long it lasts */
typedef struct {
    unsigned short hz;          /* pitch; 0 is a rest */
    unsigned short ms;          /* length in milliseconds */
} Note;

/* A tune: a list of notes and the LED colour shown while it plays */
typedef struct {
    const Note *notes;          /* the notes, played in order */
    unsigned char count;        /* how many notes there are */
    unsigned char r;            /* LED red, 0 to 255 */
    unsigned char g;            /* LED green */
    unsigned char b;            /* LED blue */
} Tune;

/* The number of notes in a note array, worked out by the compiler so that
 * adding or removing a note needs no other change */
#define TUNE_LEN(a) ((unsigned char)(sizeof(a) / sizeof((a)[0])))

/* The tunes. Each is an array of { pitch, length } notes. */
static const Note t_blip[]    = { { 1200, 30 } };
static const Note t_select[]  = { { N_C6, 60 }, { N_E6, 60 }, { N_G6, 90 } };
static const Note t_pop[]     = { { 2200, 20 }, { 1400, 20 }, { 800, 30 } };
static const Note t_good[]    = { { N_E6, 50 }, { N_G6, 80 } };
static const Note t_bad[]     = { { 1100, 120 }, { 900, 160 } };
static const Note t_win[]     = { { N_C6, 100 }, { N_E6, 100 }, { N_G6, 100 },
                                  { N_C7, 120 }, { N_REST, 40 },
                                  { N_G6, 80 }, { N_C7, 80 }, { N_E7, 100 },
                                  { N_G7, 120 }, { N_REST, 40 },
                                  { N_C7, 400 } };
static const Note t_lose[]    = { { N_G6, 160 }, { N_E6, 160 }, { N_C6, 160 },
                                  { N_G5, 380 } };
static const Note t_jump[]    = { { 600, 40 }, { 900, 40 }, { 1300, 50 } };
static const Note t_pad_a[]   = { { 880, 260 } };
static const Note t_pad_l[]   = { { 1047, 260 } };
static const Note t_pad_e[]   = { { 1319, 260 } };
static const Note t_pad_x[]   = { { 1760, 260 } };
static const Note t_shoot[]   = { { 2400, 15 }, { 1600, 15 }, { 1000, 20 } };
static const Note t_hit[]     = { { 1500, 20 }, { 1000, 20 }, { 600, 30 },
                                  { 400, 40 } };
static const Note t_flip[]    = { { 1000, 30 }, { 1400, 30 } };
static const Note t_match[]   = { { N_G5, 70 }, { N_C6, 70 }, { N_E6, 120 } };
static const Note t_step[]    = { { 800, 15 } };
static const Note t_stamp[]   = { { 1800, 20 }, { 2400, 30 } };
static const Note t_start[]   = { { N_G5, 90 }, { N_C6, 90 }, { N_E6, 90 },
                                  { N_G6, 90 }, { N_C7, 220 } };
static const Note t_letter[]  = { { N_A5, 60 }, { N_C6, 60 }, { N_E6, 80 } };
static const Note t_fanfare[] = { { N_C6, 80 }, { N_E6, 80 }, { N_G6, 80 },
                                  { N_C7, 160 }, { N_G6, 80 }, { N_C7, 260 } };
static const Note t_ouch[]    = { { 1200, 60 }, { 900, 100 } };
static const Note t_miss[]    = { { 1400, 40 } };
static const Note t_tick[]    = { { 1500, 10 } };

/* Tunes in the order of the SND_ numbers in consts.h, so tunes[SND_POP] is
 * the pop sound. Each row is: notes, how many, then the LED red, green and
 * blue. */
static const Tune tunes[SND_COUNT] = {
    { t_blip,    TUNE_LEN(t_blip),    0, 0, 80 },
    { t_select,  TUNE_LEN(t_select),  0, 120, 120 },
    { t_pop,     TUNE_LEN(t_pop),     0, 120, 160 },
    { t_good,    TUNE_LEN(t_good),    0, 160, 0 },
    { t_bad,     TUNE_LEN(t_bad),     160, 0, 0 },
    { t_win,     TUNE_LEN(t_win),     160, 160, 160 },
    { t_lose,    TUNE_LEN(t_lose),    120, 0, 120 },
    { t_jump,    TUNE_LEN(t_jump),    0, 0, 100 },
    { t_pad_a,   TUNE_LEN(t_pad_a),   200, 20, 20 },
    { t_pad_l,   TUNE_LEN(t_pad_l),   20, 40, 220 },
    { t_pad_e,   TUNE_LEN(t_pad_e),   0, 200, 40 },
    { t_pad_x,   TUNE_LEN(t_pad_x),   200, 160, 0 },
    { t_shoot,   TUNE_LEN(t_shoot),   0, 0, 120 },
    { t_hit,     TUNE_LEN(t_hit),     200, 100, 0 },
    { t_flip,    TUNE_LEN(t_flip),    0, 0, 80 },
    { t_match,   TUNE_LEN(t_match),   0, 200, 60 },
    { t_step,    TUNE_LEN(t_step),    0, 0, 0 },
    { t_stamp,   TUNE_LEN(t_stamp),   100, 0, 100 },
    { t_start,   TUNE_LEN(t_start),   0, 160, 160 },
    { t_letter,  TUNE_LEN(t_letter),  120, 120, 0 },
    { t_fanfare, TUNE_LEN(t_fanfare), 160, 160, 160 },
    { t_ouch,    TUNE_LEN(t_ouch),    200, 0, 0 },
    { t_miss,    TUNE_LEN(t_miss),    0, 0, 0 },
    { t_tick,    TUNE_LEN(t_tick),    0, 0, 0 }
};

#endif
