/*
 *  Tetris
 *  ======
 *
 *  A from-scratch Tetris game, written to match the original Game Boy Tetris
 *  (1989) as closely as practical, based on what I learned
 *  reverse-engineering that ROM in Ghidra.
 *  Author: Thomas Dzubin.
 *
 *  This is an original implementation. No code, data tables, graphics or
 *  music from the Game Boy ROM are copied here. Only concepts confirmed by
 *  decompiling it were carried over, each noted below. Anything not noted is
 *  this program's own invention.
 *
 *      - The board is 10 columns x 18 rows (the real Game Boy field size,
 *        unlike the 10x20 field most other Tetris versions use).
 *      - Scoring is the classic 40 / 100 / 300 / 1200 (x current level+1)
 *        table for a single / double / triple / tetris line clear, found in
 *        the ROM's decompiled code.
 *      - The piece randomizer draws a random piece and, if it would repeat
 *        the previous one, re-rolls up to two more times before giving up and
 *        allowing the repeat. The real ROM seeds this from the Game Boy's
 *        free-running DIV register. There is no DIV register here, so the
 *        generator is stirred with the free-running microsecond timer
 *        instead (see rng_stir).
 *      - No wall kicks: a rotation that does not fit is simply rejected,
 *        matching the original's simple 4-state rotation (often called the
 *        "classic" rotation system, as opposed to modern SRS with kicks).
 *
 *  Background music: "Korobeiniki" ("The Peddlers"), the Russian folk song
 *  Tetris made famous, is an 1800s folk melody, public domain in its own
 *  right and independent of Nintendo's arrangement of it. MELODY[] in the
 *  config header is my own transcription of that tune, played by a small
 *  non-blocking sequencer (see "Background music" below), not a copy of the
 *  ROM's music data. B mutes it.
 *
 *  Deliberately not reproduced, because it would move from "inspired by" to
 *  "a copy of" the commercial game and wasn't needed for the mechanics:
 *      - Exact frame-perfect gravity speeds and key repeat timing. These are
 *        approximated to feel right, not measured from the ROM.
 *      - The original's monochrome look. Piece colours are my own choice.
 *
 *  The program is one game of a menu of games (see main.c). tetris_run()
 *  returns to that menu when the player quits. The buttons come from the
 *  shared button module (buttons.h).
 *
 *  ------------------------------------------------------------------------
 *  Controls
 *  ------------------------------------------------------------------------
 *    Splash screen ......... any button starts a new game; Y asks "quit?"
 *    D-pad left / right .... move the falling piece (auto-repeats if held)
 *    D-pad down ............ soft drop (fall faster while held)
 *    A ..................... rotate clockwise
 *    D-pad up .............. rotate counter-clockwise (opposite of A)
 *    X ..................... pause / resume
 *    B ..................... mute / unmute the background music
 *    Y ..................... pause and ask "quit?": Y again returns to the
 *                            game menu, any other button resumes
 *    Game over screen ...... any button returns to the splash screen
 */

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "lcd.h"          /* WIDTH, HEIGHT, GLYPH_HEIGHT, RGB(), lcd_*   */
#include "audio.h"        /* audio_*()                                  */
#include "buttons.h"      /* actions and phases                          */
#include "tetris_config.h"

/* ===================================================================== */
/*  Shared types                                                          */
/* ===================================================================== */

typedef struct { int8_t x, y; } cell_t;

static bool quit_requested;       /* the player left for the game menu */

/* ===================================================================== */
/*  Function prototypes                                                   */
/* ===================================================================== */

/* random pieces */
static void     rng_stir(void);
static uint32_t rng_next(void);
static int      pick_next_piece(int prev_type);

/* piece geometry */
static void piece_cells(int type, int rot, int x, int y, cell_t out[4]);
static bool piece_fits(int type, int rot, int x, int y);

/* board / piece state */
static void spawn_piece(void);
static bool try_move(int dx, int dy);
static bool try_rotate(int dir);
static void lock_piece(void);
static int  gravity_ms_for_level(int level);
static void clear_completed_lines(void);

