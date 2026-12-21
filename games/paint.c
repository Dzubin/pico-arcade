/* paint.c: a paint pad with letter stamps. The picture is
 * kept as a grid of two by two pixel cells, one palette index per cell.
 * Author: Thomas Dzubin.
 *
 * The picture is stored as numbers, not pixels: each cell holds the number
 * of a colour in the palette (0 is white). That takes one byte a cell instead
 * of two, and gfx_cells() turns the numbers back into colours when drawing.
 * This is also called an "indexed" or "palette" picture.
 */
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "paint.h"

static void paint_start(void);
static int paint_step(void);
static void paint_icon(int x, int y);

const Game game_paint = {
    NAME_PAINT, COL_MAGENTA, { HELP_PAINT_1, HELP_PAINT_2, HELP_PAINT_3 },
    paint_start, paint_step, paint_icon
};

static const unsigned short palette[PT_NCOL] = PT_COLS;
static char letters[PLAYER_MAX_LEN + 1];    /* one stamp for each */
static int num_letters;

/* The picture, one palette number per cell; then the brush, its colour and
 * stamp */
static unsigned char canvas[PT_CW * PT_CH];
static int cx;                  /* the brush position, in cells */
static int cy;
static int colour;              /* the chosen palette number */
static int stamp;               /* 0 dot, 1.. the letters, then star, heart */
/* How long B has been held, and whether that hold already cleared the page */
static int hold_b;
static int b_used;
static int move_hold;           /* frames a direction has been held */
static int tick;

/* Colour one cell, ignoring anything off the canvas */
static void plot(int x, int y, int col)
{
    if (x >= 0 && x < PT_CW && y >= 0 && y < PT_CH) {
        canvas[y * PT_CW + x] = (unsigned char)col;
    }
}

/* A letter at the given cell, each pixel of the glyph PT_GLYPH_SCALE cells */
static void stamp_letter(int x0, int y0, char ch, int col)
{
    int r;
    int c;
    int a;
    int b;

    /* Go through the 8 by 8 bits of the letter */
    for (r = 0; r < 8; r++) {
        /* Each pixel across this row of the letter */
        for (c = 0; c < 8; c++) {
            if (gfx_glyph_row(ch, r) & (0x80 >> c)) {
                /* A set bit becomes a small square of cells */
                for (a = 0; a < PT_GLYPH_SCALE; a++) {
                    for (b = 0; b < PT_GLYPH_SCALE; b++) {
                        plot(x0 + c * PT_GLYPH_SCALE + a,
                             y0 + r * PT_GLYPH_SCALE + b, col);
                    }
                }
            }
        }
    }
}

/* Copy a sprite picture on to the canvas */
static void stamp_sprite(const Sprite *s, int x0, int y0)
{
    int r;
    int c;
    int a;
    int b;
    int k;
    int found;
    int i;

    /* For each pixel of the sprite */
    for (r = 0; r < s->h; r++) {
        /* See-through pixels leave the canvas as it was */
        for (c = 0; c < s->w; c++) {
            k = gfx_sprite_colour(s->rows[r][c]);
            if (k < 0) {
                continue;
            }
            /* Find the nearest palette colour for this picture colour */
            found = 1;
            /* Look for this exact colour in the palette; entry 1 is the
             * fallback */
            for (i = 0; i < PT_NCOL; i++) {
                if (palette[i] == (unsigned short)k) {
                    found = i;
                    break;
                }
            }
            /* and fill the matching block of cells */
            for (a = 0; a < PT_SPRITE_SCALE; a++) {
                for (b = 0; b < PT_SPRITE_SCALE; b++) {
                    plot(x0 + c * PT_SPRITE_SCALE + a,
                         y0 + r * PT_SPRITE_SCALE + b, found);
                }
            }
        }
    }
}

