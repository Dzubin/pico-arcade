/* ui.c: small drawing helpers shared by the games.
 * Author: Thomas Dzubin.
 *
 * Three groups of helpers live here:
 *   1. the burst effect (little squares that fly out when something pops),
 *   2. the status line along the bottom of the screen (score, time, hearts),
 *   3. small pictures and widgets (name boxes, answer boxes, balloon,
 *      cloud, battery) that more than one game uses.
 * Everything is drawn with the gfx_ functions, so nothing here knows about
 * the hardware.
 */
#include <stdio.h>
#include <string.h>

#include "consts.h"
#include "gfx.h"
#include "sprites.h"
#include "util.h"
#include "player.h"
#include "ui.h"
#include "ui_consts.h"

/* One flying square of a burst; positions and speeds are in quarter pixels.
 * Whole numbers cannot hold "half a pixel per frame", so everything is kept
 * as four times its real value and divided by 4 only when drawing. */
typedef struct {
    int x;                      /* position, in quarter pixels */
    int y;
    int vx;                     /* speed, quarter pixels per frame */
    int vy;
    int life;                   /* frames left; 0 means the slot is free */
    unsigned short col;         /* its colour */
} Particle;

/* A fixed pool of squares. No memory is asked for while the games run; a
 * burst simply uses the free slots it finds. */
static Particle parts[FX_MAX];

/* Remove any squares still flying */
void fx_clear(void)
{
    int i;

    /* A life of zero marks a free slot */
    for (i = 0; i < FX_MAX; i++) {
        parts[i].life = 0;
    }
}

/* Throw n squares out from a point */
void fx_burst(int x, int y, unsigned short col, int n)
{
    int i;
    int made = 0;               /* squares started so far */

    /* Take free slots until n have been started */
    for (i = 0; i < FX_MAX && made < n; i++) {
        if (parts[i].life <= 0) {
            /* Kept at four times the screen position for finer movement */
            parts[i].x = x * 4;
            parts[i].y = y * 4;
            /* A random sideways speed, and an upward one (negative y is
             * up the screen) so the squares fly up and then fall */
            parts[i].vx = rnd_range(-FX_SPEED, FX_SPEED);
            parts[i].vy = rnd_range(-FX_SPEED, 0) - FX_SPEED / 2;
            parts[i].life = rnd_range(FX_LIFE_MIN, FX_LIFE_MAX);
            parts[i].col = col;
            made++;
        }
    }
}

/* Called every frame to move and draw the burst squares */
void fx_step(void)
{
    int i;

    /* Move, pull down and draw every square still alive */
    for (i = 0; i < FX_MAX; i++) {
        /* A slot with life left is still flying */
        if (parts[i].life > 0) {
            parts[i].life--;
            parts[i].x += parts[i].vx;
            parts[i].y += parts[i].vy;
            /* Gravity: the downward speed grows a little every frame */
            parts[i].vy += FX_GRAVITY;
            gfx_rect(parts[i].x / 4 - 2, parts[i].y / 4 - 2, 4, 4,
                     parts[i].col);
        }
    }
}

/* Start a fresh status line: a navy strip with a yellow edge along its top */
void ui_strip_begin(void)
{
    gfx_rect(0, STATUS_Y, SCREEN_W, STATUS_H, COL_NAVY);
    gfx_rect(0, STATUS_Y, SCREEN_W, 2, COL_YELLOW);
}

/* The word SCORE and the number, at the left of the status line */
void ui_strip_score(int score)
{
    char buf[24];               /* room to build the text in */

    /* sprintf works like printf but writes into a string instead of the
     * screen; %d is where the number goes */
    sprintf(buf, "SCORE %d", score);
    gfx_text(STRIP_PAD, STATUS_Y + STRIP_TEXT_Y, buf, 2, COL_WHITE);
}

/* A star and the score, for when the word SCORE would not leave room */
void ui_strip_points(int score)
{
    char buf[16];

    sprintf(buf, "%d", score);
    gfx_sprite(&spr_star, STRIP_PAD + 2, STATUS_Y + STRIP_HEART_Y - 1, 1, 0);
    gfx_text(STRIP_PAD + 20, STATUS_Y + STRIP_TEXT_Y, buf, 2, COL_WHITE);
}

