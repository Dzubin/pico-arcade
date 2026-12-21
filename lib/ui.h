/* ui.h: small drawing helpers shared by the games (status line, burst
 * effects, letter tiles, balloons, clouds). Portable ISO C.
 * Author: Thomas Dzubin.
 *
 * The "status line" is the 24 pixel strip along the bottom of the screen
 * where a game shows its score, time or lives. The play area is the rest.
 */
#ifndef UI_H
#define UI_H

/* Burst effects: little coloured squares that fly out and fall. A game
 * clears them at the start of a round, starts a burst when something pops,
 * and calls fx_step once a frame to move and draw them. */
void fx_clear(void);
void fx_burst(int x, int y, unsigned short col, int n);
void fx_step(void);

/* The status line along the bottom of the screen: call ui_strip_begin first
 * to draw the empty strip, then add what the game needs on top of it */
void ui_strip_begin(void);
void ui_strip_score(int score);
/* A star and the score, for when the word SCORE would not leave room */
void ui_strip_points(int score);
void ui_strip_text(int x, const char *s, unsigned short col);
/* Draws a clock and the seconds; returns the x where the block starts */
int ui_strip_time(int seconds);
/* Draws n hearts ending at x = right */
void ui_strip_hearts(int n, int right);

/* A box with one big letter in the middle */
void ui_tile(int x, int y, int w, int h, unsigned short fill,
             unsigned short edge, char ch, int scale, unsigned short fg);

/* The letters of the name in a row; letters before progress are done */
void ui_name_boxes(int y, int scale, int progress, int tick);

/* Numbered answer boxes in a row. sel is the chosen box. When reveal is
 * not zero the correct box turns green and a wrong choice turns orange. */
void ui_choices(int y, int n, const int *vals, int sel, int reveal,
                int correct, int tick);

/* The largest text scale up to max at which s fits across the screen, edge
 * to edge (gfx_fit_scale keeps a margin) */
int ui_wide_scale(const char *s, int max);

/* A battery picture 24 by 12 with its fill from pct (0 to 100, or -1 when
 * unknown); a lightning bolt on it while charging */
void ui_battery(int x, int y, int pct, int charging);

/* Scenery and a balloon with a letter on it */
void ui_cloud(int x, int y);
void ui_balloon(int cx, int cy, unsigned short col, char ch);

#endif