/* Put down whatever the brush is set to: dot, letter, star or heart */
static void do_stamp(void)
{
    int a;
    int b;

    if (stamp == 0) {
        /* A round dot: the cells within the radius of the centre. A cell is
         * inside when a*a + b*b (its distance squared) is small enough. */
        for (a = -PT_DOT_R; a <= PT_DOT_R; a++) {
            for (b = -PT_DOT_R; b <= PT_DOT_R; b++) {
                if (a * a + b * b <= PT_DOT_R * PT_DOT_R + 1) {
                    plot(cx + a, cy + b, colour);
                }
            }
        }
    } else if (stamp <= num_letters) {
        /* One of the letters of the name, centred on the brush */
        stamp_letter(cx - 8, cy - 8, letters[stamp - 1], colour);
    } else if (stamp == num_letters + 1) {
        stamp_sprite(&spr_star, cx - 12, cy - 12);
    } else {
        stamp_sprite(&spr_heart, cx - 11, cy - 9);
    }
}

/* Wipe the canvas and write the name across the top */
static void new_page(void)
{
    static const int cols[PLAYER_MAX_LEN] = PT_TITLE_COLS;
    int n = player_length();
    int x = (PT_CW - ((n - 1) * PT_TITLE_STEP + 16)) / 2;    /* centred */
    int i;

    memset(canvas, 0, sizeof(canvas));      /* every cell back to white */
    /* One letter at a time, each in its own colour */
    for (i = 0; i < n; i++) {
        stamp_letter(x + i * PT_TITLE_STEP, PT_TITLE_Y, player_letter(i),
                     cols[i]);
    }
}

/* Set up a fresh picture */
static void paint_start(void)
{
    cx = PT_CW / 2;
    cy = PT_CH / 2;
    colour = 1;
    stamp = 0;
    hold_b = 0;
    b_used = 0;
    num_letters = player_letters(letters);  /* each different letter once */
    move_hold = 0;
    tick = 0;
    new_page();
}