/* Any text on the status line, starting at x */
void ui_strip_text(int x, const char *s, unsigned short col)
{
    gfx_text(x, STATUS_Y + STRIP_TEXT_Y, s, 2, col);
}

/* A clock and the seconds, ending at the right hand edge. Returns the x
 * where the block starts, so a game can keep other things clear of it. */
int ui_strip_time(int seconds)
{
    char buf[12];
    int w;
    int x;
    int cy = STATUS_Y + STATUS_H / 2 + 1;       /* the clock's centre row */

    sprintf(buf, "%d", seconds);
    w = gfx_text_w(buf, 2);
    x = SCREEN_W - STRIP_PAD - w;               /* the number sits at the edge */
    gfx_text(x, STATUS_Y + STRIP_TEXT_Y, buf, 2, COL_YELLOW);

    /* a small clock face to the left of the number: a white disc with a
     * navy disc inside it makes a ring, then two lines for the hands */
    x -= 22;
    gfx_disc(x + 9, cy, 9, COL_WHITE);
    gfx_disc(x + 9, cy, 7, COL_NAVY);
    gfx_line(x + 9, cy, x + 9, cy - 5, COL_WHITE);
    gfx_line(x + 9, cy, x + 13, cy, COL_WHITE);
    return x;
}

/* A row of n hearts that ends at the x position given as right */
void ui_strip_hearts(int n, int right)
{
    int i;
    int x = right - n * (spr_heart.w + 3);      /* where the first heart goes */

    /* One heart each, 3 pixels apart */
    for (i = 0; i < n; i++) {
        gfx_sprite(&spr_heart, x + i * (spr_heart.w + 3),
                   STATUS_Y + STRIP_HEART_Y, 1, 0);
    }
}

/* A box with one big letter in the middle: an edge colour rectangle with a
 * smaller fill colour rectangle on top of it, then the letter centred */
void ui_tile(int x, int y, int w, int h, unsigned short fill,
             unsigned short edge, char ch, int scale, unsigned short fg)
{
    gfx_rect(x, y, w, h, edge);
    gfx_rect(x + 2, y + 2, w - 4, h - 4, fill);
    gfx_char(x + (w - 8 * scale) / 2, y + (h - 8 * scale) / 2, ch, scale, fg);
}

/* Like gfx_fit_scale, but the text may use the whole width */
int ui_wide_scale(const char *s, int max)
{
    /* Make the text smaller until it fits */
    while (max > 1 && gfx_text_w(s, max) > SCREEN_W) {
        max--;
    }
    return max;
}

/* One box for each letter of the name, centred on the screen. progress is
 * how many letters are done; tick is the frame count, used to flash. */
void ui_name_boxes(int y, int scale, int progress, int tick)
{
    int n = player_length();                    /* number of boxes */
    int size = 8 * scale + 8;                   /* each box is square */
    int gap = 6;                                /* space between boxes */
    int x0 = (SCREEN_W - (n * size + (n - 1) * gap)) / 2;  /* centred row */
    int i;
    unsigned short fill;
    unsigned short fg;

    /* Draw the boxes from left to right */
    for (i = 0; i < n; i++) {
        /* Done letters are yellow, the next one flashes, the rest wait */
        if (i < progress) {
            fill = COL_YELLOW;
            fg = COL_BLACK;
        } else if (i == progress) {
            /* tick & 8 is on for 8 frames, then off for 8 frames, which
             * makes the flash */
            if (tick & 8) {
                fill = COL_WHITE;
            } else {
                fill = COL_LIME;
            }
            fg = COL_BLACK;
        } else {
            fill = COL_NAVY;
            fg = COL_CYAN;
        }
        ui_tile(x0 + i * (size + gap), y, size, size, fill, COL_WHITE,
                player_letter(i), scale, fg);
    }
}

/* A fluffy cloud: three discs and a flat bottom */
void ui_cloud(int x, int y)
{
    gfx_disc(x, y, 10, COL_WHITE);
    gfx_disc(x + 12, y - 6, 12, COL_WHITE);
    gfx_disc(x + 26, y, 10, COL_WHITE);
    gfx_rect(x, y, 27, 10, COL_WHITE);
}

