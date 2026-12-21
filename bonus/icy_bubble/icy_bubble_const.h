/*
 * icy_bubble_const.h - every constant of Icy Bubble: version, colours, limits,
 * screen positions and tables. icy_bubble.c holds only code, so a new constant or
 * a moved row goes here.
 *
 * Author: Thomas Dzubin
 */
#ifndef ICY_BUBBLE_CONST_H
#define ICY_BUBBLE_CONST_H

/* Shown on the splash screen; the firmware build reads it from this line, so
 * keep it in the form  #define VERSION "V1.00A"  on one line. */
#define VERSION "V1.00A"

/* ------------------------------------------------------------------ */
/*  Colours (full-strength only: dim greys are hard to read on the LCD) */
/* ------------------------------------------------------------------ */
#define COL_BG      RGB(  0,   0,   0)
#define COL_FIELD   RGB(  0,   0,  56)      /* inside the playfield          */
#define COL_WHITE   RGB(235, 235, 235)
#define COL_RED     RGB(255,  90,  90)
#define COL_GREEN   RGB( 90, 235, 130)
#define COL_YELLOW  RGB(255, 225,  70)
#define COL_CYAN    RGB(120, 225, 255)
#define COL_ICE     RGB(150, 215, 255)      /* the ceiling                   */
#define COL_WALL    RGB(235, 235, 235)      /* the frame round the playfield */

/* ------------------------------------------------------------------ */
/*  Screen geometry: the LCD is 320 x 320 pixels, a 40 x 32 grid of     */
/*  8 x 10 pixel text cells. The playfield (the board, with the         */
/*  launcher under it) is at FIELD_X, FIELD_Y; the side panel is right  */
/*  of it.                                                              */
/* ------------------------------------------------------------------ */
#define TCOLS    30

#define BUB_D          18                   /* a bubble's diameter           */
#define BUB_R           9                   /* and its radius                */
#define ROW_PITCH      16                   /* rows of bubbles, 18 * 0.866   */
#define GRID_COLS       8                   /* a wide row has 8 bubbles...   */
#define GRID_ROWS      12                   /* ...and a narrow row has 7     */
#define HALF_OFFSET     9                   /* a narrow row's shift to right */
#define LOSE_ROW       11                   /* a bubble this low ends the game */

#define FIELD_X         8                   /* playfield's left edge on the LCD */
#define FIELD_Y         0
#define FIELD_W       (GRID_COLS * BUB_D)   /* 144 */
#define FIELD_H       240                   /* board (192) plus the launcher */
#define BOARD_H       (GRID_ROWS * ROW_PITCH)

#define PIVOT_X        72                   /* the launcher, inside the field */
#define PIVOT_Y       213
#define BASE_Y        226                   /* top of the launcher's base    */
#define BASE_HALF_W    17
#define POINTER_LEN    30
#define POINTER_HALF_W  2

#define FRAME_W         2                   /* wall lines left and right     */

/* The side panel. PANEL_X is a multiple of 8, so text lines up with PANEL_COL. */
#define PANEL_X       160
#define PANEL_COL      20
#define PANEL_COLS     10
#define PANEL_W       (WIDTH - PANEL_X)

#define PROW_TITLE      0
#define PROW_LEVEL      2
#define PROW_SCORE_LBL  4
#define PROW_SCORE      5
#define PROW_NEXT_LBL   7
#define NEXT_X        (PANEL_X + 31)        /* the next bubble's sprite      */
#define NEXT_Y          82
#define PROW_MISS_LBL  10
#define GAUGE_X       (PANEL_X + 4)
#define GAUGE_Y        113
#define GAUGE_BOX        8
#define GAUGE_STEP       9
#define MASCOT_X      (PANEL_X + 16)
#define MASCOT_Y       127
#define PROW_MSG1      19                   /* "GAME OVER" and friends       */
#define PROW_MSG2      20
#define PROW_HINT1     21
#define PROW_HINT2     22
#define PROW_HINT3     23
#define PROW_SOUND     18                   /* "B: SND ON" or "B: SND OFF"   */

/* ------------------------------------------------------------------ */
/*  Splash screen rows                                                  */
/* ------------------------------------------------------------------ */
/* ------------------------------------------------------------------ */
/*  Title menu, high scores, name entry                                 */
/* ------------------------------------------------------------------ */
enum { MENU_PLAY, MENU_LEVEL, MENU_SCORES, MENU_SOUND, MENU_QUIT, MENU_COUNT };

