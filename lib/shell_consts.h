/* shell_consts.h: text and layout of the screens around the games
 * (splash, menu, help card, result), the battery message and the idle
 * time. Author: Thomas Dzubin.
 */
#ifndef SHELL_CONSTS_H
#define SHELL_CONSTS_H

#include "consts.h"

/* Program flow. Times are in frames (30 frames are one second) unless said
 * otherwise. */
#define SPLASH_FRAMES   120     /* four seconds, then on to the menu */
/* The presses that unlock the name choice on the title screen, oldest first */
#define SPLASH_UNLOCK_LEN   3
#define SPLASH_UNLOCK_KEYS  { BTN_DOWN, BTN_DOWN, BTN_LEFT }
/* A second combination, for the program handed to shell_set_secret() */
#define SPLASH_SECRET_LEN   4
#define SPLASH_SECRET_KEYS  { BTN_UP, BTN_UP, BTN_RIGHT, BTN_UP }
/* Presses remembered: as many as the longer combination */
#define SPLASH_KEY_HISTORY  4
#define RESULT_LOCK     30      /* frames before a result screen takes input */
#define MAX_GAMES       64      /* most games the menu can hold */

/* Splash screen text */
#define TXT_TITLE_1     "@"         /* @ is the chosen name */
#define TXT_TITLE_2     "ARCADE"
#define TXT_CREDIT_1    "A GAME COLLECTION"
#define TXT_CREDIT_2    "WRITTEN BY"
#define TXT_CREDIT_3    "THOMAS DZUBIN"
#define TXT_CREDIT_4    "FOR @"
#define TXT_PRESS_A     "PRESS A"
#define TXT_PICK_NAME   "< >  CHANGE NAME"    /* Left and Right */

/* Splash screen layout */
#define SPLASH_TITLE_Y      20
#define SPLASH_TITLE_SCALE  7
#define SPLASH_SUB_Y        86
#define SPLASH_SUB_SCALE    4
#define SPLASH_INFO_Y       126
#define SPLASH_BY_Y         142
#define SPLASH_NAME_Y       162
#define SPLASH_FOR_Y        190
#define SPLASH_PRESS_Y      218
#define SPLASH_MIN          15  /* frames before A skips the splash */
#define SPLASH_PICK_Y       5

/* Title colours, used one after another. The six colours are listed in a
 * brace list so they can fill an array. */
#define RAINBOW_N           6
#define RAINBOW { COL_RED, COL_ORANGE, COL_YELLOW, COL_LIME, COL_CYAN, \
                  COL_MAGENTA }

/* Menu text and layout */
#define MENU_ARROW_L_X  16
#define MENU_ARROW_R_X  200
#define MENU_ARROW_Y    100
#define MENU_DOT_STEP   16
#define MENU_SOUND_Y    0
#define TXT_SOUND_ON    "B SOUND ON"
#define TXT_SOUND_OFF   "B SOUND OFF"
#define TXT_MENU_TITLE  "X TITLE"
#define MENU_TITLE_Y    8
/* A long name is smaller, to stay clear of the corner labels */
#define MENU_LONG_Y     12
#define MENU_SUB_Y      44
#define MENU_ICON_X     72
#define MENU_ICON_Y     68
#define MENU_ICON_SIZE  96
#define MENU_NAME_Y     172
#define MENU_DOTS_Y     203
#define MENU_DOT_ROW    11      /* gap between the two rows of dots */
#define MENU_PER_ROW    12
#define MENU_HINT_Y     222
#define MENU_STARS      24

/* Battery message thresholds and where the icon goes. The warning starts
 * below BAT_LOW_PCT (consts.h) and stops at BAT_OK_PCT, a little higher, so
 * it does not flicker on and off. */
#define BAT_OK_PCT          30      /* the message goes away at this level */
#define BAT_POLL_FRAMES     30
#define BAT_SMOOTH          4       /* each reading counts for a quarter */
#define BAT_ICON_X          2
#define BAT_ICON_Y          226
#define BAT_TEXT_X          30
#define BAT_TEXT_Y          229