/* drawing: board + falling piece */
static void fill(uint16_t colour, int x, int y, int w, int h);
static void put_row(int row, const char *str, uint16_t fg);
static void put_at(int col, int row, const char *str, uint16_t fg);
static void put_in_board(int row, const char *str, uint16_t fg);
static void draw_cell(int col, int row, uint16_t colour);
static void draw_board_frame(void);
static void draw_board_full(void);
static void redraw_falling(void);
static void flash_rows(const int rows[4], int count);

/* side panel */
static void draw_panel_labels(void);
static void update_panel_values(void);
static void draw_next_preview(void);

/* sound effects */
static void play_sfx(const note_t *steps, int count);
static void snd_lock(void);
static void snd_line_clear(int n);
static void snd_level_up(void);
static void snd_game_over(void);

/* background music (see MELODY[]) */
static void music_start(void);
static void music_stop(void);
static void music_update(void);
static void music_force_resync(void);
static void music_toggle_mute(void);

/* buttons */
static input_event_t wait_any_key(void);
static bool confirm_quit(bool over_board);

/* screens */
static void splash_screen(void);
static void game_over_screen(uint32_t final_score);
static void draw_pause_overlay(void);
static void draw_quit_prompt(bool over_board);
static void resume_play(void);
static void play_game(void);

/* ===================================================================== */
/*  main                                                                  */
/* ===================================================================== */
void tetris_run(void)
{
    quit_requested = false;
    rng_stir();

    while (!quit_requested) {
        splash_screen();
        input_event_t ev = wait_any_key();
        if (ev.action == ACT_QUIT && confirm_quit(false))
            break;                      /* back to the game menu */
        play_game();
    }
    audio_stop();
}

/* ===================================================================== */
/*  Game state                                                            */
/* ===================================================================== */
static uint8_t board[BOARD_H][BOARD_W];   /* 0 = empty, else type + 1 */

static int  cur_type, cur_rot, cur_x, cur_y;
static int  next_type;

/* Cells of the falling piece as last drawn. A y of -1 marks a slot with
 * nothing drawn, so draw_cell skips it. */
static cell_t prev_cells[4] = { {0,-1},{0,-1},{0,-1},{0,-1} };

static uint32_t score;
static int      level, lines_total;
static bool     paused;
static bool     game_over;

static bool     left_held, right_held, down_held;
static uint32_t left_repeat_at, right_repeat_at;
static uint32_t last_gravity_ms;

/* What the side panel currently shows, so only changed values are redrawn. */
static uint32_t panel_score_shown = 0xFFFFFFFFu;
static int      panel_level_shown = -1, panel_lines_shown = -1;
static int      panel_next_shown  = -1;

/* ===================================================================== */
/*  Random pieces                                                         */
/* ===================================================================== */
static uint32_t rng_state;

/* Mixes the free-running microsecond timer into the generator's state.
 * tetris_run() calls it at the start and play_game() again at the start of every
 * game, when the time depends on when the player pressed a key. The timing
 * at power-up alone is almost the same every time. */
static void rng_stir(void)
{
    rng_state ^= time_us_32() ^ RNG_STIR_SALT;
    if (rng_state == 0)
        rng_state = 1;
}

