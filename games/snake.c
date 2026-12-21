/* snake.c: the snake slithers about and eats the letters of the name in
 * order. The edges wrap round, so only its own tail is in the way.
 * Author: Thomas Dzubin.
 *
 * The playing field is a grid of cells (SN_COLS by SN_ROWS). The snake is a
 * list of cells, head first: sx[0], sy[0] is the head. Every few frames it
 * takes one step: every cell of the body moves up one place in the list and
 * the head gets the new cell in front. The tail cell simply falls off the
 * end of the list, unless the snake has just eaten, when the list grows.
 */
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "player.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "snake.h"

static void snake_start(void);
static int snake_step(void);
static void snake_icon(int x, int y);

const Game game_snake = {
    NAME_SNAKE, COL_LIME, { HELP_SNAKE_1, HELP_SNAKE_2, HELP_SNAKE_3 },
    snake_start, snake_step, snake_icon
};

static const unsigned short body_cols[2] = SN_BODY_COLS;

/* The snake's cells with the head first, its direction and the turns
 * waiting to be taken */
static int sx[SN_MAX];          /* cell column of each part */
static int sy[SN_MAX];          /* cell row of each part */
static int len;                 /* how many parts there are */
static int dx;                  /* direction: dx is -1, 0 or 1 across... */
static int dy;                  /* ...and dy is -1, 0 or 1 down */
static int turn_dx[SN_TURNS];   /* turns asked for but not yet taken */
static int turn_dy[SN_TURNS];
static int turns;               /* how many are waiting */
static int move_timer;          /* frames until the next step */
static int eaten;               /* letters eaten so far */
static int hearts;
static int lx;                  /* the letter's cell */
static int ly;
static int tick;

/* Is the cell part of the snake? The tail can be skipped, as it is about to
 * move away. */
static int on_snake(int x, int y, int skip_tail)
{
    int i;
    int n = len;                /* how many parts to look at */

    if (skip_tail) {
        n = len - 1;
    }
    /* Compare with each part in turn */
    for (i = 0; i < n; i++) {
        if (sx[i] == x && sy[i] == y) {
            return 1;
        }
    }
    return 0;
}

/* Put the next letter on a random empty cell */
static void place_letter(void)
{
    /* Try cells until one is found that the snake is not on */
    do {
        lx = rnd(SN_COLS);
        ly = rnd(SN_ROWS);
    } while (on_snake(lx, ly, 0));
}

/* A new short snake in the middle, heading right */
static void reset_snake(void)
{
    int i;

    len = SN_START_LEN;
    /* Lay the body out to the left of the head */
    for (i = 0; i < len; i++) {
        sx[i] = SN_COLS / 2 - i;
        sy[i] = SN_ROWS / 2;
    }
    dx = 1;
    dy = 0;
    turns = 0;
    move_timer = SN_MOVE_FRAMES;
}

/* Set up a fresh game */
static void snake_start(void)
{
    eaten = 0;
    hearts = SN_HEARTS;
    tick = 0;
    reset_snake();
    place_letter();
}

/* The snake speeds up as it eats: fewer frames between steps */
static int move_frames(void)
{
    return util_clamp(SN_MOVE_FRAMES - eaten / SN_SPEED_EVERY, SN_MOVE_MIN,
                      SN_MOVE_FRAMES);
}

/* The head: face with eyes, hair and mouth */
static void draw_head(int x, int y)
{
    gfx_rect(x, y, SN_CELL, SN_CELL, COL_PEACH);
    gfx_rect(x, y, SN_CELL, 3, COL_BROWN);          /* hair */
    gfx_rect(x + 3, y + 5, 2, 2, COL_BLACK);        /* the eyes */
    gfx_rect(x + 8, y + 5, 2, 2, COL_BLACK);
    gfx_rect(x + 4, y + 9, 5, 1, COL_RED);          /* the mouth */
}

/* As many whole names as fit into the usual number of letters. Dividing and
 * then multiplying by the name's length rounds the goal down to a whole
 * number of names. */
static int goal(void)
{
    return SN_GOAL / player_length() * player_length();
}

/* Remember a turn for the coming steps. A press that asks for the way the
 * snake will already be going, or for straight back, is ignored; with the
 * list full the newest entry is replaced. */
static void add_turn(int tx, int ty)
{
    int at = turns;             /* where in the list the new turn goes */
    int from_x;                 /* the direction the snake will be heading */
    int from_y;

    if (at >= SN_TURNS) {
        at = SN_TURNS - 1;
    }
    /* A new turn is judged against the turn before it, or against the
     * present direction when nothing is waiting */
    if (at > 0) {
        from_x = turn_dx[at - 1];
        from_y = turn_dy[at - 1];
    } else {
        from_x = dx;
        from_y = dy;
    }

    /* Same way, or straight back (which would run into the neck) */
    if ((tx == from_x && ty == from_y) || (tx == -from_x && ty == -from_y)) {
        return;
    }
    turn_dx[at] = tx;
    turn_dy[at] = ty;
    turns = at + 1;
}

