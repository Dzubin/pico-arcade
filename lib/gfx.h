/* gfx.h: frame buffer drawing (portable ISO C). Everything is drawn into
 * memory; gfx_present() hands the picture to the hardware layer.
 * Author: Thomas Dzubin.
 *
 * For a beginner: the "frame buffer" is a block of memory holding the whole
 * 240 by 240 picture, one number for each pixel. Games draw into it with the
 * functions below (rectangles, text, sprites) and nothing shows on the screen
 * until gfx_present() sends the finished picture to the display. That way the
 * player never sees a half drawn frame.
 *
 * All positions are in pixels. x counts from the left edge (0 to 239) and y
 * counts DOWN from the top edge (0 to 239). Colours are 16 bit RGB565 numbers
 * (see RGB565 and the COL_ names in consts.h).
 */
#ifndef GFX_H
#define GFX_H

/* A picture drawn from rows of text. A dot is see-through; any other
 * character is looked up in the sprite palette (sprite_data.h). For example
 * the row "..RR.." is two clear pixels, two of the colour called R, then two
 * clear pixels. "rows" points at an array of such strings, one for each row
 * of the picture. */
typedef struct {
    unsigned char w;            /* width in pixels */
    unsigned char h;            /* height in pixels */
    const char *const *rows;    /* h strings, each w characters long */
} Sprite;

/* Start up: no clip box, a black screen */
void gfx_init(void);
/* Send the finished picture to the screen */
void gfx_present(void);

/* Drawing is limited to x0 <= x < x1 and y0 <= y < y1. Anything outside
 * the box is simply not drawn; gfx_noclip() makes the whole screen drawable
 * again. */
void gfx_clip(int x0, int y0, int x1, int y1);
void gfx_noclip(void);

/* Basic shapes. w and h are width and height; t is the line thickness. */
void gfx_clear(unsigned short c);
void gfx_pixel(int x, int y, unsigned short c);
void gfx_rect(int x, int y, int w, int h, unsigned short c);
void gfx_frame(int x, int y, int w, int h, int t, unsigned short c);
void gfx_hline(int x, int y, int w, unsigned short c);
void gfx_vline(int x, int y, int h, unsigned short c);
void gfx_line(int x0, int y0, int x1, int y1, unsigned short c);
void gfx_ellipse(int cx, int cy, int rx, int ry, unsigned short c);
void gfx_disc(int cx, int cy, int r, unsigned short c);
void gfx_ring(int cx, int cy, int r, unsigned short c);

/* Text, upper case letters, digits and a little punctuation. scale 1 is the
 * 8 by 8 pixel font, scale 2 doubles it, and so on. The _sh forms add a black
 * shadow, the _c forms centre the text across the screen at row y, and
 * gfx_text_w says how wide a string will be. */
void gfx_char(int x, int y, char ch, int scale, unsigned short c);
void gfx_text(int x, int y, const char *s, int scale, unsigned short c);
void gfx_text_sh(int x, int y, const char *s, int scale, unsigned short c);
int gfx_text_w(const char *s, int scale);
void gfx_text_c(int y, const char *s, int scale, unsigned short c);
void gfx_text_c_sh(int y, const char *s, int scale, unsigned short c);

/* Biggest scale (up to maxscale) at which s fits across the screen */
int gfx_fit_scale(const char *s, int maxscale);

/* One row of a glyph, the top bit is the left pixel */
unsigned char gfx_glyph_row(char ch, int row);

/* Sprites; flip mirrors left to right; the swap form paints every pixel
 * of the key "from" in the colour "to" (from 0 swaps nothing) */
void gfx_sprite(const Sprite *s, int x, int y, int scale, int flip);
void gfx_sprite_ex(const Sprite *s, int x, int y, int scale, int flip,
                   char from, unsigned short to);
int gfx_sprite_colour(char key);

/* Draw a grid of palette indexes, each cell a cell by cell square */
void gfx_cells(const unsigned char *idx, int w, int h, int cell,
               const unsigned short *palette, int ox, int oy);

/* The colour c at pct percent of its brightness */
unsigned short gfx_shade(unsigned short c, int pct);

#endif