#define MENU_ROW_TITLE       1
#define MENU_ROW_VERSION     2
#define MENU_ROW_AUTHOR      3
#define MENU_MASCOT_X       96              /* 48 pixels wide, centred */
#define MENU_MASCOT_Y       52
#define MENU_ROW_FIRST      12
#define MENU_ROW_STEP        2
#define MENU_ROW_NOTE       21
#define MENU_ROW_HINT1      22
#define MENU_ROW_HINT2      23

#define SCORES_ROW_TITLE     1
#define SCORES_ROW_FIRST     4
#define SCORES_ROW_NOTE     19
#define SCORES_ROW_HINT     22

#define ENTRY_ROW_TITLE      4
#define ENTRY_ROW_SCORE      6
#define ENTRY_ROW_PROMPT     9
#define ENTRY_ROW_NAME      12
#define ENTRY_ROW_CURSOR    13
#define ENTRY_ROW_HINT1     19
#define ENTRY_ROW_HINT2     20
#define ENTRY_ROW_HINT3     21

#define SCORE_ENTRIES       10              /* the table's length             */
#define NAME_MAX             8              /* letters in a name              */
#define NAME_FIRST_LETTER   'A'             /* the letters UP and DOWN pick from */
#define NAME_LAST_LETTER    'Z'

/* ------------------------------------------------------------------ */
/*  Timing and play                                                     */
/* ------------------------------------------------------------------ */
#define POLL_MS         3       /* pause between button polls            */
#define FRAME_MS       16       /* one step of the game                  */
#define FRAME_LATE_MAX  4       /* frames behind before the clock resets */
#define POLL_EVENTS_MAX 8       /* key events read at one poll           */
#define LEVEL_LABEL_MOD 1000    /* the panel's level number wraps here   */
#define MS_PER_SECOND  1000
#define RNG_SEED       2463534242u
#define RNG_TIME_MIX   2654435761u  /* spreads the key press time over the bits */

#define AIM_MAX_DEG            80
#define AIM_REPEAT_DELAY_MS   120   /* a held arrow key starts repeating... */
#define AIM_REPEAT_MS          12   /* ...one degree this often            */

#define SHOT_STEP_PX            2   /* a shot moves this far between tests  */
#define SHOT_STEPS_PER_FRAME    3
#define COLLIDE_D2            272   /* 16.5 pixels squared: bubbles touch   */
#define POP_MIN                 3   /* this many of a colour pop            */
#define POP_FRAMES              3   /* popped bubbles show as a growing ring */
#define POP_FRAME_MS           40
#define FALL_GRAVITY            6   /* 1/16 pixel per frame, per frame      */
#define FALL_MAX               96   /* bubbles that can fall at once        */

#define MISSES_START            8   /* shots that pop nothing before the ceiling drops */
#define MISS_WARN_AT            2   /* the gauge changes colour at this many */
#define SCORE_POP              10
#define SCORE_FALL             20

/* The hurry-up timer: HURRY! with a countdown from HURRY_WARN_MS after the last
 * shot, and the launcher fires by itself at HURRY_FIRE_MS. */
#define HURRY_WARN_MS       15000
#define HURRY_FIRE_MS       20000
#define PROW_HURRY          PROW_MSG1

/* The ceiling comes down by sliding the board SLIDE_STEPS frames of
 * SLIDE_STEP_PX pixels (together one row), and with one miss left the ceiling's
 * edge, the gauge and its label blink every WARN_BLINK_MS. */
#define SLIDE_STEPS             8
#define SLIDE_STEP_PX           2
#define WARN_AT_MISSES          1
#define WARN_BLINK_MS         250
#define CEIL_LIP                3   /* the ceiling's bright edge, in pixels  */

/* Levels after the last hand-made one are made up as the game goes: the number
 * of colours and rows grows with each, and a bubble often copies its left or its
 * upper neighbour, so groups form. */
#define RANDOM_COLOURS_START    5
#define RANDOM_COLOURS_EVERY    3   /* one more colour every this many levels */
#define RANDOM_ROWS_START       6
#define RANDOM_ROWS_EVERY       2
#define RANDOM_ROWS_MAX         9
#define RANDOM_COPY_PCT        55
#define SCORE_LEVEL_MAX       255   /* a level number kept in the save file  */

#define SPRITE_CLEAR       0x0001   /* a pixel value meaning see-through     */
#define STRIP_ROWS              8   /* lines drawn into the buffer at a time */
#define REDRAW_AIM_X           36   /* the launcher's area: half its width...  */
#define REDRAW_AIM_Y           36   /* ...and how far above the pivot it reaches */

