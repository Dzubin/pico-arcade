/* gfx.c: frame buffer drawing. Plain ISO C; the only link to the hardware
 * is pf_show() from platform.h.
 * Author: Thomas Dzubin.
 *
 * Every drawing function ends up writing numbers into the array fb below.
 * Nearly all of them are built from gfx_rect, so that is the one to read
 * first.
 */
#include <string.h>

#include "consts.h"
#include "platform.h"
#include "util.h"
#include "gfx.h"
#include "font_data.h"
#include "palette_data.h"

/* The picture being drawn, one 16 bit colour per pixel, row after row.
 * Drawing only happens inside the clip box.
 *
 * The pixel at column x, row y is fb[y * SCREEN_W + x]: each row is
 * SCREEN_W numbers long, so to get to row y we skip y whole rows. */
static unsigned short fb[SCREEN_W * SCREEN_H];

/* The clip box. Drawing outside it is ignored. */
static int clip_x0, clip_y0, clip_x1, clip_y1;

/* Set up drawing: whole screen drawable, cleared to black and shown */
void gfx_init(void)
{
    gfx_noclip();
    gfx_clear(COL_BLACK);
    gfx_present();
}

/* Hand the finished picture to the hardware layer to put on the screen */
void gfx_present(void)
{
    pf_show(fb);
}

/* Limit all drawing to a box; x1 and y1 are one past its edge */
void gfx_clip(int x0, int y0, int x1, int y1)
{
    /* The box can never be bigger than the screen */
    clip_x0 = UTIL_MAX(x0, 0);
    clip_y0 = UTIL_MAX(y0, 0);
    clip_x1 = UTIL_MIN(x1, SCREEN_W);
    clip_y1 = UTIL_MIN(y1, SCREEN_H);
}

/* Make the whole screen drawable again */
void gfx_noclip(void)
{
    clip_x0 = 0;
    clip_y0 = 0;
    clip_x1 = SCREEN_W;
    clip_y1 = SCREEN_H;
}

/* Fill the whole screen with one colour.
 * The cast to long keeps the pixel count right where int is only 16 bits */
void gfx_clear(unsigned short c)
{
    long i;

    for (i = 0; i < (long)SCREEN_W * SCREEN_H; i++) {
        fb[i] = c;
    }
}

/* One pixel, if it is inside the clip box */
void gfx_pixel(int x, int y, unsigned short c)
{
    if (x >= clip_x0 && x < clip_x1 && y >= clip_y0 && y < clip_y1) {
        fb[(long)y * SCREEN_W + x] = c;
    }
}

/* Filled rectangle. Nearly everything else on screen is drawn with this. */
void gfx_rect(int x, int y, int w, int h, unsigned short c)
{
    int x1 = x + w;             /* one past the right edge */
    int y1 = y + h;             /* one past the bottom edge */
    int xx;
    int yy;
    unsigned short *p;          /* points into the frame buffer */

    /* Trim the rectangle to the clip box first, so the loops below need no
     * test per pixel */
    if (x < clip_x0) {
        x = clip_x0;
    }
    if (y < clip_y0) {
        y = clip_y0;
    }
    if (x1 > clip_x1) {
        x1 = clip_x1;
    }
    if (y1 > clip_y1) {
        y1 = clip_y1;
    }
    /* Nothing is left inside the box: nothing to draw */
    if (x >= x1 || y >= y1) {
        return;
    }
    /* Fill it one screen row at a time; p points at the start of that row */
    for (yy = y; yy < y1; yy++) {
        p = fb + (long)yy * SCREEN_W;
        /* Colour each pixel along this row */
        for (xx = x; xx < x1; xx++) {
            p[xx] = c;
        }
    }
}

/* A hollow rectangle t pixels thick: top, bottom, left and right bars */
void gfx_frame(int x, int y, int w, int h, int t, unsigned short c)
{
    gfx_rect(x, y, w, t, c);                    /* top bar */
    gfx_rect(x, y + h - t, w, t, c);            /* bottom bar */
    gfx_rect(x, y + t, t, h - 2 * t, c);        /* left bar, between them */
    gfx_rect(x + w - t, y + t, t, h - 2 * t, c); /* right bar */
}

/* A horizontal line w pixels long: a rectangle one pixel high */
void gfx_hline(int x, int y, int w, unsigned short c)
{
    gfx_rect(x, y, w, 1, c);
}

/* A vertical line h pixels long: a rectangle one pixel wide */
void gfx_vline(int x, int y, int h, unsigned short c)
{
    gfx_rect(x, y, 1, h, c);
}

/* Bresenham's line: err tracks how far the drawn pixels have drifted from
 * the true line, using whole numbers only */
