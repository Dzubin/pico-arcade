/* consts.h: constants shared by the whole program (screen, colours,
 * buttons, tune numbers, status line positions).
 * Author: Thomas Dzubin. Menu text and layout are in shell_consts.h, the
 * tunables of each game in its own header, pin numbers with each
 * platform, and the data tables in the headers whose names end in _data.
 *
 * For a beginner: a line that starts with #define gives a name to a number or
 * a piece of text. Before the program is compiled, every use of the name is
 * replaced by what follows it. Names like SCREEN_W make the code readable
 * (and one change here changes it everywhere), instead of the same number
 * 240 being repeated in many places.
 */
#ifndef CONSTS_H
#define CONSTS_H

/* Screen and timing */
#define SCREEN_W        240     /* the picture is always 240 pixels wide... */
#define SCREEN_H        240     /* ...and 240 pixels high */
#define PLAY_W          240
#define PLAY_H          216     /* play area; the status line is below it */
#define STATUS_Y        216     /* the status line starts at this row */
#define STATUS_H        24      /* and is this many rows high */
#define FPS             30      /* frames drawn every second */
#define FRAME_MS        33      /* so each frame lasts about 33 milliseconds */

/* 16 bit colour, five bits red, six green, five blue.
 *
 * A pixel is one 16 bit number laid out as RRRRRGGGGGGBBBBB. The macro takes
 * ordinary 0 to 255 amounts and squeezes each down to fit its bits:
 *   (r & 0xF8) << 8   keep the top 5 bits of red, move them to the top
 *   (g & 0xFC) << 3   keep the top 6 bits of green, move them to the middle
 *   (b & 0xFF) >> 3   take the top 5 bits of blue, move them to the bottom
 * and "|" joins the three parts into one number. Green gets the extra bit
 * because the eye is most sensitive to it. */
#define RGB565(r, g, b) ((unsigned short)((((r) & 0xF8) << 8) | \
                         (((g) & 0xFC) << 3) | (((b) & 0xFF) >> 3)))

/* The colours used by the games, as red, green and blue amounts. Dim greys
 * are avoided on purpose: they are hard to see on the small screens. */
#define COL_BLACK       RGB565(0, 0, 0)
#define COL_WHITE       RGB565(255, 255, 255)
#define COL_RED         RGB565(255, 40, 40)
#define COL_ORANGE      RGB565(255, 150, 0)
#define COL_YELLOW      RGB565(255, 235, 0)
#define COL_LIME        RGB565(130, 235, 0)
#define COL_GREEN       RGB565(0, 190, 60)
#define COL_GRASS       RGB565(40, 200, 70)
#define COL_TEAL        RGB565(0, 140, 140)
#define COL_CYAN        RGB565(0, 230, 240)
#define COL_SKY         RGB565(90, 190, 255)
#define COL_BLUE        RGB565(40, 90, 255)
#define COL_NAVY        RGB565(10, 10, 70)
#define COL_PURPLE      RGB565(150, 60, 230)
#define COL_MAGENTA     RGB565(255, 0, 200)
#define COL_PINK        RGB565(255, 130, 190)
#define COL_BROWN       RGB565(150, 80, 20)
#define COL_PEACH       RGB565(255, 200, 150)
#define COL_GOLD        RGB565(255, 200, 0)
#define COL_CREAM       RGB565(255, 250, 200)

/* Logical buttons, as returned by pf_buttons(). Each button is one bit of a
 * number (1, 2, 4, 8, 16, ...), so any mix of buttons held at once fits in a
 * single number: LEFT and A together is 0x04 + 0x10 = 0x14. 0x means the
 * number is written in hexadecimal. */
#define BTN_UP          0x01
#define BTN_DOWN        0x02
#define BTN_LEFT        0x04
#define BTN_RIGHT       0x08
#define BTN_A           0x10
#define BTN_B           0x20
#define BTN_X           0x40
#define BTN_Y           0x80
#define BTN_DIRS        (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)  /* any */
#define BTN_FACE        (BTN_A | BTN_B | BTN_X | BTN_Y)

/* Auto repeat of the direction buttons, in frames: hold a direction and
 * after REPEAT_DELAY frames it counts as pressed again every REPEAT_RATE
 * frames, like a key on a keyboard */
#define REPEAT_DELAY    10
#define REPEAT_RATE     4

/* Hold all four face buttons this many frames to go back to the loader
 * (60 frames is two seconds) */
#define LOADER_HOLD     60

/* Tune numbers (the data is in tune_data.h). An enum gives each name the
 * next whole number, starting at 0, so SND_BLIP is 0, SND_SELECT is 1 and so
 * on. SND_COUNT comes last, so it equals how many tunes there are. */
enum {
    SND_BLIP, SND_SELECT, SND_POP, SND_GOOD, SND_BAD, SND_WIN, SND_LOSE,
    SND_JUMP, SND_PAD_A, SND_PAD_L, SND_PAD_E, SND_PAD_X, SND_SHOOT,
    SND_HIT, SND_FLIP, SND_MATCH, SND_STEP, SND_STAMP, SND_START,
    SND_LETTER, SND_FANFARE, SND_OUCH, SND_MISS, SND_TICK,
    SND_COUNT
};

/* Game results returned by a game's step function */
#define GAME_RUN        0       /* still playing: call step again */
#define GAME_WIN        1       /* the round was won */
#define GAME_OVER       2       /* the round was lost */

/* Status line positions shared by several games (x positions in pixels
 * across the strip below the play area) */
#define STRIP_PAD_X     4
#define STRIP_MSG_X     6
#define STRIP_NEXT_X    4
#define STRIP_COUNT_X   108
#define STRIP_SWATCH_X  4
#define STRIP_STAMP_X   32
#define STRIP_HINT_X    112

/* The battery picture turns orange below this, and the shell nags */
#define BAT_LOW_PCT         25

#endif