/* The sprites are made when the program starts. */
#define BUB_COLOURS             8   /* colours 1 to 8 */
#define SPR_BURST               9   /* the popping rings: 9, 10 and 11       */
#define SPR_COUNT              12   /* 0 unused, 1..8 colours, 9..11 rings   */
#define SHADE_EDGE_PCT         70   /* the shading's darkest edge, in percent */
#define SHADE_OUTLINE_D2      256   /* beyond this (in half pixels squared) it is the outline */
#define SHADE_RADIUS_D2       289   /* 17 squared: the bubble's edge, same units */
#define SHADE_OUTLINE_PCT      35
#define HILITE_CX               6   /* the highlight's centre, up and left   */
#define HILITE_CY               7
#define HILITE_D2              56
#define HILITE_GAIN             3

/* A popping ring is the part of the bubble between two distances from its
 * centre (squared, in half pixels), for each of the POP_FRAMES frames. */
static const short burst_ring[POP_FRAMES][2] = {
    {  33, 164 }, { 109, 246 }, { 186, 289 },
};

/* Red, green, blue of bubble colours 1 to 8, and the ring (indexes 9 to 11). */
static const unsigned char bubble_rgb[SPR_COUNT][3] = {
    {   0,   0,   0 },
    { 240,  50,  50 },      /* 1 red     */
    { 255, 150,  20 },      /* 2 orange  */
    { 250, 230,  40 },      /* 3 yellow  */
    {  60, 210,  70 },      /* 4 green   */
    {  40, 210, 230 },      /* 5 cyan    */
    {  60,  90, 255 },      /* 6 blue    */
    { 190,  70, 230 },      /* 7 purple  */
    { 235, 235, 245 },      /* 8 white   */
    { 255, 255, 255 },      /* ring 1    */
    { 255, 255, 255 },      /* ring 2    */
    { 255, 255, 255 },      /* ring 3    */
};

/* ------------------------------------------------------------------ */
/*  Sound effects: one voice, a list of steps (a pitch in Hz held for a  */
/*  time in milliseconds, 0 Hz being a rest). A new effect cuts off the  */
/*  one still playing. Both speakers get the same pitch.                */
/* ------------------------------------------------------------------ */
typedef struct {
    unsigned short hz;
    unsigned short ms;
} snd_step_t;

typedef struct {
    const snd_step_t *steps;
    int count;
} snd_effect_t;

enum { SND_SHOOT, SND_BOUNCE, SND_LAND, SND_POP, SND_FALL, SND_DROP, SND_WIN, SND_LOSE,
       SND_TICK, SND_COUNT };

static const snd_step_t snd_shoot[]  = { { 500, 20 }, { 650, 20 }, { 800, 20 }, { 1000, 20 } };
static const snd_step_t snd_bounce[] = { { 1400, 25 }, { 1000, 25 } };
static const snd_step_t snd_land[]   = { { 180, 50 }, { 140, 60 } };
static const snd_step_t snd_pop[]    = { { 600, 25 }, { 800, 25 }, { 1000, 25 }, { 1300, 40 } };
static const snd_step_t snd_fall[]   = { { 1200, 30 }, { 1000, 30 }, { 800, 30 }, { 600, 30 },
                                         { 450, 40 }, { 300, 60 } };
static const snd_step_t snd_drop[]   = { { 120, 90 }, { 100, 90 }, { 120, 90 }, { 100, 120 } };
static const snd_step_t snd_win[]    = { { 523, 110 }, { 659, 110 }, { 784, 110 }, { 1047, 260 } };
static const snd_step_t snd_lose[]   = { { 440, 160 }, { 392, 160 }, { 349, 160 }, { 294, 420 } };
static const snd_step_t snd_hurry[]  = { { 1500, 30 } };

#define SND_STEPS(a)  { a, (int)(sizeof a / sizeof a[0]) }
static const snd_effect_t snd_effects[SND_COUNT] = {
    SND_STEPS(snd_shoot), SND_STEPS(snd_bounce), SND_STEPS(snd_land), SND_STEPS(snd_pop),
    SND_STEPS(snd_fall), SND_STEPS(snd_drop), SND_STEPS(snd_win), SND_STEPS(snd_lose),
    SND_STEPS(snd_hurry),
};