/* xorshift32: fast, deterministic and fine for a game randomizer */
static uint32_t rng_next(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/*
 *  Picks the next piece type, the way the real Game Boy Tetris does as
 *  recovered from the decompiled ROM: draw a random piece, and if it is the
 *  same as the previous one, re-roll, up to two more tries. If it is still a
 *  repeat after that, allow it.
 */
static int pick_next_piece(int prev_type)
{
    int candidate = (int)(rng_next() % NUM_PIECES);
    for (int tries = 0; tries < 2 && candidate == prev_type; tries++)
        candidate = (int)(rng_next() % NUM_PIECES);
    return candidate;
}

/* ===================================================================== */
/*  Piece geometry                                                        */
/* ===================================================================== */
static void piece_cells(int type, int rot, int x, int y, cell_t out[4])
{
    for (int i = 0; i < 4; i++) {
        out[i].x = (int8_t)(x + SHAPES[type][rot][i][0]);
        out[i].y = (int8_t)(y + SHAPES[type][rot][i][1]);
    }
}

/* A piece never moves up and every shape offset is 0 or more, so a cell's
 * y is never negative and only the bottom edge needs checking. */
static bool piece_fits(int type, int rot, int x, int y)
{
    cell_t c[4];
    piece_cells(type, rot, x, y, c);
    for (int i = 0; i < 4; i++) {
        if (c[i].x < 0 || c[i].x >= BOARD_W || c[i].y >= BOARD_H)
            return false;
        if (board[c[i].y][c[i].x] != 0)
            return false;
    }
    return true;
}

/* ===================================================================== */
/*  Board / piece state machine                                           */
/* ===================================================================== */
static void spawn_piece(void)
{
    cur_type = next_type;
    next_type = pick_next_piece(cur_type);
    cur_rot = 0;
    cur_x = (BOARD_W - 4) / 2;
    cur_y = 0;

    prev_cells[0].y = prev_cells[1].y = prev_cells[2].y = prev_cells[3].y = -1;

    if (!piece_fits(cur_type, cur_rot, cur_x, cur_y))
        game_over = true;

    draw_next_preview();
}

static bool try_move(int dx, int dy)
{
    if (!piece_fits(cur_type, cur_rot, cur_x + dx, cur_y + dy))
        return false;
    cur_x += dx;
    cur_y += dy;
    return true;
}

static bool try_rotate(int dir)
{
    int new_rot = (cur_rot + dir + 4) % 4;
    if (!piece_fits(cur_type, new_rot, cur_x, cur_y))
        return false;             /* classic rotation: no wall kicks */
    cur_rot = new_rot;
    return true;
}

static void lock_piece(void)
{
    cell_t c[4];
    piece_cells(cur_type, cur_rot, cur_x, cur_y, c);
    for (int i = 0; i < 4; i++)
        board[c[i].y][c[i].x] = (uint8_t)(cur_type + 1);
    snd_lock();
}

static int gravity_ms_for_level(int lvl)
{
    if (lvl > MAX_LEVEL) lvl = MAX_LEVEL;
    return GRAVITY_MS[lvl];
}

static void clear_completed_lines(void)
{
    int full_rows[BOARD_H];
    int count = 0;

    for (int r = 0; r < BOARD_H; r++) {
        bool full = true;
        for (int c = 0; c < BOARD_W; c++)
            if (board[r][c] == 0) { full = false; break; }
        if (full)
            full_rows[count++] = r;
    }

    if (count == 0)
        return;

    flash_rows(full_rows, count);
    snd_line_clear(count);

    /* collapse: rebuild the board, skipping the cleared rows */
    uint8_t newboard[BOARD_H][BOARD_W];
    memset(newboard, 0, sizeof newboard);
    int write_row = BOARD_H - 1;
    for (int r = BOARD_H - 1; r >= 0; r--) {
        bool cleared = false;
        for (int i = 0; i < count; i++)
            if (full_rows[i] == r) { cleared = true; break; }
        if (cleared)
            continue;
        memcpy(newboard[write_row], board[r], BOARD_W);
        write_row--;
    }
    memcpy(board, newboard, sizeof board);

    static const uint16_t LINE_SCORE[4] = {
        SCORE_SINGLE, SCORE_DOUBLE, SCORE_TRIPLE, SCORE_TETRIS
    };
    score += (uint32_t)LINE_SCORE[count - 1] * (uint32_t)(level + 1);

    int old_level = level;
    lines_total += count;
    level = lines_total / LINES_PER_LEVEL;
    if (level != old_level)
        snd_level_up();

    draw_board_full();
}

/* ===================================================================== */
/*  Drawing helpers                                                       */
/* ===================================================================== */
static void fill(uint16_t colour, int x, int y, int w, int h)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > WIDTH)  w = WIDTH  - x;
    if (y + h > HEIGHT) h = HEIGHT - y;
    if (w > 0 && h > 0)
        lcd_solid_rectangle(colour, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h);
}

