/* slide.c: Slide Puzzle. Eight numbered tiles in a box of nine. Slide
 * them with the D-pad until they run from 1 to 8 in order.
 * Author: Thomas Dzubin.
 *
 * The box is an array of nine numbers, row by row: 1 to 8 are the tiles and
 * 0 is the gap (called the hole). Cell number n is in column n % 3 and row
 * n / 3. A move swaps the hole with a neighbouring tile. A new puzzle is
 * made by starting from the solved box and making random legal slides, so
 * it is always possible to solve (a random arrangement often is not).
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "slide.h"

static void slide_start(void);
static int slide_step(void);
static void slide_icon(int x, int y);

const Game game_slide = {
    NAME_SLIDE, COL_BLUE, { HELP_SLIDE_1, HELP_SLIDE_2, HELP_SLIDE_3 },
    slide_start, slide_step, slide_icon
};

static const unsigned short tile_cols[SL_CELLS - 1] = SL_TILE_COLS;

static const int order[8] = SL_ICON_ORDER;

/* The puzzle, where the gap is, and the count of moves */
static int tiles[SL_CELLS];     /* 0 is the hole, 1 to 8 are the tiles */
static int hole;                /* the cell number of the hole */
static int moves;
static int win_timer;           /* frames left of showing the solved puzzle */
static int tick;

/* Slide the tile at cell from into the hole */
static void swap_with_hole(int from)
{
    tiles[hole] = tiles[from];
    tiles[from] = 0;
    hole = from;                /* the hole is now where the tile was */
}

/* Solved means 1 to 8 in order with the gap last */
static int is_solved(void)
{
    int i;

    for (i = 0; i < SL_CELLS - 1; i++) {
        if (tiles[i] != i + 1) {
            return 0;
        }
    }
    return 1;
}

/* Set up a shuffled puzzle */
static void slide_start(void)
{
    int i;
    int n;
    int c;
    int last = -1;              /* where the hole was before the last slide */
    int cand[4];                /* cells next to the hole (at most four) */

    /* Start from the solved picture */
    for (i = 0; i < SL_CELLS - 1; i++) {
        tiles[i] = i + 1;
    }
    tiles[SL_CELLS - 1] = 0;
    hole = SL_CELLS - 1;
    /* Shuffle by sliding tiles at random, so it can always be solved. It
     * carries on past SL_SHUFFLE if it happens to land on the solved box. */
    for (i = 0; i < SL_SHUFFLE || is_solved(); i++) {
        n = 0;
        /* List the tiles next to the hole */
        if (hole % SL_N > 0) {
            cand[n++] = hole - 1;
        }
        if (hole % SL_N < SL_N - 1) {
            cand[n++] = hole + 1;
        }
        if (hole >= SL_N) {
            cand[n++] = hole - SL_N;
        }
        if (hole < SL_CELLS - SL_N) {
            cand[n++] = hole + SL_N;
        }
        /* Choose one, but do not just undo the last slide */
        do {
            c = cand[rnd(n)];
        } while (c == last && n > 1);
        last = hole;
        swap_with_hole(c);
    }
    moves = 0;
    win_timer = 0;
    tick = 0;
    fx_clear();
}

/* One frame of the game */
static int slide_step(void)
{
    int i;
    int x;
    int y;
    int from = -1;              /* the cell of the tile to slide, if any */
    char buf[16];
    unsigned short face_col;    /* a tile's lighter edge colour */

    tick++;
    /* After solving, pause so the finished puzzle can be seen */
    if (win_timer > 0) {
        win_timer--;
        if (win_timer == 0) {
            game_score = UTIL_MAX(SL_SCORE_MIN,
                                  SL_SCORE_BASE - moves * SL_PER_MOVE);
            return GAME_WIN;
        }
    } else {
        /* A direction slides the tile on the opposite side of the hole
         * that way, into the hole */
        if ((inp_rep & BTN_LEFT) && hole % SL_N < SL_N - 1) {
            from = hole + 1;
        } else if ((inp_rep & BTN_RIGHT) && hole % SL_N > 0) {
            from = hole - 1;
        } else if ((inp_rep & BTN_UP) && hole < SL_CELLS - SL_N) {
            from = hole + SL_N;
        } else if ((inp_rep & BTN_DOWN) && hole >= SL_N) {
            from = hole - SL_N;
        }
        /* A real move: count it and see whether that solved it */
        if (from >= 0) {
            swap_with_hole(from);
            moves++;
            snd_play(SND_STEP);
            if (is_solved()) {
                win_timer = SL_WIN_FRAMES;
                snd_play(SND_FANFARE);
                fx_burst(PLAY_W / 2, PLAY_H / 2, COL_YELLOW, 24);
            }
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    gfx_rect(SL_X0 - 4, SL_Y0 - 4, SL_N * SL_PITCH + 4, SL_N * SL_PITCH + 4,
             COL_WHITE);
    gfx_rect(SL_X0 - 2, SL_Y0 - 2, SL_N * SL_PITCH, SL_N * SL_PITCH, COL_BLACK);
    /* The tiles' edges flash yellow once the puzzle is solved */
    if (win_timer > 0 && ((tick / 4) & 1)) {
        face_col = COL_YELLOW;
    } else {
        face_col = COL_WHITE;
    }
    /* Draw every tile; they flash once the puzzle is solved */
    for (i = 0; i < SL_CELLS; i++) {
        if (tiles[i] == 0) {
            continue;           /* the hole is left empty */
        }
        x = SL_X0 + (i % SL_N) * SL_PITCH;
        y = SL_Y0 + (i / SL_N) * SL_PITCH;
        buf[0] = (char)('0' + tiles[i]);    /* the digit as a character */
        buf[1] = 0;
        ui_tile(x, y, SL_TILE, SL_TILE, tile_cols[tiles[i] - 1],
                face_col, buf[0], 5, COL_WHITE);
    }
    fx_step();

    ui_strip_begin();
    sprintf(buf, "MOVES %d", moves);
    ui_strip_text(STRIP_PAD_X, buf, COL_WHITE);
    return GAME_RUN;
}

/* Menu picture: a small puzzle */
static void slide_icon(int x, int y)
{
    int i;
    char ch;

    gfx_rect(x, y, 96, 96, COL_BLACK);
    /* Eight small tiles in a part-solved order, three to a row */
    for (i = 0; i < 8; i++) {
        ch = (char)('0' + order[i]);
        ui_tile(x + 2 + (i % 3) * 31, y + 2 + (i / 3) * 31, 29, 29,
                tile_cols[order[i] - 1], COL_WHITE, ch, 3, COL_WHITE);
    }
}