/* ------------------------------------------------------------------ */
/*  Aiming: sine and cosine of -80 to +80 degrees in 1/256ths, so the   */
/*  game needs no floating point. Entry 0 is -80, entry 80 is 0.        */
/* ------------------------------------------------------------------ */
#define TRIG_COUNT  161
static const short trig_sin[TRIG_COUNT] = {
    -252, -251, -250, -249, -248, -247, -246, -245, -243, -242, -241, -239, -237, -236, -234, -232,
    -230, -228, -226, -224, -222, -219, -217, -215, -212, -210, -207, -204, -202, -199, -196, -193,
    -190, -187, -184, -181, -178, -175, -171, -168, -165, -161, -158, -154, -150, -147, -143, -139,
    -136, -132, -128, -124, -120, -116, -112, -108, -104, -100,  -96,  -92,  -88,  -83,  -79,  -75,
     -71,  -66,  -62,  -58,  -53,  -49,  -44,  -40,  -36,  -31,  -27,  -22,  -18,  -13,   -9,   -4,
       0,    4,    9,   13,   18,   22,   27,   31,   36,   40,   44,   49,   53,   58,   62,   66,
      71,   75,   79,   83,   88,   92,   96,  100,  104,  108,  112,  116,  120,  124,  128,  132,
     136,  139,  143,  147,  150,  154,  158,  161,  165,  168,  171,  175,  178,  181,  184,  187,
     190,  193,  196,  199,  202,  204,  207,  210,  212,  215,  217,  219,  222,  224,  226,  228,
     230,  232,  234,  236,  237,  239,  241,  242,  243,  245,  246,  247,  248,  249,  250,  251,
     252,
};
static const short trig_cos[TRIG_COUNT] = {
      44,   49,   53,   58,   62,   66,   71,   75,   79,   83,   88,   92,   96,  100,  104,  108,
     112,  116,  120,  124,  128,  132,  136,  139,  143,  147,  150,  154,  158,  161,  165,  168,
     171,  175,  178,  181,  184,  187,  190,  193,  196,  199,  202,  204,  207,  210,  212,  215,
     217,  219,  222,  224,  226,  228,  230,  232,  234,  236,  237,  239,  241,  242,  243,  245,
     246,  247,  248,  249,  250,  251,  252,  253,  254,  254,  255,  255,  255,  256,  256,  256,
     256,  256,  256,  256,  255,  255,  255,  254,  254,  253,  252,  251,  250,  249,  248,  247,
     246,  245,  243,  242,  241,  239,  237,  236,  234,  232,  230,  228,  226,  224,  222,  219,
     217,  215,  212,  210,  207,  204,  202,  199,  196,  193,  190,  187,  184,  181,  178,  175,
     171,  168,  165,  161,  158,  154,  150,  147,  143,  139,  136,  132,  128,  124,  120,  116,
     112,  108,  104,  100,   96,   92,   88,   83,   79,   75,   71,   66,   62,   58,   53,   49,
      44,
};