/* clear a text row and print a string centred on it */
static void put_row(int row, const char *str, uint16_t fg)
{
    lcd_solid_rectangle(COL_BG, 0, (uint16_t)(row * GLYPH_HEIGHT), WIDTH, GLYPH_HEIGHT);
    int len = (int)strlen(str);
    int col = (TCOLS - len) / 2;
    if (col < 0) col = 0;
    lcd_set_foreground(fg);
    lcd_putstr((uint8_t)col, (uint8_t)row, str);
}

/* print left-aligned at a given text column/row, clearing just that span */
static void put_at(int col, int row, const char *str, uint16_t fg)
{
    lcd_solid_rectangle(COL_BG, (uint16_t)(col * 8), (uint16_t)(row * GLYPH_HEIGHT),
                         (uint16_t)((TCOLS - col) * 8), GLYPH_HEIGHT);
    lcd_set_foreground(fg);
    lcd_putstr((uint8_t)col, (uint8_t)row, str);
}

/* Prints a string centred across the board's width on a text row. Unlike
 * put_row and put_at it clears nothing, so it can be used for text drawn
 * over a box in the middle of the board. */
static void put_in_board(int row, const char *str, uint16_t fg)
{
    int len = (int)strlen(str);
    int col = BOARD_COL + (BOARD_COLS - len) / 2;
    if (col < BOARD_COL)
        col = BOARD_COL;
    lcd_set_foreground(fg);
    lcd_putstr((uint8_t)col, (uint8_t)row, str);
}

/* one board cell; colour COL_BG clears it back to background, leaving the
 * 1px COL_GRID border (drawn once by draw_board_frame) visible */
static void draw_cell(int col, int row, uint16_t colour)
{
    if (row < 0)
        return;
    fill(colour, BOARD_X + col * CELL + 1, BOARD_Y + row * CELL + 1, CELL - 2, CELL - 2);
}

/* Draws the empty board once: a white frame just outside it so the player can
 * see the movement limits, then a solid grid-colour rectangle with every cell
 * punched out to background, which leaves a 1px grid line between cells. */
static void draw_board_frame(void)
{
    fill(COL_WHITE, BOARD_X - BOARD_BORDER, BOARD_Y - BOARD_BORDER,
         BOARD_PX_W + 2 * BOARD_BORDER, BOARD_PX_H + 2 * BOARD_BORDER);

    fill(COL_GRID, BOARD_X, BOARD_Y, BOARD_PX_W, BOARD_PX_H);
    for (int r = 0; r < BOARD_H; r++)
        for (int c = 0; c < BOARD_W; c++)
            draw_cell(c, r, COL_BG);
}

/* redraw every locked cell (used after a line clear collapses rows) */
static void draw_board_full(void)
{
    for (int r = 0; r < BOARD_H; r++)
        for (int c = 0; c < BOARD_W; c++)
            draw_cell(c, r, board[r][c] ? PIECE_COLOUR[board[r][c] - 1] : COL_BG);
}

/* Redraws the falling piece: erases its previous cells, then draws its
 * current ones. Called whenever it moves, rotates, falls or is spawned. */
static void redraw_falling(void)
{
    cell_t cur[4];
    piece_cells(cur_type, cur_rot, cur_x, cur_y, cur);

    for (int i = 0; i < 4; i++)
        draw_cell(prev_cells[i].x, prev_cells[i].y, COL_BG);
    for (int i = 0; i < 4; i++)
        draw_cell(cur[i].x, cur[i].y, PIECE_COLOUR[cur_type]);

    memcpy(prev_cells, cur, sizeof cur);
}

/* Flashes the completed rows a few times before clear_completed_lines()
 * collapses them. rows[] holds `count` row indices in any order. */
