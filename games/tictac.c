/* tictac.c: Tic Tac Toe against the computer. You are X. Win two
 * rounds to win the game; a drawn round is played again.
 * Author: Thomas Dzubin.
 *
 * The board is an array of nine cells holding B_EMPTY, B_YOU or B_CPU. To
 * find a win, the code looks at the eight lines (a table of cell numbers)
 * to see whether all three cells hold the same mark. The computer's play is
 * simple: sometimes a random move, otherwise win if it can, block you if it
 * must, or take the best free cell from a fixed list.
 */
#include <stdio.h>

#include "gfx.h"
#include "snd.h"
#include "ui.h"
#include "util.h"
#include "tictac.h"

static void tictac_start(void);
static int tictac_step(void);
static void tictac_icon(int x, int y);

const Game game_tictac = {
    NAME_TICTAC, COL_PURPLE, { HELP_TICTAC_1, HELP_TICTAC_2, HELP_TICTAC_3 },
    tictac_start, tictac_step, tictac_icon
};

/* What a cell may hold */
enum {
    B_EMPTY,
    B_YOU,
    B_CPU
};

/* The eight ways to get three in a row, and the order the computer likes
 * cells in */
static const int lines[8][3] = TT_LINES;

static const int order[9] = TT_PREFER;

/* The nine cells, whose turn it is, the round's result and the tally */
static int board[9];
static int cursor;          /* the cell under the frame */
static int your_turn;       /* 1 when it is your move */
static int think;           /* frames the computer still pauses */
static int banner;          /* frames of the round-over banner left */
static int outcome;         /* 1 you, 2 computer, 3 draw */
static int win_line;        /* which line won, or -1 */
static int you_wins;
static int cpu_wins;
static int draws;
static int tick;

/* Clear the board for another round; you always start */
static void new_round(void)
{
    int i;

    for (i = 0; i < 9; i++) {
        board[i] = B_EMPTY;
    }
    cursor = 4;                 /* the middle cell */
    your_turn = 1;
    think = 0;
    banner = 0;
    win_line = -1;
}

/* Start a new match */
static void tictac_start(void)
{
    you_wins = 0;
    cpu_wins = 0;
    draws = 0;
    tick = 0;
    new_round();
}

/* Returns the winner (B_YOU or B_CPU) and sets win_line, or 0 */
static int check_winner(void)
{
    int i;

    /* Try each of the eight lines */
    for (i = 0; i < 8; i++) {
        int a = board[lines[i][0]];

        /* A line wins when its first cell is taken and the other two
         * hold the same mark */
        if (a != B_EMPTY && a == board[lines[i][1]] &&
            a == board[lines[i][2]]) {
            win_line = i;
            return a;
        }
    }
    return 0;
}

/* Is every cell taken? */
static int board_full(void)
{
    int i;

    for (i = 0; i < 9; i++) {
        if (board[i] == B_EMPTY) {
            return 0;
        }
    }
    return 1;
}

/* A cell that would finish a line for who, or -1 */
static int finishing_cell(int who)
{
    int i;
    int j;
    int mine;                   /* cells of this line that belong to who */
    int empty;                  /* cells of this line that are free */
    int cell;                   /* the last free cell seen in this line */

    /* Count what is in each line */
    for (i = 0; i < 8; i++) {
        mine = 0;
        empty = 0;
        cell = -1;
        /* Look at its three cells */
        for (j = 0; j < 3; j++) {
            if (board[lines[i][j]] == who) {
                mine++;
            } else if (board[lines[i][j]] == B_EMPTY) {
                empty++;
                cell = lines[i][j];
            }
        }
        /* Two of the three are his and one is free: that one finishes it */
        if (mine == 2 && empty == 1) {
            return cell;
        }
    }
    return -1;
}