/* Low battery message. On the menu and cards it is a box; in a game it is
 * a one line strip along the top that cycles through the three lines. */
#define TXT_LOW_LINES       { "CHARGE ME!", "PLUG ME IN.", "USB-C" }
#define LOW_BOX_X           8
#define LOW_BOX_Y           70
#define LOW_BOX_W           224
#define LOW_BOX_H           100
#define LOW_LINE_Y          { 82, 108, 134 }
#define LOW_LINE_SCALE      { 2, 2, 3 }
#define LOW_CYCLE_MENU      150     /* frames between showings */
#define LOW_CYCLE_PLAY      360
#define LOW_SHOW            90      /* frames the message stays up */
#define LOW_STRIP_H         22
#define LOW_STRIP_Y         6

/* No button for this long (in milliseconds: ten minutes): screen off until a
 * button is pressed */
#define IDLE_OFF_MS         600000UL

/* Help card text and layout */
#define TXT_HELP_START  "A START"
#define TXT_HELP_MENU   "Y MENU"
#define TXT_HELP_TITLE  "Y TITLE"   /* when there is no menu */
#define HELP_NAME_Y     16
#define HELP_LINE_Y     72
#define HELP_LINE_STEP  32
#define HELP_BEST_Y     158         /* the best score so far, if any */
#define HELP_START_Y    182
#define HELP_MENU_Y     208

/* Result screen text and layout. The top three of the game are listed, each
 * row showing its place, the name and the score. */
#define TXT_WIN_1       "WELL DONE"
#define TXT_LOSE_1      "NICE TRY"
#define TXT_RES_NAME    "@!"
#define TXT_AGAIN       "A PLAY AGAIN"
#define TXT_TO_MENU     "Y MENU"
#define TXT_NEW_BEST    "NEW BEST!"
#define TXT_TOP_NEW     "TOP 3!"    /* flashes when this round got in */
#define TXT_TOP         "TOP 3"
#define TXT_NO_NAME     "---"       /* an empty row */
#define RES_LINE1_Y     14
#define RES_NAME_Y      42
#define RES_SCORE_Y     90
#define RES_HEAD_Y      112
#define RES_ROW_Y       132         /* the first row of the list */
#define RES_ROW_STEP    20
#define RES_RANK_X      12
#define RES_NAME_X      44
#define RES_SCORE_RIGHT 228         /* scores end here, lined up on the right */
#define RES_AGAIN_Y     196
#define RES_MENU_Y      216
#define RES_CONFETTI    40

/* Clearing the saved scores. Y on the title screen opens this question; Y on
 * it clears every list, A, B or X gives up. The buttons are ignored for the
 * first CLEAR_LOCK frames so that two quick taps of Y cannot clear anything. */
#define CLEAR_LOCK      15
#define TXT_CLEAR_1     "CLEAR"
#define TXT_CLEAR_2     "HIGH SCORES?"
#define TXT_CLEAR_3     "ERASE ALL THE"
#define TXT_CLEAR_4     "TOP 3 LISTS."
#define TXT_CLEAR_YES   "Y  YES, CLEAR"
#define TXT_CLEAR_NO    "A B X  NO"
#define TXT_CLEAR_DONE  "SCORES CLEARED"
#define CLEAR_1_Y       34
#define CLEAR_2_Y       84
#define CLEAR_3_Y       126
#define CLEAR_4_Y       146
#define CLEAR_YES_Y     182
#define CLEAR_NO_Y      210
#define CLEAR_DONE_Y    112
#define CLEAR_DONE_SHOW 60          /* frames "cleared" stays up */

/* The screen with the top three of one game, reached by Y on the menu */
#define TXT_MENU_SCORES "Y SCORES"
#define MENU_SCORES_X   100         /* between the two corner labels */
#define TXT_SCORES_HEAD "HIGH SCORES"
#define TXT_SCORES_BACK "Y BACK"
#define SCORES_HEAD_Y   64
#define SCORES_ROW_Y    100
#define SCORES_ROW_STEP 32
#define SCORES_BACK_Y   208
#define SCORES_LOCK     5           /* frames before a button goes back */

#endif