static void flash_rows(const int rows[4], int count)
{
    for (int f = 0; f < CLEAR_FLASH_COUNT; f++) {
        for (int i = 0; i < count; i++)
            fill(COL_WHITE, BOARD_X, BOARD_Y + rows[i] * CELL, BOARD_PX_W, CELL);
        sleep_ms(CLEAR_FLASH_MS);
        for (int i = 0; i < count; i++)
            fill(COL_GRID, BOARD_X, BOARD_Y + rows[i] * CELL, BOARD_PX_W, CELL);
        sleep_ms(CLEAR_FLASH_MS);
    }
}

/* ===================================================================== */
/*  Side panel                                                            */
/* ===================================================================== */
static void draw_panel_labels(void)
{
    static const char *const keys[] = {
        "D-PAD MOVE", "A/UP ROTATE", "B MUTE", "X PAUSE", "Y QUIT",
    };

    fill(COL_BG, PANEL_X, 0, WIDTH - PANEL_X, HEIGHT);
    put_at(PANEL_COL, PANEL_ROW_TITLE, "TETRIS", COL_CYAN);
    put_at(PANEL_COL, PANEL_ROW_SCORE, "SCORE", COL_LABEL);
    put_at(PANEL_COL, PANEL_ROW_LEVEL, "LEVEL", COL_LABEL);
    put_at(PANEL_COL, PANEL_ROW_LINES, "LINES", COL_LABEL);
    put_at(PANEL_COL, PANEL_ROW_NEXT, "NEXT", COL_LABEL);
    for (int i = 0; i < NELEMS(keys); i++)
        put_at(PANEL_COL, PANEL_ROW_KEYS + i, keys[i], COL_LABEL);

    panel_score_shown = 0xFFFFFFFFu;
    panel_level_shown = panel_lines_shown = panel_next_shown = -1;
}

static void update_panel_values(void)
{
    char buf[12];
    if (score != panel_score_shown) {
        snprintf(buf, sizeof buf, "%lu", (unsigned long)score);
        put_at(PANEL_COL, PANEL_ROW_SCORE + 1, buf, COL_WHITE);
        panel_score_shown = score;
    }
    if (level != panel_level_shown) {
        snprintf(buf, sizeof buf, "%d", level);
        put_at(PANEL_COL, PANEL_ROW_LEVEL + 1, buf, COL_WHITE);
        panel_level_shown = level;
    }
    if (lines_total != panel_lines_shown) {
        /* progress toward the next level, e.g. "3/10": a clear, fixed-size
         * objective rather than an ever-growing cumulative total */
        snprintf(buf, sizeof buf, "%d/%d",
                 lines_total % LINES_PER_LEVEL, LINES_PER_LEVEL);
        put_at(PANEL_COL, PANEL_ROW_LINES + 1, buf, COL_WHITE);
        panel_lines_shown = lines_total;
    }
}

static void draw_next_preview(void)
{
    if (next_type == panel_next_shown)
        return;
    panel_next_shown = next_type;

    int px = PANEL_X, py = PANEL_ROW_PREVIEW * GLYPH_HEIGHT;
    fill(COL_BG, px, py, 4 * PREV_CELL, 4 * PREV_CELL);
    for (int i = 0; i < 4; i++) {
        int cx = SHAPES[next_type][0][i][0];
        int cy = SHAPES[next_type][0][i][1];
        fill(PIECE_COLOUR[next_type],
             px + cx * PREV_CELL + 1, py + cy * PREV_CELL + 1,
             PREV_CELL - 2, PREV_CELL - 2);
    }
}

/* ===================================================================== */
/*  Sound effects (short and original, not from the ROM)                  */
/* ===================================================================== */

/* Plays the steps of a sound effect one after another, waiting for each. */
static void play_sfx(const note_t *steps, int count)
{
    for (int i = 0; i < count; i++)
        audio_play_sound_blocking(steps[i].freq, steps[i].freq, steps[i].dur_ms);
}

