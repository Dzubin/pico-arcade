/* maze.c: walk the runner to the flag through a maze that is made up
 * fresh every time. Three mazes, each bigger than the last. Pick
 * up the stars on the way.
 * Author: Thomas Dzubin.
 *
 * The maze is a grid of cells. For each cell one byte records which of its
 * four sides are open (see MZ_OPEN_N and friends): bit 0 north, bit 1 east,
 * bit 2 south, bit 3 west. A cell number is row * cols + column.
 *
 * The maze is made by "depth first" carving: start in a cell, repeatedly
 * walk to a random unvisited neighbour (knocking down the wall between), and
 * when there is nowhere new to go, back up along the path. Every cell ends
 * up reachable by exactly one route, so there is always one way to the flag.
 */
#include <stdio.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "sprites.h"
#include "ui.h"
#include "util.h"
#include "maze.h"

static void maze_start(void);
static int maze_step(void);
static void maze_icon(int x, int y);

const Game game_maze = {
    NAME_MAZE, COL_BLUE, { HELP_MAZE_1, HELP_MAZE_2, HELP_MAZE_3 },
    maze_start, maze_step, maze_icon
};

/* Columns, rows and cell size of each maze */
static const int sizes[MZ_ROUNDS][3] = MZ_SIZES;

/* One entry per cell: its open sides, whether carving has been there and
 * whether it holds a star */
static unsigned char open_bits[MZ_MAX_CELLS];
static unsigned char seen[MZ_MAX_CELLS];
static unsigned char has_star[MZ_MAX_CELLS];
static int cols;                /* size of this round's maze */
static int rows;
static int cell;                /* pixels in a cell's side */
static int ox;                  /* top left corner of the maze on screen */
static int oy;
static int round_no;            /* which maze, counting from 0 */
static int px;                  /* the runner's cell */
static int py;
static int facing;              /* 1 when facing left */
static int stars;               /* stars collected */
static int pause_frames;        /* the pause after reaching the flag */
static int tick;

/* The side of the next cell that faces back toward this one: going north,
 * you arrive through the next cell's south wall, and so on */
static int opposite(int d)
{
    if (d == MZ_OPEN_N) {
        return MZ_OPEN_S;
    }
    if (d == MZ_OPEN_S) {
        return MZ_OPEN_N;
    }
    if (d == MZ_OPEN_E) {
        return MZ_OPEN_W;
    }
    return MZ_OPEN_E;
}

/* Make a new maze by wandering: step to a random neighbour not yet visited,
 * and back up when there is none. Every cell ends up with exactly one route
 * to it. */
static void carve(void)
{
    int stack[MZ_MAX_CELLS];    /* the path so far, as cell numbers */
    int sp = 0;                 /* stack pointer: how many are on it */
    int c;                      /* the cell we are in */
    int i;
    int x;
    int y;
    int n;                      /* how many unvisited neighbours there are */
    int dirs[4];                /* the directions leading to them */
    int d;
    int nx;
    int ny;

    /* Start with every wall standing */
    for (i = 0; i < cols * rows; i++) {
        open_bits[i] = 0;
        seen[i] = 0;
        has_star[i] = 0;
    }
    stack[sp++] = 0;
    seen[0] = 1;
    /* The stack holds the path taken so far; its top is where we are */
    while (sp > 0) {
        c = stack[sp - 1];
        x = c % cols;
        y = c / cols;
        n = 0;
        /* List the neighbours that have not been visited */
        if (y > 0 && !seen[c - cols]) {
            dirs[n++] = MZ_OPEN_N;
        }
        if (x < cols - 1 && !seen[c + 1]) {
            dirs[n++] = MZ_OPEN_E;
        }
        if (y < rows - 1 && !seen[c + cols]) {
            dirs[n++] = MZ_OPEN_S;
        }
        if (x > 0 && !seen[c - 1]) {
            dirs[n++] = MZ_OPEN_W;
        }
        /* Dead end: back up one cell */
        if (n == 0) {
            sp--;
            continue;
        }
        d = dirs[rnd(n)];       /* choose one of them at random */
        nx = x;
        ny = y;
        /* Work out where the chosen direction leads */
        if (d == MZ_OPEN_N) {
            ny--;
        } else if (d == MZ_OPEN_E) {
            nx++;
        } else if (d == MZ_OPEN_S) {
            ny++;
        } else {
            nx--;
        }
        /* Knock through the wall, marking it open from both sides */
        open_bits[c] |= (unsigned char)d;
        open_bits[ny * cols + nx] |= (unsigned char)opposite(d);
        seen[ny * cols + nx] = 1;
        stack[sp++] = ny * cols + nx;
    }
}