/* One frame of the game */
static int snake_step(void)
{
    int i;
    int nx;                     /* the cell the head is moving into */
    int ny;
    int grow;                   /* 1 when that cell holds the letter */
    char cell[2];
    char buf[16];

    tick++;
    /* Each new direction press joins the turns waiting */
    if (inp_pressed & BTN_UP) {
        add_turn(0, -1);
    } else if (inp_pressed & BTN_DOWN) {
        add_turn(0, 1);
    } else if (inp_pressed & BTN_LEFT) {
        add_turn(-1, 0);
    } else if (inp_pressed & BTN_RIGHT) {
        add_turn(1, 0);
    }

    move_timer--;
    /* Time to move one cell */
    if (move_timer <= 0) {
        move_timer = move_frames();
        /* Take the oldest turn waiting and move the rest up */
        if (turns > 0) {
            dx = turn_dx[0];
            dy = turn_dy[0];
            turns--;
            for (i = 0; i < turns; i++) {
                turn_dx[i] = turn_dx[i + 1];
                turn_dy[i] = turn_dy[i + 1];
            }
        }
        /* Going off one edge brings it in on the other: adding the grid size
         * first keeps "%" from giving a negative answer */
        nx = (sx[0] + dx + SN_COLS) % SN_COLS;
        ny = (sy[0] + dy + SN_ROWS) % SN_ROWS;
        grow = (nx == lx && ny == ly);

        /* Running into itself costs a heart and makes it short again */
        if (on_snake(nx, ny, !grow)) {
            hearts--;
            snd_play(SND_OUCH);
            fx_burst(nx * SN_CELL + 6, ny * SN_CELL + 6, COL_ORANGE, 12);
            if (hearts <= 0) {
                game_score = eaten * SN_POINTS;
                return GAME_OVER;
            }
            reset_snake();
        } else {
            /* Otherwise move: shift every part up one and put the head in
             * front. memmove copies a block of memory, even when the source
             * and the destination overlap as they do here. */
            if (grow) {
                if (len < SN_MAX - 1) {
                    len++;
                }
            }
            memmove(&sx[1], &sx[0], (size_t)(len - 1) * sizeof(sx[0]));
            memmove(&sy[1], &sy[0], (size_t)(len - 1) * sizeof(sy[0]));
            sx[0] = nx;
            sy[0] = ny;
            /* Eating the letter counts it; all of them eaten wins */
            if (grow) {
                eaten++;
                fx_burst(nx * SN_CELL + 6, ny * SN_CELL + 6, COL_MAGENTA, 10);
                if (eaten >= goal()) {
                    game_score = eaten * SN_POINTS + hearts * SN_POINTS_HEART;
                    return GAME_WIN;
                }
                snd_play(SND_LETTER);
                place_letter();
            } else {
                snd_play(SND_STEP);
            }
        }
    }

    /* Draw */
    gfx_clear(SN_FLOOR);
    /* The letter to eat next, as a tile on its cell */
    cell[0] = player_letter(eaten);
    cell[1] = 0;
    ui_tile(lx * SN_CELL, ly * SN_CELL, SN_CELL, SN_CELL,
            COL_MAGENTA, COL_WHITE, cell[0], 1, COL_WHITE);
    /* Body parts in two alternating colours (i & 1 is 0, 1, 0, 1...) */
    for (i = len - 1; i > 0; i--) {
        gfx_rect(sx[i] * SN_CELL + 1, sy[i] * SN_CELL + 1, SN_CELL - 2,
                 SN_CELL - 2, body_cols[i & 1]);
    }
    draw_head(sx[0] * SN_CELL, sy[0] * SN_CELL);
    fx_step();

    ui_strip_begin();
    sprintf(buf, "NEXT %c", cell[0]);
    ui_strip_text(STRIP_NEXT_X, buf, COL_YELLOW);
    sprintf(buf, "%d/%d", eaten, goal());
    ui_strip_text(STRIP_COUNT_X, buf, COL_WHITE);
    ui_strip_hearts(hearts, PLAY_W - 6);
    return GAME_RUN;
}

/* Menu picture: a short snake heading for a letter */
static void snake_icon(int x, int y)
{
    int i;

    gfx_rect(x, y, 96, 96, SN_FLOOR);
    /* A wavy body: every other part is 14 pixels higher */
    for (i = 0; i < 5; i++) {
        gfx_rect(x + 8 + i * 14, y + 56 - (i & 1) * 14, 12, 12,
                 body_cols[i & 1]);
    }
    draw_head(x + 8 + 5 * 14, y + 56);
    ui_tile(x + 62, y + 12, 24, 24, COL_MAGENTA, COL_WHITE, player_letter(0), 2,
            COL_WHITE);
}