/* Each effect blocks while it plays and leaves the audio channel silent
 * afterwards, so the ones used during a game finish by telling the music to
 * start its current note again. */
static void snd_lock(void)
{
    play_sfx(SFX_LOCK, NELEMS(SFX_LOCK));
    music_force_resync();
}

static void snd_line_clear(int n)
{
    if (n >= 4)
        play_sfx(SFX_TETRIS, NELEMS(SFX_TETRIS));
    else
        play_sfx(SFX_LINE_CLEAR, NELEMS(SFX_LINE_CLEAR));
    music_force_resync();
}

static void snd_level_up(void)
{
    play_sfx(SFX_LEVEL_UP, NELEMS(SFX_LEVEL_UP));
    music_force_resync();
}

static void snd_game_over(void)
{
    play_sfx(SFX_GAME_OVER, NELEMS(SFX_GAME_OVER));
}

/* ===================================================================== */
/*  Background music: "Korobeiniki"                                       */
/*                                                                        */
/*  MELODY[] (in the config header) is a transcription of the traditional */
/*  Russian folk song, made from scratch with my own choice of octave and */
/*  note lengths. A small sequencer driven by the wall clock                */
/*  (music_update) plays it on a loop through the same PWM channel the    */
/*  sound effects use. A blocking sound effect silences that channel when */
/*  it finishes, so each one ends with music_force_resync(), which makes  */
/*  the next music_update() call start again whichever note the timeline  */
/*  says should be playing, instead of leaving the channel silent.        */
/* ===================================================================== */
static bool     music_on = true;
static uint32_t music_start_ms;
static uint32_t music_total_ms;
static int      music_note_idx = -1;

static void music_start(void)
{
    if (music_total_ms == 0)
        for (int i = 0; i < NELEMS(MELODY); i++)
            music_total_ms += MELODY[i].dur_ms;

    music_start_ms = to_ms_since_boot(get_absolute_time());
    music_note_idx = -1;
}

static void music_stop(void)
{
    audio_stop();
    music_note_idx = -1;
}

static void music_force_resync(void)
{
    music_note_idx = -1;
}

static void music_toggle_mute(void)
{
    music_on = !music_on;
    if (!music_on)
        audio_stop();
    music_note_idx = -1;   /* start the right note again either way */
}

/* Driven by the wall clock: works out which note should be playing now from
 * the elapsed time modulo the tune's total length, and starts it only when
 * that differs from the last note set. */
static void music_update(void)
{
    if (!music_on)
        return;

    uint32_t now     = to_ms_since_boot(get_absolute_time());
    uint32_t elapsed = (now - music_start_ms) % music_total_ms;

    uint32_t acc = 0;
    int idx = 0;
    for (; idx < NELEMS(MELODY) - 1; idx++) {
        if (elapsed < acc + MELODY[idx].dur_ms)
            break;
        acc += MELODY[idx].dur_ms;
    }

    if (idx != music_note_idx) {
        music_note_idx = idx;
        if (MELODY[idx].freq)
            audio_play_sound(MELODY[idx].freq, MELODY[idx].freq);
        else
            audio_stop();
    }
}

/* ===================================================================== */
/*  Buttons                                                               */
/* ===================================================================== */
/* Waits for a fresh button press and returns it as an input event, so a
 * caller can test for a particular button or just ignore the result. */
static input_event_t wait_any_key(void)
{
    return input_wait_press();
}

/* Silences the music, shows the quit prompt (in a box over the board during
 * a game, on a cleared screen otherwise) and waits for a button. True only
 * for Y (the quit button again) in either case; any other button means no.
 * Waiting drains the input, so during a game the caller has to put the
 * screen and timers back (see resume_play) if the answer is no. */
static bool confirm_quit(bool over_board)
{
    input_event_t ev;

    audio_stop();
    draw_quit_prompt(over_board);
    ev = wait_any_key();
    return ev.action == ACT_QUIT || ev.action == ACT_YES;
}