/* Set up one maze, sized and centred for this level */
static void begin_round(void)
{
    int i;
    int c;

    cols = sizes[round_no][0];
    rows = sizes[round_no][1];
    cell = sizes[round_no][2];
    ox = (PLAY_W - cols * cell) / 2;
    oy = (PLAY_H - rows * cell) / 2;
    carve();
    px = 0;                     /* start in the top left cell */
    py = 0;
    facing = 0;
    /* Scatter the stars, keeping off the start, the finish and each other.
     * Cell 0 is the start and the last cell is the flag, so stars are
     * chosen from cells 1 up to the second last. */
    for (i = 0; i < MZ_STARS_PER_ROUND; i++) {
        do {
            c = rnd_range(1, cols * rows - 2);
        } while (has_star[c]);
        has_star[c] = 1;
    }
}

/* Set up a fresh game: the first, smallest maze */
static void maze_start(void)
{
    round_no = 0;
    stars = 0;
    pause_frames = 0;
    tick = 0;
    begin_round();
}

/* Move one cell if there is no wall that way */
static void try_move(int bit, int ddx, int ddy)
{
    /* Is that side of this cell open? */
    if (open_bits[py * cols + px] & bit) {
        px += ddx;
        py += ddy;
        /* Only sideways moves change which way the runner faces */
        if (ddx != 0) {
            facing = ddx < 0;
        }
        snd_play(SND_STEP);
        /* Pick up a star */
        if (has_star[py * cols + px]) {
            has_star[py * cols + px] = 0;
            stars++;
            snd_play(SND_GOOD);
            fx_burst(ox + px * cell + cell / 2, oy + py * cell + cell / 2,
                     MZ_STAR_COL, 10);
        }
    } else {
        /* A wall in the way */
        snd_play(SND_MISS);
    }
}