/* A balloon with a string, a shine and a letter on it */
void ui_balloon(int cx, int cy, unsigned short col, char ch)
{
    gfx_line(cx, cy + 22, cx + 3, cy + 38, COL_WHITE);      /* the string */
    gfx_ellipse(cx, cy, 18, 21, COL_BLACK);                 /* dark outline */
    gfx_ellipse(cx, cy, 16, 19, col);                       /* the balloon */
    gfx_rect(cx - 3, cy + 20, 7, 4, col);                   /* the knot */
    gfx_ellipse(cx - 9, cy - 12, 3, 4, COL_WHITE);          /* the shine */
    gfx_char(cx - 12, cy - 12, ch, 3, COL_BLACK);
}

/* The row of numbered answers used by the number games */
void ui_choices(int y, int n, const int *vals, int sel, int reveal,
                int correct, int tick)
{
    char buf[12];
    int total = n * CHOICE_W + (n - 1) * CHOICE_GAP;    /* width of the row */
    int x0 = (SCREEN_W - total) / 2;                    /* centred */
    int i;
    int x;
    unsigned short fill;
    unsigned short frame_col;

    /* Lay the boxes out side by side */
    for (i = 0; i < n; i++) {
        x = x0 + i * (CHOICE_W + CHOICE_GAP);
        fill = COL_PURPLE;
        /* After answering, show which was right and, if different, which was
         * picked */
        if (reveal) {
            if (i == correct) {
                fill = COL_GREEN;
            } else if (i == sel) {
                fill = COL_ORANGE;
            }
        }
        sprintf(buf, "%d", vals[i]);
        gfx_rect(x, y, CHOICE_W, CHOICE_H, COL_WHITE);
        gfx_rect(x + 3, y + 3, CHOICE_W - 6, CHOICE_H - 6, fill);
        gfx_text(x + (CHOICE_W - gfx_text_w(buf, CHOICE_SCALE)) / 2,
                 y + (CHOICE_H - 8 * CHOICE_SCALE) / 2, buf, CHOICE_SCALE,
                 COL_WHITE);
        /* A flashing frame marks the box being considered. tick / 6 changes
         * every 6 frames and "& 1" keeps only its lowest bit, so the colour
         * alternates between yellow and white. */
        if (i == sel && !reveal) {
            if ((tick / 6) & 1) {
                frame_col = COL_YELLOW;
            } else {
                frame_col = COL_WHITE;
            }
            gfx_frame(x - 4, y - 4, CHOICE_W + 8, CHOICE_H + 8, 4, frame_col);
        }
    }
}

/* Battery outline with a level inside it */
void ui_battery(int x, int y, int pct, int charging)
{
    int fill;                   /* width of the coloured level in pixels */
    unsigned short col;

    gfx_rect(x, y, BATT_W, BATT_H, COL_WHITE);                  /* the case */
    gfx_rect(x + 2, y + 2, BATT_W - 4, BATT_H - 4, COL_BLACK);  /* inside */
    gfx_rect(x + BATT_W, y + 3, 2, BATT_H - 6, COL_WHITE);      /* the nub */
    /* The level is only drawn when it is known */
    if (pct >= 0) {
        fill = (BATT_W - 6) * pct / 100;
        /* Show at least a sliver while there is any charge at all */
        if (pct > 0 && fill < 1) {
            fill = 1;
        }
        /* Green when well charged, yellow when half, orange when low */
        if (pct >= 50) {
            col = COL_LIME;
        } else if (pct >= BAT_LOW_PCT) {
            col = COL_YELLOW;
        } else {
            col = COL_ORANGE;
        }
        gfx_rect(x + 3, y + 3, fill, BATT_H - 6, col);
    } else {
        /* A question mark when the level cannot be read */
        gfx_text(x + 8, y + 2, "?", 1, COL_WHITE);
    }
    /* A lightning bolt: a black copy first gives the white one an edge */
    if (charging) {
        gfx_line(x + 14, y + 2, x + 10, y + 6, COL_BLACK);
        gfx_line(x + 10, y + 6, x + 14, y + 6, COL_BLACK);
        gfx_line(x + 14, y + 6, x + 10, y + 10, COL_BLACK);
        gfx_line(x + 13, y + 2, x + 9, y + 6, COL_WHITE);
        gfx_line(x + 9, y + 6, x + 13, y + 6, COL_WHITE);
        gfx_line(x + 13, y + 6, x + 9, y + 10, COL_WHITE);
    }
}