void gfx_line(int x0, int y0, int x1, int y1, unsigned short c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;      /* distance across */
    int dy = y1 > y0 ? y0 - y1 : y1 - y0;      /* minus the height */
    int sx = x0 < x1 ? 1 : -1;                 /* which way to step across */
    int sy = y0 < y1 ? 1 : -1;                 /* and which way to step down */
    int err = dx + dy;
    int e2;

    /* One pixel per pass until the far end is reached */
    for (;;) {
        gfx_pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        e2 = 2 * err;
        /* Far enough off to move one pixel across */
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        /* and far enough off to move one pixel down or up */
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* A filled oval with its centre at cx, cy; rx and ry are the half width and
 * half height */
void gfx_ellipse(int cx, int cy, int rx, int ry, unsigned short c)
{
    int dy;                     /* row above or below the centre */
    long lim;                   /* the half width squared */
    int dx;                     /* the half width of this row */

    if (rx <= 0 || ry <= 0) {
        return;
    }
    /* One horizontal strip for each row, its half width from the ellipse
     * equation x*x/(rx*rx) + y*y/(ry*ry) = 1 */
    for (dy = -ry; dy <= ry; dy++) {
        lim = (long)rx * rx * ((long)ry * ry - (long)dy * dy) / ((long)ry * ry);
        dx = (int)util_isqrt(lim);
        gfx_rect(cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}

/* A filled circle is an oval with equal radii */
void gfx_disc(int cx, int cy, int r, unsigned short c)
{
    gfx_ellipse(cx, cy, r, r, c);
}

/* Circle outline by the midpoint method */
void gfx_ring(int cx, int cy, int r, unsigned short c)
{
    int x = r;
    int y = 0;
    int err = 1 - r;            /* how far the point is from the true circle */

    /* Work out one eighth of the circle and mirror it into the other seven */
    while (x >= y) {
        gfx_pixel(cx + x, cy + y, c);
        gfx_pixel(cx - x, cy + y, c);
        gfx_pixel(cx + x, cy - y, c);
        gfx_pixel(cx - x, cy - y, c);
        gfx_pixel(cx + y, cy + x, c);
        gfx_pixel(cx - y, cy + x, c);
        gfx_pixel(cx + y, cy - x, c);
        gfx_pixel(cx - y, cy - x, c);
        y++;
        /* Still close enough: go on in the same column */
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            /* Drifted too far out: step one column in */
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

/* One row of a character's 8 by 8 shape, a bit per pixel */
unsigned char gfx_glyph_row(char ch, int row)
{
    int code = (unsigned char)ch;

    /* The font holds capitals only, so small letters borrow them (a small
     * letter's code is 32 more than its capital's) */
    if (code >= 'a' && code <= 'z') {
        code -= 32;
    }
    /* Characters outside the font come out blank */
    if (code < FONT_FIRST || code > FONT_LAST || row < 0 || row > 7) {
        return 0;
    }
    return font_rows[code - FONT_FIRST][row];
}

/* One character, scale times the size of the 8 by 8 font */
void gfx_char(int x, int y, char ch, int scale, unsigned short c)
{
    int row;
    int col;
    unsigned char bits;         /* eight pixels of one row, one bit each */

    /* Each set bit becomes a square of scale by scale pixels; 0x80 is the
     * leftmost pixel */
    for (row = 0; row < 8; row++) {
        bits = gfx_glyph_row(ch, row);
        /* A blank row needs no drawing */
        if (bits == 0) {
            continue;
        }
        /* Test the eight bits from left to right: 0x80 >> col moves a single
         * one along them, and "&" shows whether that bit is set */
        for (col = 0; col < 8; col++) {
            if (bits & (0x80 >> col)) {
                gfx_rect(x + col * scale, y + row * scale, scale, scale, c);
            }
        }
    }
}

/* A string of characters starting at x, y */
void gfx_text(int x, int y, const char *s, int scale, unsigned short c)
{
    /* Characters are all 8 pixels wide before scaling. A string ends with a
     * zero byte, so the loop runs until *s is zero. */
    while (*s) {
        gfx_char(x, y, *s, scale, c);
        x += 8 * scale;
        s++;
    }
}

/* Text with a black shadow underneath, to read on any background */
void gfx_text_sh(int x, int y, const char *s, int scale, unsigned short c)
{
    /* The shadow is pushed further out for bigger text */
    int off = scale > 1 ? scale / 2 + 1 : 1;

    gfx_text(x + off, y + off, s, scale, COL_BLACK);    /* shadow first */
    gfx_text(x, y, s, scale, c);                        /* then the text */
}

/* How many pixels wide a string is when drawn */
int gfx_text_w(const char *s, int scale)
{
    return (int)strlen(s) * 8 * scale;
}

/* Text centred across the screen: the space left over is split in two */
void gfx_text_c(int y, const char *s, int scale, unsigned short c)
{
    gfx_text((SCREEN_W - gfx_text_w(s, scale)) / 2, y, s, scale, c);
}

/* The same, with a shadow */
void gfx_text_c_sh(int y, const char *s, int scale, unsigned short c)
{
    gfx_text_sh((SCREEN_W - gfx_text_w(s, scale)) / 2, y, s, scale, c);
}

/* The largest text size, up to maxscale, that fits across the screen */
int gfx_fit_scale(const char *s, int maxscale)
{
    int scale = maxscale;

    /* Step the size down until the text fits with a small margin */
    while (scale > 1 && gfx_text_w(s, scale) > SCREEN_W - 8) {
        scale--;
    }
    return scale;
}

/* The colour for a letter in a sprite picture, or -1 for see-through */
int gfx_sprite_colour(char key)
{
    int i;

    /* A dot or a space is a hole in the picture */
    if (key == '.' || key == ' ') {
        return -1;
    }
    /* Look the letter up in the palette table */
    for (i = 0; i < SPRITE_PALETTE_SIZE; i++) {
        if (sprite_palette[i].key == key) {
            return (int)sprite_palette[i].colour;
        }
    }
    return -1;
}

/* Draw a sprite picture at x, y, optionally enlarged, mirrored or recoloured.
 * Each character of the picture becomes a scale by scale square. */
void gfx_sprite_ex(const Sprite *s, int x, int y, int scale, int flip,
                   char from, unsigned short to)
{
    int r;                      /* row of the picture */
    int c;                      /* column of the picture */
    int col;                    /* colour of this pixel, or -1 for none */
    char key;                   /* the palette letter of this pixel */

    /* Nothing to do when the sprite is wholly outside the clip box */
    if (x >= clip_x1 || y >= clip_y1 || x + s->w * scale <= clip_x0 ||
        y + s->h * scale <= clip_y0) {
        return;
    }
    /* Walk the picture's rows and columns; flip reads each row backwards to
     * face the other way */
    for (r = 0; r < s->h; r++) {
        /* Each pixel across this row of the picture */
        for (c = 0; c < s->w; c++) {
            key = s->rows[r][flip ? s->w - 1 - c : c];
            /* One palette letter can be swapped for another colour, for
             * recolouring a sprite */
            if (from != 0 && key == from) {
                col = (int)to;
            } else {
                col = gfx_sprite_colour(key);
            }
            /* A negative colour means see-through */
            if (col >= 0) {
                gfx_rect(x + c * scale, y + r * scale, scale, scale,
                         (unsigned short)col);
            }
        }
    }
}

/* A plain sprite: no colour swap */
void gfx_sprite(const Sprite *s, int x, int y, int scale, int flip)
{
    gfx_sprite_ex(s, x, y, scale, flip, 0, 0);
}

/* Draws a small grid of palette numbers, each as a cell by cell block; the
 * painting game's canvas */
void gfx_cells(const unsigned char *idx, int w, int h, int cell,
               const unsigned short *palette, int ox, int oy)
{
    int cx;                     /* grid column */
    int cy;                     /* grid row */
    int px;
    int py;
    unsigned short col;         /* colour of the cell being drawn */
    unsigned short *p;

    /* Every cell of the grid, */
    for (cy = 0; cy < h; cy++) {
        /* Each grid cell along this row */
        for (cx = 0; cx < w; cx++) {
            /* idx holds a palette number for each cell, row after row */
            col = palette[idx[cy * w + cx]];
            /* and every screen row inside that cell */
            for (py = 0; py < cell; py++) {
                int yy = oy + cy * cell + py;

                /* Rows outside the clip box are skipped */
                if (yy < clip_y0 || yy >= clip_y1) {
                    continue;
                }
                p = fb + (long)yy * SCREEN_W;
                /* Every pixel across the cell */
                for (px = 0; px < cell; px++) {
                    int xx = ox + cx * cell + px;

                    if (xx >= clip_x0 && xx < clip_x1) {
                        p[xx] = col;
                    }
                }
            }
        }
    }
}

/* Darken or brighten a colour: split the 5, 6 and 5 bit parts of red, green
 * and blue, scale each and put them back. pct 50 is half as bright. */
unsigned short gfx_shade(unsigned short c, int pct)
{
    int r = (c >> 11) & 31;     /* the top five bits */
    int g = (c >> 5) & 63;      /* the middle six bits */
    int b = c & 31;             /* the bottom five bits */

    r = r * pct / 100;
    g = g * pct / 100;
    b = b * pct / 100;
    return (unsigned short)((r << 11) | (g << 5) | b);
}