/* ------------------------------------------------------------------ */
/*  Levels: the rows at the top of the board, first row wide (8), next  */
/*  narrow (7), and so on. A digit is a colour (1 to 8), a dot is empty. */
/*  A bubble not joined to the ceiling falls when the level starts.      */
/* ------------------------------------------------------------------ */
#define LEVEL_COUNT       30
#define LEVEL_MAX_ROWS    10
static const char *const level_rows[LEVEL_COUNT][LEVEL_MAX_ROWS + 1] = {
    { "11223311", "1223311", "22331122", "2331122", "31122331", 0 },
    { "12312312", "1231231", "31231231", "2312312", "12312312", "1231231", 0 },
    { "11112222", "3333444", "11112222", "3333444", "11112222", "3333444", 0 },
    { "12341234", "1234123", "41234123", "3412341", "23412341", "2341234", "12341234", 0 },
    { "12345123", "4512345", "23451234", "5123451", "34512345", "1234512", "45123451", 0 },
    { "11.22.33", "1.22.33", "44.55.44", "4.55.44", "11.22.33", "1.22.33", 0 },
    { "12345612", "3456123", "45612345", "6123456", "12345612", "3456123", "45612345",
      "6123456", 0 },
    { "16253461", "2534162", "53416253", "4162534", "61253416", "2534162", "35416253",
      "4162534", 0 },
    { "12345671", "2345671", "34567123", "4567123", "56712345", "6712345", "71234567",
      "1234567", "23456712", 0 },
    { "12345678", "8765432", "23456781", "7654321", "34567812", "6543218", "45678123",
      "5432187", "56781234", 0 },
    /* 11 */ { "12341234", "2341234", "34123412", "4123412", "12341234", "2341234", "34123412", "4123412", 0 },
    /* 12 */ { "11111111", "1111111", "22222222", "2222222", "33333333", "3333333", "44444444", "4444444", 0 },
    /* 13 */ { "12345123", "1234512", "12345123", "1234512", "12345123", "1234512", "12345123", "1234512", 0 },
    /* 14 */ { "11223344", "1122334", "22334455", "2233445", "33445511", "3344551", "44551122", "4455112", 0 },
    /* 15 */ { "12345123", "2345123", ".451234.", ".51234.", "..2345..", "..345..", "...51...", "...1...", 0 },
    /* 16 */ { "..5135..", ".46246.", ".513513.", "4624624", "51351351", "6246246", ".351351.", ".46246.", "..1351..", 0 },
    /* 17 */ { "54444445", "4333334", "54222245", "4321234", "54211245", "4321234", "54222245", "4333334", "54444445", 0 },
    /* 18 */ { "12345612", "2345612", "34561234", "2345612", "12345612", "2345612", "34561234", "2345612", 0 },
    /* 19 */ { "12345612", "2345612", "34561234", "4.61.34", "5.12.45.", "6.23.56", "1.34.61.", "2.45.12", "3.56.23.", 0 },
    /* 20 */ { "23124554", "2336544", "23224544", "2334644", "31325665", "3136544", "11116545", "3116546", "21235654", 0 },
    /* 21 */ { "52332156", "3333447", "33666444", "3166675", "32665577", "7777772", "22553223", "6416611", 0 },
    /* 22 */ { "12345671", "3456712", "56712345", "7123456", "23456712", "4567123", "67123456", "1234567", "34567123", 0 },
    /* 23 */ { "66666666", "4444444", "43333334", "3222223", "43211234", "3222223", "43333334", "4444444", "66666666", 0 },
    /* 24 */ { "13571357", "4682468", "71357135", "2468246", "57135713", "8246824", "35713571", "6824682", "13571357", 0 },
    /* 25 */ { "14141414", "4141414", "25252525", "5252525", "36363636", "6363636", "47474747", "7474747", "14141414", 0 },
    /* 26 */ { "72446544", "6744455", "61145565", "8884776", "55514756", "6687877", "66872888", "1222555", "66555543", 0 },
    /* 27 */ { "12345671", "2345671", "3..67..3", "45...23", "567..345", "6.....5", "71....67", "..345..", "..4567..", 0 },
    /* 28 */ { "12345678", "4567812", "7.123.56", ".345.78", "567.123.", "81.345.", "3.567.12", ".781.34", "123.567.", 0 },
    /* 29 */ { "84375833", "8535556", "55538514", "1183554", "41667726", "1547778", "11221133", "8222246", "23122246", 0 },
    /* 30 */ { "11771388", "4877442", "48836681", "4544633", "82888445", "8755568", "85555255", "6743387", "27333311", 0 },
};

/* ------------------------------------------------------------------ */
/*  The mascot: a round blue bird in a red scarf, 16 x 16 pixels drawn  */
/*  three times as big. The letters are colours; a dot is see-through.  */
/*  Rows 3 and 4 (the eyes) change with its mood.                       */
/* ------------------------------------------------------------------ */
#define MASCOT_N        16
#define MASCOT_SCALE     3
#define MASCOT_EYE_ROW   3                  /* the two rows that change */
#define MOOD_NORMAL      0
#define MOOD_HAPPY       1
#define MOOD_SAD         2
#define MOOD_COUNT       3

static const char *const mascot_art[MASCOT_N] = {
    ".....BBBBBB.....",
    "...BBBBBBBBBB...",
    "..BBBBBBBBBBBB..",
    "..BBWWBBBBWWBB..",      /* 3: replaced by the mood's eye rows */
    "..BBWKBBBBKWBB..",      /* 4 */
    "..BBBBBOOBBBBB..",
    "..BBBBBOOBBBBB..",
    ".RRRRRRRRRRRRRR.",
    ".RRRRRRRRRRRRRR.",
    "..BBWWWWWWWWBB..",
    "..BBWWWWWWWWBB..",
    "..BBWWWWWWWWBB..",
    "...BBWWWWWWBB...",
    "....BBBBBBBB....",
    "...OOO....OOO...",
    "...OOO....OOO...",
};
static const char *const mascot_eyes[MOOD_COUNT][2] = {
    { "..BBWWBBBBWWBB..", "..BBWKBBBBKWBB.." },
    { "..BBKKBBBBKKBB..", "..BBBBBBBBBBBB.." },
    { "..BBWWBBBBWWBB..", "..BCWKBBBBKWCB.." },
};
static const unsigned char mascot_rgb[][4] = {
    { 'B',  40, 110, 230 },
    { 'W', 240, 240, 250 },
    { 'O', 255, 160,  30 },
    { 'K',  10,  10,  30 },
    { 'R', 230,  60,  60 },
    { 'C', 120, 225, 255 },
};
#define MASCOT_COLOURS  ((int)(sizeof mascot_rgb / sizeof mascot_rgb[0]))

#endif /* ICY_BUBBLE_CONST_H */