/* ===================================================================== */
/*  Screens                                                               */
/* ===================================================================== */
static void splash_screen(void)
{
    lcd_clear_screen();
    put_row(SPLASH_ROW_TITLE,       "TETRIS",                                COL_CYAN);
    put_row(SPLASH_ROW_VERSION,     VERSION,                                 COL_CYAN);
    put_row(SPLASH_ROW_AUTHOR,      "BY THOMAS DZUBIN",                      COL_LABEL);
    put_row(SPLASH_ROW_ORIGIN,      "Learned from decompiling the",          COL_LABEL);
    put_row(SPLASH_ROW_ORIGIN + 1,  "real Game Boy Tetris ROM in",           COL_LABEL);
    put_row(SPLASH_ROW_ORIGIN + 2,  "Ghidra (clean-room version)",           COL_LABEL);
    put_row(SPLASH_ROW_MUSIC,       "Music: \"Korobeiniki\", trad.",         COL_LABEL);
    put_row(SPLASH_ROW_MUSIC + 1,   "Russian folk tune (1800s)",             COL_LABEL);
    put_row(SPLASH_ROW_START,       "PRESS ANY BUTTON TO START",             COL_WHITE);
    put_row(SPLASH_ROW_KEYS,        "D-PAD move/drop, A/UP rotate,",         COL_LABEL);
    put_row(SPLASH_ROW_KEYS + 1,    "B mute, X pause,",                      COL_LABEL);
    put_row(SPLASH_ROW_KEYS + 2,    "Y quit to the game menu",               COL_LABEL);
}

/* The pause box: "PAUSED" on the middle row of the overlay. The text goes
 * through put_in_board, which clears nothing around it. */
static void draw_pause_overlay(void)
{
    fill(COL_OVERLAY, OVERLAY_BOX_X, OVERLAY_BOX_Y, OVERLAY_BOX_W, OVERLAY_BOX_H);
    put_in_board(OVERLAY_ROW_TOP + 1, "PAUSED", COL_YELLOW);
}

/* The quit prompt: three lines in the same box as the pause overlay when the
 * board is on screen, or on a cleared screen (the splash screen) when not. */
static void draw_quit_prompt(bool over_board)
{
    if (over_board) {
        fill(COL_OVERLAY, OVERLAY_BOX_X, OVERLAY_BOX_Y, OVERLAY_BOX_W, OVERLAY_BOX_H);
        put_in_board(OVERLAY_ROW_TOP,     "QUIT GAME?",         COL_YELLOW);
        put_in_board(OVERLAY_ROW_TOP + 1, "Y = YES",            COL_WHITE);
        put_in_board(OVERLAY_ROW_TOP + 2, "ANY OTHER = NO", COL_WHITE);
    } else {
        lcd_clear_screen();
        put_row(OVERLAY_ROW_TOP,     "QUIT GAME?",         COL_YELLOW);
        put_row(OVERLAY_ROW_TOP + 1, "Y = YES",            COL_WHITE);
        put_row(OVERLAY_ROW_TOP + 2, "ANY OTHER BUTTON = NO", COL_WHITE);
    }
}

static void game_over_screen(uint32_t final_score)
{
    char buf[24];
    snd_game_over();
    put_row(GAMEOVER_ROW_TITLE, "GAME OVER", COL_RED);
    snprintf(buf, sizeof buf, "SCORE %lu", (unsigned long)final_score);
    put_row(GAMEOVER_ROW_SCORE, buf, COL_WHITE);
    put_row(GAMEOVER_ROW_PROMPT, "PRESS ANY BUTTON", COL_LABEL);
    wait_any_key();
}

/* ===================================================================== */
/*  Main gameplay loop                                                    */
/* ===================================================================== */

/* Carries on with play after the pause box or the quit prompt covered the
 * board. It redraws the board and the falling piece, restarts the fall timer
 * so the piece does not jump a row, and forgets any held keys: key events
 * are ignored while paused and the quit prompt drains the keyboard, so a key
 * release during either is lost and the piece would keep moving by itself. */
