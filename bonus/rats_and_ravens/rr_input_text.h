/*
 *  Rats and Ravens: the words that name buttons on the screen
 *  =========================================================
 *  Every line of text that tells the player which button to press is here
 *  and nowhere else. They match the button table in buttonsmap.h. The
 *  screen is 30 columns wide, so no line may be longer than 30 characters.
 *  Author: Thomas Dzubin.
 */
#ifndef RR_INPUT_TEXT_H
#define RR_INPUT_TEXT_H

#define INPUT_PROMPT_START      "PRESS ANY BUTTON TO START"    /* splash screen */
#define INPUT_PROMPT_CONTINUE   "PRESS ANY BUTTON"             /* death and win screens */
#define INPUT_PROMPT_RETRY      "PRESS X TO RETRY LEVEL"       /* win screen */
#define INPUT_PROMPT_QUIT       "Y = YES   ANY OTHER = NO"     /* under QUIT? */
#define INPUT_HELP_MOVE         "D-PAD MOVES, A OR UP JUMPS"   /* splash screen */
#define INPUT_HELP_PAUSE_QUIT   "X PAUSE  B LEVEL  Y QUIT"     /* splash screen */
#define INPUT_HELP_LEVEL1       "LEFT/RIGHT: 1   UP/DOWN: 10"  /* level picker */
#define INPUT_HELP_LEVEL2       "X = GO    B OR Y = CANCEL"    /* level picker */
#define INPUT_HINT_LEVEL1       "D-PAD MOVES.  A JUMPS"        /* default hint of level 1 */
#define INPUT_MSG_QUIT_HINT     "PRESS Y TO QUIT"              /* status line on the death screen */

#endif