/* One frame of the game */
static int paint_step(void)
{
    int speed;
    int moved = 0;
    int w;                      /* size of the stamp, in cells */
    int h;
    int sx;                     /* the stamp's top left, in screen pixels */
    int sy;
    int star;
    char buf[8];
    unsigned short edge_a;      /* the two colours of the flashing box */
    unsigned short edge_b;

    tick++;
    /* The longer a direction is held the faster the brush moves */
    if (inp_held & BTN_DIRS) {
        move_hold++;
    } else {
        move_hold = 0;
    }
    speed = 1 + move_hold / PT_ACCEL_FRAMES;
    if (speed > PT_SPEED_MAX) {
        speed = PT_SPEED_MAX;
    }
    /* Move the brush in any of the four directions */
    if (inp_held & BTN_LEFT) {
        cx -= speed;
        moved = 1;
    }
    if (inp_held & BTN_RIGHT) {
        cx += speed;
        moved = 1;
    }
    if (inp_held & BTN_UP) {
        cy -= speed;
        moved = 1;
    }
    if (inp_held & BTN_DOWN) {
        cy += speed;
        moved = 1;
    }
    cx = util_clamp(cx, 0, PT_CW - 1);
    cy = util_clamp(cy, 0, PT_CH - 1);

    /* The dot paints for as long as A is held; stamps go down once per press */
    if (stamp == 0) {
        /* The round dot: paint while A stays down */
        if (inp_held & BTN_A) {
            do_stamp();
            /* A soft step sound every 4th frame, not every frame */
            if ((tick & 3) == 0) {
                snd_play(SND_STEP);
            }
        }
    } else if (inp_pressed & BTN_A) {
        do_stamp();
        snd_play(SND_STAMP);
    }
    (void)moved;                /* set above but not needed; keeps the compiler quiet */

    /* X steps through dot, the letters of the name, star and heart */
    if (inp_pressed & BTN_X) {
        stamp = (stamp + 1) % (num_letters + 3);
        snd_play(SND_BLIP);
    }

    /* B: a tap changes the colour, holding it starts a new page */
    if (inp_held & BTN_B) {
        hold_b++;
        if (hold_b == PT_HOLD_FRAMES) {
            new_page();
            b_used = 1;
            snd_play(SND_WIN);
        }
    } else {
        /* Released early, so it was a tap: next colour */
        if (hold_b > 0 && hold_b < PT_HOLD_FRAMES && !b_used) {
            colour = (colour + 1) % PT_NCOL;
            snd_play(SND_BLIP);
        }
        hold_b = 0;
        b_used = 0;
    }

    /* Draw */
    gfx_clear(COL_WHITE);
    gfx_cells(canvas, PT_CW, PT_CH, PT_CELL, palette, 0, 0);

    /* The size of the flashing box that shows where the stamp will land */
    star = (stamp == num_letters + 1);
    if (stamp == 0) {
        w = 2 * PT_DOT_R + 1;       /* the dot */
        h = w;
    } else if (star) {
        w = 24;                     /* the star */
        h = 24;
    } else {
        w = 16;                     /* a letter */
        h = 16;
    }
    if (stamp == num_letters + 2) {
        w = 22;                     /* the heart */
        h = 18;
    }
    sx = (cx - w / 2) * PT_CELL;
    sy = (cy - h / 2) * PT_CELL;
    /* Two outlines that swap colours every 5 frames, so the box flashes and
     * shows on both light and dark paint */
    if ((tick / 5) & 1) {
        edge_a = COL_BLACK;
        edge_b = COL_WHITE;
    } else {
        edge_a = COL_WHITE;
        edge_b = COL_BLACK;
    }
    gfx_frame(sx - 1, sy - 1, w * PT_CELL + 2, h * PT_CELL + 2, 1, edge_a);
    gfx_frame(sx - 2, sy - 2, w * PT_CELL + 4, h * PT_CELL + 4, 1, edge_b);
    gfx_rect(cx * PT_CELL - 1, cy * PT_CELL - 1, 4, 4, COL_BLACK);

    /* A bar fills while B is held, as warning that the page is about to
     * clear */
    if (hold_b > PT_HOLD_FRAMES / 3 && hold_b < PT_HOLD_FRAMES) {
        gfx_rect(PT_BAR_X, PT_BAR_Y, PT_BAR_W, 10, COL_BLACK);
        gfx_rect(PT_BAR_X + 2, PT_BAR_Y + 2,
                 (PT_BAR_W - 4) * hold_b / PT_HOLD_FRAMES, 6, COL_YELLOW);
    }

    ui_strip_begin();
    /* Status line: the colour, the stamp and a reminder of the buttons */
    gfx_rect(STRIP_SWATCH_X, STATUS_Y + 3, 24, 18, COL_WHITE);
    gfx_rect(STRIP_SWATCH_X + 2, STATUS_Y + 5, 20, 14, palette[colour]);
    if (stamp == 0) {
        strcpy(buf, PT_NAME_DOT);
    } else if (stamp <= num_letters) {
        sprintf(buf, "%c", letters[stamp - 1]);
    } else if (star) {
        strcpy(buf, PT_NAME_STAR);
    } else {
        strcpy(buf, PT_NAME_HEART);
    }
    ui_strip_text(STRIP_STAMP_X, buf, COL_YELLOW);
    gfx_text(STRIP_HINT_X, STATUS_Y + 4, PT_HINT_1, 1, COL_WHITE);
    gfx_text(STRIP_HINT_X, STATUS_Y + 14, PT_HINT_2, 1, COL_CYAN);
    return GAME_RUN;
}

/* Menu picture: the first four letters in different colours */
static void paint_icon(int x, int y)
{
    static const int cols[PLAYER_MAX_LEN] = PT_TITLE_COLS;
    int i;

    gfx_rect(x, y, 96, 96, COL_WHITE);
    /* Two across and two down: i & 1 is the column, i >> 1 the row */
    for (i = 0; i < 4; i++) {
        gfx_char(x + 6 + (i & 1) * 40, y + 6 + (i >> 1) * 36,
                 player_letter(i), 5,
                 palette[cols[i]]);
    }
    gfx_rect(x + 64, y + 80, 28, 10, COL_BLACK);
    gfx_rect(x + 66, y + 82, 24, 6, COL_YELLOW);
}
