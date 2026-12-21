/* player.h: the name the games are played under, chosen from a short list.
 * Text shown on screen may use PLAYER_MARK where the name belongs.
 * Portable ISO C.
 * Author: Thomas Dzubin.
 *
 * For example a game's help line "CATCH THE LETTERS OF @" is passed through
 * player_text(), which swaps the @ for the chosen name.
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "gfx.h"

#define PLAYER_MARK         '@'     /* stands for the name in a string */
#define PLAYER_MAX_LEN      6       /* longest name */
#define PLAYER_LONG         5       /* this many letters or more is long */
#define PLAYER_TEXT_MAX     32      /* room for a line with the name in it */
#define PLAYER_FALLBACK     "PLAYER"    /* for a name with no letters */

/* Move to the next name (dir 1) or the one before (dir -1) */
void player_step(int dir);

/* The chosen name (capitals only) and how long it is */
const char *player_name(void);
int player_length(void);

/* Letter i of the name, going round again past the end */
char player_letter(int i);

/* Writes the different letters of the name, in the order they appear, to
 * out (PLAYER_MAX_LEN + 1 chars) and returns how many there are */
int player_letters(char *out);

/* Copies s to out (PLAYER_TEXT_MAX chars) with the name in place of each
 * PLAYER_MARK, and returns out */
const char *player_text(char *out, const char *s);

/* The running figure that goes with the name; frame is 0 or 1 */
const Sprite *player_sprite(int frame);

#endif