/* One frame of the game */
static int maze_step(void)
{
    int i;
    int x;
    int y;
    int scale;                  /* the runner is drawn double size in big cells */
    int sw;
    char buf[32];
    unsigned short banner_col;

    tick++;
    /* After reaching the flag, pause and then go to the next maze */
    if (pause_frames > 0) {
        pause_frames--;
        /* When the pause is over, move on */
        if (pause_frames == 0) {
            round_no++;
            if (round_no >= MZ_ROUNDS) {
                game_score = stars * MZ_POINTS_STAR + MZ_ROUNDS * MZ_POINTS_ROUND;
                return GAME_WIN;
            }
            begin_round();
        }
    } else {
        /* Otherwise one direction at a time */
        if (inp_rep & BTN_UP) {
            try_move(MZ_OPEN_N, 0, -1);
        } else if (inp_rep & BTN_DOWN) {
            try_move(MZ_OPEN_S, 0, 1);
        } else if (inp_rep & BTN_LEFT) {
            try_move(MZ_OPEN_W, -1, 0);
        } else if (inp_rep & BTN_RIGHT) {
            try_move(MZ_OPEN_E, 1, 0);
        }
        /* The flag is in the bottom right cell */
        if (px == cols - 1 && py == rows - 1) {
            pause_frames = MZ_PAUSE_FRAMES;
            snd_play(SND_FANFARE);
            fx_burst(ox + px * cell + cell / 2, oy + py * cell + cell / 2,
                     COL_MAGENTA, 24);
        }
    }

    /* Draw */
    gfx_clear(MZ_FLOOR_COL);
    /* The runner is double size where the cells are big enough */
    if (cell >= 32) {
        scale = 2;
    } else {
        scale = 1;
    }
    sw = 16 * scale;
    /* The stars still to be collected */
    for (y = 0; y < rows; y++) {
        /* Look at every cell for a star */
        for (x = 0; x < cols; x++) {
            if (has_star[y * cols + x]) {
                gfx_sprite_ex(&spr_star, ox + x * cell + (cell - 12) / 2,
                              oy + y * cell + (cell - 12) / 2, 1, 0, 'Y',
                              MZ_STAR_COL);
            }
        }
    }
    gfx_sprite_ex(&spr_flag, ox + (cols - 1) * cell + (cell - 12) / 2,
                  oy + (rows - 1) * cell + (cell - 16) / 2, 1, 0, 'Y',
                  MZ_FLAG_COL);
    gfx_sprite(player_sprite(0), ox + px * cell + (cell - sw) / 2,
               oy + py * cell + (cell - sw) / 2, scale, facing);

    /* Draw the walls on the right and bottom of each cell; the top and left
     * edges follow */
    for (y = 0; y < rows; y++) {
        /* Every cell of the maze */
        for (x = 0; x < cols; x++) {
            i = y * cols + x;
            if (!(open_bits[i] & MZ_OPEN_E)) {
                gfx_rect(ox + (x + 1) * cell - 1, oy + y * cell - 1,
                         MZ_WALL, cell + MZ_WALL, MZ_WALL_COL);
            }
            if (!(open_bits[i] & MZ_OPEN_S)) {
                gfx_rect(ox + x * cell - 1, oy + (y + 1) * cell - 1,
                         cell + MZ_WALL, MZ_WALL, MZ_WALL_COL);
            }
        }
    }
    /* The outer wall along the top and the left side */
    gfx_rect(ox - 1, oy - 1, MZ_WALL, rows * cell + MZ_WALL, MZ_WALL_COL);
    gfx_rect(ox - 1, oy - 1, cols * cell + MZ_WALL, MZ_WALL, MZ_WALL_COL);
    fx_step();

    /* The GREAT! banner flashes between yellow and white */
    if (pause_frames > 0) {
        if ((tick / 4) & 1) {
            banner_col = COL_YELLOW;
        } else {
            banner_col = COL_WHITE;
        }
        gfx_text_c_sh(MZ_BANNER_Y, "GREAT!", 5, banner_col);
    }

    ui_strip_begin();
    sprintf(buf, "STARS %d", stars);
    ui_strip_text(STRIP_PAD_X, buf, COL_YELLOW);
    sprintf(buf, "LV %d/%d", round_no + 1, MZ_ROUNDS);
    ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_WHITE);
    return GAME_RUN;
}

/* Menu picture: a few walls, the runner and the flag */
static void maze_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, MZ_FLOOR_COL);
    /* Alternate long and short walls to look like a maze */
    for (i = 0; i < 4; i++) {
        gfx_rect(x + 8, y + 8 + i * 24, 64 + (i & 1) * 16, 4, MZ_WALL_COL);
        gfx_rect(x + 8 + 24 + (i & 1) * 40, y + 8 + i * 24, 4, 28,
                 MZ_WALL_COL);
    }
    gfx_rect(x + 8, y + 8, 4, 80, MZ_WALL_COL);
    gfx_rect(x + 84, y + 8, 4, 84, MZ_WALL_COL);
    gfx_sprite(player_sprite(0), x + 14, y + 14, 1, 0);
    gfx_sprite_ex(&spr_flag, x + 66, y + 68, 1, 0, 'Y', MZ_FLAG_COL);
}