static void resume_play(void)
{
    left_held = right_held = down_held = false;
    paused = false;
    draw_board_full();
    redraw_falling();
    last_gravity_ms = to_ms_since_boot(get_absolute_time());
    music_force_resync();
}

static void play_game(void)
{
    rng_stir();         /* the time of the player's key press is unpredictable */

    memset(board, 0, sizeof board);
    score = 0;
    level = 0;
    lines_total = 0;
    paused = false;
    game_over = false;
    left_held = right_held = down_held = false;

    lcd_clear_screen();
    draw_board_frame();
    draw_panel_labels();

    next_type = (int)(rng_next() % NUM_PIECES);   /* seed the "next" slot */
    spawn_piece();
    redraw_falling();
    update_panel_values();

    last_gravity_ms = to_ms_since_boot(get_absolute_time());
    music_start();

    for (;;) {
        input_event_t ev;

        while (input_poll(&ev)) {
            bool pressed = (ev.phase == PHASE_PRESS);

            if (ev.action == ACT_QUIT && pressed) {
                if (confirm_quit(true)) {
                    quit_requested = true;
                    music_stop();
                    return;                 /* back to the game menu */
                }

                /* Declined, so play resumes, whether or not it was paused
                 * before. */
                resume_play();
                continue;
            }

            if (ev.action == ACT_LEVEL && pressed)     /* the B button */
                music_toggle_mute();

            if (ev.action == ACT_CONFIRM && pressed) {  /* the X button */
                if (paused) {
                    resume_play();
                } else {
                    paused = true;
                    audio_stop();
                    draw_pause_overlay();
                }
            }

            if (!paused) {
                if (ev.action == ACT_LEFT) {
                    if (pressed) {
                        left_held = true;
                        if (try_move(-1, 0)) redraw_falling();
                        left_repeat_at = to_ms_since_boot(get_absolute_time()) + DAS_DELAY_MS;
                    } else if (ev.phase == PHASE_RELEASE) {
                        left_held = false;
                    }
                } else if (ev.action == ACT_RIGHT) {
                    if (pressed) {
                        right_held = true;
                        if (try_move(1, 0)) redraw_falling();
                        right_repeat_at = to_ms_since_boot(get_absolute_time()) + DAS_DELAY_MS;
                    } else if (ev.phase == PHASE_RELEASE) {
                        right_held = false;
                    }
                } else if (ev.action == ACT_DOWN) {
                    down_held = (pressed || ev.phase == PHASE_HOLD);
                } else if (ev.action == ACT_JUMP && pressed) {     /* the A button */
                    if (try_rotate(+1)) redraw_falling();
                } else if (ev.action == ACT_UP && pressed) {
                    if (try_rotate(-1)) redraw_falling();
                }
            }
        }

        if (game_over) {
            music_stop();
            game_over_screen(score);
            return;
        }

        if (!paused) {
            uint32_t now = to_ms_since_boot(get_absolute_time());

            music_update();

            if (left_held && now >= left_repeat_at) {
                if (try_move(-1, 0)) redraw_falling();
                left_repeat_at = now + DAS_REPEAT_MS;
            }
            if (right_held && now >= right_repeat_at) {
                if (try_move(1, 0)) redraw_falling();
                right_repeat_at = now + DAS_REPEAT_MS;
            }

            int interval = down_held ? SOFT_DROP_MS : gravity_ms_for_level(level);
            if (now - last_gravity_ms >= (uint32_t)interval) {
                last_gravity_ms = now;
                if (try_move(0, 1)) {
                    redraw_falling();
                } else {
                    lock_piece();
                    clear_completed_lines();
                    spawn_piece();

                    /* The sounds and the line clear flash block for a while,
                     * so the new piece gets a full fall interval from now. */
                    last_gravity_ms = to_ms_since_boot(get_absolute_time());
                    if (!game_over) redraw_falling();
                }
            }

            update_panel_values();
        }

        sleep_ms(IDLE_SLEEP_MS);
    }
}