/* The computer's choice: sometimes a random cell, so it can be beaten */
static int pick_move(void)
{
    int m;
    int i;

    /* A deliberate mistake: any empty cell will do */
    if (rnd(100) < TT_MISTAKE_PCT) {
        do {
            m = rnd(9);
        } while (board[m] != B_EMPTY);
        return m;
    }
    m = finishing_cell(B_CPU);
    if (m < 0) {
        m = finishing_cell(B_YOU);
    }
    /* Otherwise it wins if it can, blocks if it must, and then takes the
     * best free cell */
    if (m < 0) {
        for (i = 0; i < 9; i++) {
            if (board[order[i]] == B_EMPTY) {
                return order[i];
            }
        }
    }
    return m;
}

/* Put a mark down and see whether that ends the round */
static void place(int cell, int who)
{
    int w;

    board[cell] = who;
    if (who == B_YOU) {
        snd_play(SND_FLIP);
    } else {
        snd_play(SND_STAMP);
    }
    w = check_winner();
    /* A win for you, a win for the computer, a draw, or the other side's
     * turn */
    if (w == B_YOU) {
        outcome = 1;
        you_wins++;
        snd_play(SND_FANFARE);
        banner = TT_BANNER_FRAMES;
    } else if (w == B_CPU) {
        /* The computer completed a line */
        outcome = 2;
        cpu_wins++;
        snd_play(SND_BAD);
        banner = TT_BANNER_FRAMES;
    } else if (board_full()) {
        /* No line and no empty cell: a draw */
        outcome = 3;
        draws++;
        snd_play(SND_MISS);
        banner = TT_BANNER_FRAMES;
    } else {
        /* The game goes on: it is now the other side's turn */
        your_turn = (who == B_CPU);
        think = TT_THINK_FRAMES;
    }
}

/* One X or O; dim is for the marks outside the winning line */
static void draw_mark(int cell, int who, int dim)
{
    int x = TT_X0 + (cell % 3) * TT_CELL;
    int y = TT_Y0 + (cell / 3) * TT_CELL;
    unsigned short col;
    char ch;

    /* Your marks are cyan Xs, the computer's are orange Os */
    if (who == B_YOU) {
        col = COL_CYAN;
        ch = 'X';
    } else {
        col = COL_ORANGE;
        ch = 'O';
    }
    if (dim) {
        col = gfx_shade(col, 70);
    }
    gfx_char(x + (TT_CELL - 48) / 2, y + (TT_CELL - 48) / 2, ch, 6, col);
}

/* One frame of the game */
static int tictac_step(void)
{
    int i;
    int x;
    int y;
    int dim;                    /* 1 for a mark that is not in the winning line */
    char buf[24];
    const char *msg;
    unsigned short frame_col;
    unsigned short msg_col;

    tick++;
    /* A finished round stays on show, then either the match ends or a new
     * one starts */
    if (banner > 0) {
        banner--;
        /* When the result has been shown long enough, carry on */
        if (banner == 0) {
            if (you_wins >= TT_ROUNDS_TO_WIN) {
                game_score = you_wins * TT_POINTS_WIN + draws * TT_POINTS_DRAW;
                return GAME_WIN;
            }
            if (cpu_wins >= TT_ROUNDS_TO_WIN) {
                game_score = you_wins * TT_POINTS_WIN + draws * TT_POINTS_DRAW;
                return GAME_OVER;
            }
            new_round();
        }
    } else if (your_turn) {
        /* Your turn: move the frame and press A on an empty cell. "% 3" is
         * the column, so the frame cannot leave the 3 by 3 board. */
        if ((inp_rep & BTN_LEFT) && cursor % 3 > 0) {
            cursor--;
        }
        if ((inp_rep & BTN_RIGHT) && cursor % 3 < 2) {
            cursor++;
        }
        if ((inp_rep & BTN_UP) && cursor >= 3) {
            cursor -= 3;
        }
        if ((inp_rep & BTN_DOWN) && cursor < 6) {
            cursor += 3;
        }
        if ((inp_pressed & BTN_A) && board[cursor] == B_EMPTY) {
            place(cursor, B_YOU);
        } else if (inp_pressed & BTN_A) {
            snd_play(SND_MISS);     /* that cell is already taken */
        }
    } else {
        /* The computer pauses, as if thinking, before it moves */
        think--;
        if (think <= 0) {
            place(pick_move(), B_CPU);
        }
    }

    /* Draw */
    gfx_clear(COL_NAVY);
    /* The two upright and two level lines of the board */
    for (i = 1; i < 3; i++) {
        gfx_rect(TT_X0 + i * TT_CELL - 2, TT_Y0 + 4, 4, 3 * TT_CELL - 8,
                 COL_WHITE);
        gfx_rect(TT_X0 + 4, TT_Y0 + i * TT_CELL - 2, 3 * TT_CELL - 8, 4,
                 COL_WHITE);
    }
    /* The marks. When a round is won, the marks not in the winning line are
     * drawn dimmer. */
    for (i = 0; i < 9; i++) {
        if (board[i] != B_EMPTY) {
            dim = banner > 0 && win_line >= 0 &&
                  i != lines[win_line][0] && i != lines[win_line][1] &&
                  i != lines[win_line][2];
            draw_mark(i, board[i], dim);
        }
    }
    /* The frame round the chosen cell */
    if (banner == 0 && your_turn) {
        x = TT_X0 + (cursor % 3) * TT_CELL;
        y = TT_Y0 + (cursor / 3) * TT_CELL;
        if ((tick / 6) & 1) {
            frame_col = COL_YELLOW;
        } else {
            frame_col = COL_WHITE;
        }
        gfx_frame(x + 2, y + 2, TT_CELL - 4, TT_CELL - 4, 3, frame_col);
    }
    /* A box across the middle announces the result of the round */
    if (banner > 0) {
        if (outcome == 1) {
            msg = "YOU WIN!";
        } else if (outcome == 2) {
            msg = "I WIN!";
        } else {
            msg = "DRAW";
        }
        if ((tick / 4) & 1) {
            msg_col = COL_YELLOW;
        } else {
            msg_col = COL_WHITE;
        }
        gfx_rect(0, TT_Y0 + 3 * TT_CELL / 2 - 20, PLAY_W, 44, COL_WHITE);
        gfx_rect(0, TT_Y0 + 3 * TT_CELL / 2 - 17, PLAY_W, 38, COL_BLACK);
        gfx_text_c(TT_Y0 + 3 * TT_CELL / 2 - 12, msg, 3, msg_col);
    }
    fx_step();

    ui_strip_begin();
    sprintf(buf, "YOU %d", you_wins);
    ui_strip_text(STRIP_PAD_X, buf, COL_CYAN);
    sprintf(buf, "CPU %d", cpu_wins);
    ui_strip_text(PLAY_W - 6 - gfx_text_w(buf, 2), buf, COL_ORANGE);
    return GAME_RUN;
}

/* Menu picture: a board part way through a round */
static void tictac_icon(int x, int y)
{
    /* The grid, then a few marks */
    gfx_rect(x, y, 96, 96, COL_NAVY);
    gfx_rect(x + 30, y + 6, 3, 84, COL_WHITE);
    gfx_rect(x + 62, y + 6, 3, 84, COL_WHITE);
    gfx_rect(x + 6, y + 30, 84, 3, COL_WHITE);
    gfx_rect(x + 6, y + 62, 84, 3, COL_WHITE);
    gfx_char(x + 6, y + 6, 'X', 3, COL_CYAN);
    gfx_char(x + 38, y + 38, 'O', 3, COL_ORANGE);
    gfx_char(x + 70, y + 70, 'X', 3, COL_CYAN);
    gfx_char(x + 70, y + 6, 'O', 3, COL_ORANGE);
}
