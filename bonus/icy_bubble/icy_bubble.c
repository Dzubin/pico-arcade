/*
 *  Icy Bubble
 *  ===========================================
 *
 *  A bubble-shooting puzzle game for the ClockworkPi PicoCalc, in the style of
 *  the single-player Linux freeware game Frozen Bubble (see the README's
 *  Acknowledgements; none of its code, art, music or levels is used). A launcher at
 *  the bottom of the board aims and fires coloured bubbles up a hexagonal
 *  grid of bubbles that hangs from the ceiling. A shot that lands next to two
 *  or more bubbles of its own colour pops all of the group; bubbles left
 *  hanging with no path to the ceiling fall. After MISSES_START shots in a
 *  row that pop nothing the ceiling comes down one row. Clear the board to
 *  go to the next level; a bubble reaching LOSE_ROW ends the game.
 *
 *  The board is 8 bubbles wide and 12 rows tall, drawn with 18 pixel bubbles
 *  on the left of the 240 x 240 Picosystem screen, with a side panel on the
 *  right (level, score, the next bubble, a gauge of misses left before the
 *  ceiling drops, and the mascot). The board is never kept as a picture: the
 *  grid is data and a few lines at a time are drawn from it, straight to the
 *  LCD. There is no floating point: aiming uses the sine and cosine tables in
 *  the constants header.
 *
 *  Controls (the buttons come in as actions from the shared button module)
 *      LEFT / RIGHT ... aim the launcher, one degree per press, repeating
 *                       while held
 *      A or UP ........ fire
 *      DOWN ........... point the launcher straight up
 *      B .............. sound on or off
 *      X or Y ......... pause; Y again leaves the game, any other button
 *                       carries on
 *
 *  icy_bubble_const.h holds every constant, table and level. icy_bubble_run()
 *  is the whole game: it returns to the game menu when the player quits.
 *
 *  Author: Thomas Dzubin
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "lcd.h"          /* WIDTH, HEIGHT, GLYPH_HEIGHT, RGB(), lcd_*()      */
#include "audio.h"        /* audio_play_sound(), audio_stop()                 */
#include "buttons.h"      /* input_event_t, input_poll(), ACT_* actions       */

#include "icy_bubble_const.h"   /* every constant and screen position */

/* The clock and the sleep, the only machine calls outside the shared layer */
static uint32_t plat_now_ms(void)             { return to_ms_since_boot(get_absolute_time()); }
static void     plat_sleep_ms(uint32_t ms)    { sleep_ms(ms); }

/* ===================================================================== */
/*  Types and state                                                       */
/* ===================================================================== */
typedef struct {
    int x;                /* left edge in the playfield                   */
    int y16;              /* top edge, in 1/16 pixel                      */
    int vy;               /* downward speed, 1/16 pixel per frame         */
    int colour;
} fall_t;

typedef struct {
    bool fire, pause, centre, mute;
} input_t;

enum { RESULT_WON, RESULT_LOST, RESULT_QUIT };

typedef struct {
    char name[NAME_MAX + 1];
    int level;                  /* the furthest level that game reached     */
    unsigned long score;
} score_t;

static uint8_t  grid[GRID_ROWS][GRID_COLS];   /* 0 empty, 1..8 a colour    */
static int      drops;                        /* times the ceiling dropped */
static uint16_t spr[SPR_COUNT][BUB_D * BUB_D];
static uint16_t strip[FIELD_W * STRIP_ROWS];
static fall_t   fall[FALL_MAX];
static int      nfall;

static bool show_pointer, show_loaded, flying;
static int  aim;                              /* degrees, -80 to 80        */
static int  loaded, next_colour;
static int  fly_x, fly_y, fly_vx, fly_vy;     /* centre, 1/16 pixel        */
static int  score, misses, level_no;

static bool     left_held, right_held;
static int      aim_dir;
static uint32_t aim_next_ms;
static uint32_t frame_next_ms;
static uint32_t rng_state = RNG_SEED;

static score_t  scores[SCORE_ENTRIES];        /* best first                 */
static int      score_count;
static int      start_level = 1;              /* chosen in the menu         */

static int      slide_px;                     /* how far the board has slid down while the ceiling drops */
static bool     warn_phase;                   /* the last-shot warning is lit this half second */
static uint32_t warn_next_ms;
static uint32_t hurry_start_ms;               /* when the player began to wait */
static int      hurry_shown;                  /* the countdown figure on screen, or -1 */

static bool              sound_on = true;
static const snd_step_t *snd_cur;             /* the effect playing, or NULL */
static int               snd_n, snd_i;        /* its length and current step */
static uint32_t          snd_until_ms;        /* when the current step ends  */

/* ===================================================================== */
/*  Forward declarations (so the entry point can sit at the top)          */
/* ===================================================================== */
static void clear_row(int row);
static void put_row(int row, const char *str, uint16_t fg);
static void panel_text(int row, const char *str, uint16_t fg);

static void drain_keys(void);
static input_action_t wait_any_key(void);
static input_t poll_input(void);
static void frame_wait(void);

static uint32_t rng_next(void);
static void make_sprites(void);

static void snd_start(int effect);
static void snd_tick(void);
static void toggle_sound(void);
static void wait_ms(uint32_t ms);

static bool title_menu(void);
static void scores_screen(void);
static void enter_score(unsigned long points, int level);
static void run_game(int first_level);
static int  play_level(int level);

static int  row_wide(int r);
static int  row_cols(int r);
static int  row_offset(int r);
static int  neighbours(int r, int c, int *nr, int *nc);
static int  collect_group(int r0, int c0, uint8_t *list);
static int  remove_orphans(bool collect);
static int  count_bubbles(void);
static int  pick_colour(void);
static void fix_colours(void);
static void load_level(int n);
static void drop_ceiling(void);
static void slide_ceiling(void);
static void build_random_level(int n);
static bool lowest_row_hit(void);
static void draw_miss_label(void);
static void hurry_reset(void);

static void compose_line(int py, int x0, int w, uint16_t *out);
static void render(int x, int y, int w, int h);
static void render_field(void);
static void render_launcher(void);

static void blit_on_black(const uint16_t *px, int x, int y, int w, int h);
static void draw_panel_static(void);
static void draw_score(void);
static void draw_gauge(void);
static void draw_next(void);
static void draw_mascot(int mood);

static bool fly_step(void);
static void land_shot(void);
static bool resolve_shot(int r, int c);
static void animate_fall(void);
static void show_message(const char *l1, const char *l2, uint16_t fg);
static bool pause_game(void);

/* ===================================================================== */
/*  The entry point: the title menu, then a game, until Back is chosen    */
/* ===================================================================== */
void icy_bubble_run(void)
{
    lcd_set_background(COL_BG);
    make_sprites();
    snd_cur = NULL;
    for (;;) {
        if (!title_menu())    /* false when the player leaves for the game menu */
            break;
        run_game(start_level - 1);    /* returns at game over, a win, or a quit */
    }
    audio_stop();
}

/* ===================================================================== */
/*  Button helpers                                                        */
/* ===================================================================== */
static void drain_keys(void)
{
    input_drain();
    left_held = right_held = false;
    aim_dir = 0;
}

/* Waits for a fresh button press and returns its action, keeping the sound
 * going. The time the player took mixes into the random number generator. */
static input_action_t wait_any_key(void)
{
    input_event_t ev;

    drain_keys();
    for (;;) {
        if (input_poll(&ev) && ev.phase == PHASE_PRESS) {
            rng_state ^= plat_now_ms() * RNG_TIME_MIX;
            drain_keys();
            return ev.action;
        }
        snd_tick();
        plat_sleep_ms(POLL_MS);
    }
}

/* Reads the buttons waiting. LEFT and RIGHT set the held flags; the other
 * buttons are one-shot events returned to the caller. */
static input_t poll_input(void)
{
    input_t in = { false, false, false, false };
    input_event_t ev;

    for (int n = 0; n < POLL_EVENTS_MAX; n++) {
        if (!input_poll(&ev))
            break;
        bool down = (ev.phase == PHASE_PRESS || ev.phase == PHASE_HOLD);

        if (ev.action == ACT_LEFT)
            left_held = down;
        else if (ev.action == ACT_RIGHT)
            right_held = down;
        if (ev.phase != PHASE_PRESS)
            continue;
        if (ev.action == ACT_JUMP || ev.action == ACT_UP)
            in.fire = true;
        else if (ev.action == ACT_DOWN)
            in.centre = true;
        else if (ev.action == ACT_CONFIRM || ev.action == ACT_QUIT)
            in.pause = true;
        else if (ev.action == ACT_LEVEL)
            in.mute = true;
    }
    return in;
}


/* ===================================================================== */
/*  Drawing helpers                                                       */
/* ===================================================================== */
static void clear_row(int row)
{
    lcd_solid_rectangle(COL_BG, 0, (uint16_t)(row * GLYPH_HEIGHT), WIDTH,
                        GLYPH_HEIGHT);
}

/* clear a row and print a string centred on it */
static void put_row(int row, const char *str, uint16_t fg)
{
    clear_row(row);
    int len = (int)strlen(str);
    int col = (TCOLS - len) / 2;
    if (col < 0)
        col = 0;
    lcd_set_foreground(fg);
    lcd_putstr((uint8_t)col, (uint8_t)row, str);
}

/* clear one text row of the side panel and print a string at its left */
static void panel_text(int row, const char *str, uint16_t fg)
{
    char line[PANEL_COLS + 1];

    lcd_solid_rectangle(COL_BG, PANEL_X, (uint16_t)(row * GLYPH_HEIGHT), PANEL_W,
                        GLYPH_HEIGHT);
    snprintf(line, sizeof line, "%s", str);     /* never longer than the panel */
    lcd_set_foreground(fg);
    lcd_putstr(PANEL_COL, (uint8_t)row, line);
}

/* Starts the hurry-up timer afresh and takes its countdown off the screen. */
static void hurry_reset(void)
{
    hurry_start_ms = plat_now_ms();
    if (hurry_shown >= 0)
        panel_text(PROW_HURRY, "", COL_WHITE);
    hurry_shown = -1;
}

/* Holds the game to one step every FRAME_MS. */
static void frame_wait(void)
{
    uint32_t now = plat_now_ms();

    while ((int32_t)(now - frame_next_ms) < 0) {
        snd_tick();
        plat_sleep_ms(1);
        now = plat_now_ms();
    }
    frame_next_ms += FRAME_MS;
    if ((int32_t)(now - frame_next_ms) > FRAME_LATE_MAX * FRAME_MS)
        frame_next_ms = now + FRAME_MS;     /* fell behind: do not rush to catch up */
}

/* ===================================================================== */
/*  Sound: one voice playing a list of steps, moved on by snd_tick()      */
/* ===================================================================== */
static void snd_play_step(void)
{
    if (snd_cur[snd_i].hz)
        audio_play_sound(snd_cur[snd_i].hz, snd_cur[snd_i].hz);
    else
        audio_stop();
    snd_until_ms = plat_now_ms() + snd_cur[snd_i].ms;
}

/* Starts an effect, cutting off the one playing. Does nothing when muted. */
static void snd_start(int effect)
{
    if (!sound_on)
        return;
    snd_cur = snd_effects[effect].steps;
    snd_n = snd_effects[effect].count;
    snd_i = 0;
    snd_play_step();
}

/* Moves to the next step when the current one is over; called from every
 * place the program waits, so the sounds keep their timing. */
static void snd_tick(void)
{
    if (!snd_cur || (int32_t)(plat_now_ms() - snd_until_ms) < 0)
        return;
    if (++snd_i >= snd_n) {
        audio_stop();
        snd_cur = NULL;
        return;
    }
    snd_play_step();
}

static void draw_sound_line(void)
{
    panel_text(PROW_SOUND, sound_on ? "B: SND ON" : "B: SND OFF", COL_WHITE);
}

static void set_sound(bool on)
{
    sound_on = on;
    if (!sound_on) {
        snd_cur = NULL;
        audio_stop();
    }
}

static void toggle_sound(void)
{
    set_sound(!sound_on);
    draw_sound_line();
}

/* Waits for ms milliseconds, keeping the sound going. */
static void wait_ms(uint32_t ms)
{
    uint32_t end = plat_now_ms() + ms;

    while ((int32_t)(plat_now_ms() - end) < 0) {
        snd_tick();
        plat_sleep_ms(1);
    }
}

/* xorshift32: small, quick and good enough to pick a colour */
static uint32_t rng_next(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* ===================================================================== */
/*  Sprites, made once at start: shaded round bubbles, 24 x 24            */
/* ===================================================================== */
static uint16_t clamp_rgb(int r, int g, int b)
{
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    uint16_t v = RGB(r, g, b);
    return v == SPRITE_CLEAR ? (uint16_t)(SPRITE_CLEAR + 1) : v;
}

static void make_sprites(void)
{
    for (int s = 1; s < SPR_COUNT; s++) {
        int br = bubble_rgb[s][0], bg = bubble_rgb[s][1], bb = bubble_rgb[s][2];

        for (int y = 0; y < BUB_D; y++) {
            for (int x = 0; x < BUB_D; x++) {
                /* work in half pixels so the centre is a whole number */
                int dx = 2 * x - (BUB_D - 1), dy = 2 * y - (BUB_D - 1);
                int d2 = dx * dx + dy * dy;
                uint16_t v;

                if (d2 > SHADE_RADIUS_D2) {
                    v = SPRITE_CLEAR;
                } else if (s >= SPR_BURST) {
                    const short *ring = burst_ring[s - SPR_BURST];

                    v = (d2 < ring[0] || d2 > ring[1]) ? SPRITE_CLEAR : clamp_rgb(br, bg, bb);
                } else if (d2 > SHADE_OUTLINE_D2) {
                    v = clamp_rgb(br * SHADE_OUTLINE_PCT / 100, bg * SHADE_OUTLINE_PCT / 100,
                                  bb * SHADE_OUTLINE_PCT / 100);
                } else {
                    int pct = 100 - (100 - SHADE_EDGE_PCT) * d2 / SHADE_RADIUS_D2;
                    int hx = dx + HILITE_CX, hy = dy + HILITE_CY;
                    int hd2 = hx * hx + hy * hy;
                    int add = hd2 < HILITE_D2 ? (HILITE_D2 - hd2) * HILITE_GAIN : 0;

                    v = clamp_rgb(br * pct / 100 + add, bg * pct / 100 + add, bb * pct / 100 + add);
                }
                spr[s][y * BUB_D + x] = v;
            }
        }
    }
}

/* ===================================================================== */
/*  The grid: hex geometry, groups, orphans                               */
/* ===================================================================== */
/* The ceiling's drops swap which rows are wide, so a bubble keeps its x. */
static int row_wide(int r)   { return ((r + drops) & 1) == 0; }
static int row_cols(int r)   { return row_wide(r) ? GRID_COLS : GRID_COLS - 1; }
static int row_offset(int r) { return row_wide(r) ? 0 : HALF_OFFSET; }

/* The cells touching (r, c): the two beside it and up to four in the rows
 * above and below. Returns how many were stored in nr[] and nc[]. */
static int neighbours(int r, int c, int *nr, int *nc)
{
    int n = 0;
    int first = row_wide(r) ? c - 1 : c;        /* leftmost column above and below */

    if (c > 0) {
        nr[n] = r;
        nc[n++] = c - 1;
    }
    if (c + 1 < row_cols(r)) {
        nr[n] = r;
        nc[n++] = c + 1;
    }
    for (int dr = -1; dr <= 1; dr += 2) {
        int rr = r + dr;

        if (rr < 0 || rr >= GRID_ROWS)
            continue;
        for (int k = 0; k < 2; k++) {
            int cc = first + k;

            if (cc >= 0 && cc < row_cols(rr)) {
                nr[n] = rr;
                nc[n++] = cc;
            }
        }
    }
    return n;
}

/* The bubbles of one colour joined to (r0, c0); list holds r * GRID_COLS + c. */
static int collect_group(int r0, int c0, uint8_t *list)
{
    static uint8_t seen[GRID_ROWS][GRID_COLS];
    int colour = grid[r0][c0], n = 1;

    memset(seen, 0, sizeof seen);
    list[0] = (uint8_t)(r0 * GRID_COLS + c0);
    seen[r0][c0] = 1;
    for (int i = 0; i < n; i++) {
        int nr[6], nc[6];
        int k = neighbours(list[i] / GRID_COLS, list[i] % GRID_COLS, nr, nc);

        for (int j = 0; j < k; j++) {
            if (grid[nr[j]][nc[j]] == colour && !seen[nr[j]][nc[j]]) {
                seen[nr[j]][nc[j]] = 1;
                list[n++] = (uint8_t)(nr[j] * GRID_COLS + nc[j]);
            }
        }
    }
    return n;
}

/* Takes away every bubble with no path to the ceiling. If collect is true
 * they are added to the falling list (to be drawn dropping); either way they
 * leave the grid. Returns how many there were. */
static int remove_orphans(bool collect)
{
    static uint8_t attached[GRID_ROWS][GRID_COLS];
    uint8_t queue[GRID_ROWS * GRID_COLS];
    int n = 0, removed = 0;

    memset(attached, 0, sizeof attached);
    if (drops < GRID_ROWS) {
        for (int c = 0; c < row_cols(drops); c++) {
            if (grid[drops][c]) {
                attached[drops][c] = 1;
                queue[n++] = (uint8_t)(drops * GRID_COLS + c);
            }
        }
    }
    for (int i = 0; i < n; i++) {
        int nr[6], nc[6];
        int k = neighbours(queue[i] / GRID_COLS, queue[i] % GRID_COLS, nr, nc);

        for (int j = 0; j < k; j++) {
            if (grid[nr[j]][nc[j]] && !attached[nr[j]][nc[j]]) {
                attached[nr[j]][nc[j]] = 1;
                queue[n++] = (uint8_t)(nr[j] * GRID_COLS + nc[j]);
            }
        }
    }
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            if (!grid[r][c] || attached[r][c])
                continue;
            if (collect && nfall < FALL_MAX) {
                fall[nfall].x = row_offset(r) + c * BUB_D;
                fall[nfall].y16 = r * ROW_PITCH * 16;
                fall[nfall].vy = 0;
                fall[nfall].colour = grid[r][c];
                nfall++;
            }
            grid[r][c] = 0;
            removed++;
        }
    }
    return removed;
}

static int count_bubbles(void)
{
    int n = 0;

    for (int r = 0; r < GRID_ROWS; r++)
        for (int c = 0; c < GRID_COLS; c++)
            if (grid[r][c])
                n++;
    return n;
}

/* A colour chosen at random from those still on the board. */
static int pick_colour(void)
{
    int present[BUB_COLOURS + 1] = { 0 };
    int list[BUB_COLOURS], n = 0;

    for (int r = 0; r < GRID_ROWS; r++)
        for (int c = 0; c < GRID_COLS; c++)
            if (grid[r][c] >= 1 && grid[r][c] <= BUB_COLOURS)
                present[grid[r][c]] = 1;
    for (int k = 1; k <= BUB_COLOURS; k++)
        if (present[k])
            list[n++] = k;
    return n ? list[rng_next() % (uint32_t)n] : 1;
}

/* After a shot the loaded and next bubbles may be a colour no longer on the
 * board; those are swapped for one that is. */
static void fix_colours(void)
{
    int present[BUB_COLOURS + 1] = { 0 };

    for (int r = 0; r < GRID_ROWS; r++)
        for (int c = 0; c < GRID_COLS; c++)
            if (grid[r][c] >= 1 && grid[r][c] <= BUB_COLOURS)
                present[grid[r][c]] = 1;
    if (!loaded || !present[loaded])
        loaded = pick_colour();
    if (!next_colour || !present[next_colour])
        next_colour = pick_colour();
}

/* Level n (0 is the first) after the hand-made ones: a made-up board that has
 * more colours and rows the further the game goes. */
static void build_random_level(int n)
{
    int colours = RANDOM_COLOURS_START + n / RANDOM_COLOURS_EVERY;
    int rows = RANDOM_ROWS_START + n / RANDOM_ROWS_EVERY;

    if (colours > BUB_COLOURS)
        colours = BUB_COLOURS;
    if (rows > RANDOM_ROWS_MAX)
        rows = RANDOM_ROWS_MAX;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < row_cols(r); c++) {
            uint32_t pick = rng_next();

            if (c > 0 && (int)(pick % 100) < RANDOM_COPY_PCT)
                grid[r][c] = grid[r][c - 1];
            else if (r > 0 && (int)((pick >> 8) % 100) < RANDOM_COPY_PCT / 2)
                grid[r][c] = grid[r - 1][c < row_cols(r - 1) ? c : row_cols(r - 1) - 1];
            else
                grid[r][c] = (uint8_t)(1 + (pick >> 16) % (uint32_t)colours);
        }
    }
}

static void load_level(int n)
{
    memset(grid, 0, sizeof grid);
    drops = 0;
    if (n >= LEVEL_COUNT) {
        build_random_level(n - LEVEL_COUNT);
        return;
    }
    for (int r = 0; r < GRID_ROWS && level_rows[n][r]; r++) {
        const char *row = level_rows[n][r];

        for (int c = 0; c < row_cols(r) && row[c]; c++)
            if (row[c] >= '1' && row[c] <= '0' + BUB_COLOURS)
                grid[r][c] = (uint8_t)(row[c] - '0');
    }
    remove_orphans(false);                  /* a pattern may leave strays */
}

/* The ceiling comes down a row, taking the bubbles with it. */
static void drop_ceiling(void)
{
    memmove(&grid[1][0], &grid[0][0], (GRID_ROWS - 1) * GRID_COLS);
    memset(&grid[0][0], 0, GRID_COLS);
    drops++;
}

/* The same, with the board sliding down to its new place first. */
static void slide_ceiling(void)
{
    snd_start(SND_DROP);
    for (int s = 1; s <= SLIDE_STEPS; s++) {
        slide_px = s * SLIDE_STEP_PX;
        render_field();
        frame_wait();
    }
    drop_ceiling();
    slide_px = 0;
    render_field();
}

static bool lowest_row_hit(void)
{
    for (int r = LOSE_ROW; r < GRID_ROWS; r++)
        for (int c = 0; c < GRID_COLS; c++)
            if (grid[r][c])
                return true;
    return false;
}

/* ===================================================================== */
/*  Drawing the playfield, a few lines at a time                          */
/* ===================================================================== */
/* Copies one row of a sprite over a line buffer, skipping see-through pixels.
 * sx is the sprite's left edge in the same coordinates as x0. */
static void put_sprite_row(uint16_t *out, int x0, int w, const uint16_t *src, int sx)
{
    for (int k = 0; k < BUB_D; k++) {
        int px = sx + k - x0;

        if (px >= 0 && px < w && src[k] != SPRITE_CLEAR)
            out[px] = src[k];
    }
}

/* One line of the playfield, from x0 for w pixels: background, ceiling,
 * bubbles, falling bubbles, the launcher pointer, the loaded bubble and a
 * bubble in flight, in that order. While the ceiling drops, slide_px is how
 * far down the ceiling and the bubbles have come. */
static void compose_line(int py, int x0, int w, uint16_t *out)
{
    int ceil_h = drops * ROW_PITCH + slide_px;
    int gy = py - slide_px;             /* the line of the grid on this line */

    for (int i = 0; i < w; i++)
        out[i] = COL_FIELD;
    if (py < ceil_h) {
        for (int i = 0; i < w; i++)
            out[i] = (py >= ceil_h - CEIL_LIP) ? (warn_phase ? COL_YELLOW : COL_WALL) : COL_ICE;
    }
    if (py == LOSE_ROW * ROW_PITCH) {
        for (int i = 0; i < w; i++)
            if (((x0 + i) & 7) < 4)
                out[i] = COL_YELLOW;
    }
    if (py >= BASE_Y) {
        for (int i = 0; i < w; i++) {
            int x = x0 + i;

            if (x >= PIVOT_X - BASE_HALF_W && x < PIVOT_X + BASE_HALF_W)
                out[i] = COL_CYAN;
        }
    }

    if (gy >= 0 && gy < BOARD_H + BUB_D) {
        int rmax = gy / ROW_PITCH;
        int rmin = gy >= BUB_D ? (gy - BUB_D) / ROW_PITCH : 0;

        if (rmax > GRID_ROWS - 1)
            rmax = GRID_ROWS - 1;
        if (rmin < drops)
            rmin = drops;
        for (int r = rmin; r <= rmax; r++) {
            int srow = gy - r * ROW_PITCH;

            if (srow < 0 || srow >= BUB_D)
                continue;
            for (int c = 0; c < row_cols(r); c++) {
                int v = grid[r][c], sx = row_offset(r) + c * BUB_D;

                if (v && sx < x0 + w && sx + BUB_D > x0)
                    put_sprite_row(out, x0, w, &spr[v][srow * BUB_D], sx);
            }
        }
    }

    for (int f = 0; f < nfall; f++) {
        int srow = py - (fall[f].y16 >> 4);

        if (srow >= 0 && srow < BUB_D)
            put_sprite_row(out, x0, w, &spr[fall[f].colour][srow * BUB_D], fall[f].x);
    }

    if (show_pointer) {
        int s = trig_sin[aim + AIM_MAX_DEG], c = trig_cos[aim + AIM_MAX_DEG];
        int ay = PIVOT_Y - py;

        if (ay >= 0 && ay <= POINTER_LEN * c / 256) {
            int xc = PIVOT_X + ay * s / c;
            int slant = (s < 0 ? -s : s) / c;       /* pixels it moves each line */
            int lo = xc - POINTER_HALF_W - slant / 2;
            int hi = xc + POINTER_HALF_W + slant / 2;

            for (int i = 0; i < w; i++)
                if (x0 + i >= lo && x0 + i <= hi)
                    out[i] = COL_YELLOW;
        }
    }
    if (show_loaded && loaded) {
        int srow = py - (PIVOT_Y - BUB_R);

        if (srow >= 0 && srow < BUB_D)
            put_sprite_row(out, x0, w, &spr[loaded][srow * BUB_D], PIVOT_X - BUB_R);
    }
    if (flying) {
        int srow = py - ((fly_y >> 4) - BUB_R);

        if (srow >= 0 && srow < BUB_D)
            put_sprite_row(out, x0, w, &spr[loaded][srow * BUB_D], (fly_x >> 4) - BUB_R);
    }
}

/* Draws the rectangle (x, y, w, h) of the playfield on the LCD. */
static void render(int x, int y, int w, int h)
{
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > FIELD_W)
        w = FIELD_W - x;
    if (y + h > FIELD_H)
        h = FIELD_H - y;
    if (w <= 0 || h <= 0)
        return;
    for (int ys = y; ys < y + h; ys += STRIP_ROWS) {
        int n = (y + h - ys < STRIP_ROWS) ? y + h - ys : STRIP_ROWS;

        for (int i = 0; i < n; i++)
            compose_line(ys + i, x, w, strip + i * w);
        lcd_blit(strip, (uint16_t)(FIELD_X + x), (uint16_t)(FIELD_Y + ys), (uint16_t)w,
                 (uint16_t)n);
    }
}

static void render_field(void)
{
    render(0, 0, FIELD_W, FIELD_H);
}

/* Just the launcher's area: enough for the pointer turning. */
static void render_launcher(void)
{
    render(PIVOT_X - REDRAW_AIM_X, PIVOT_Y - REDRAW_AIM_Y, 2 * REDRAW_AIM_X,
           FIELD_H - (PIVOT_Y - REDRAW_AIM_Y));
}

/* ===================================================================== */
/*  The side panel                                                        */
/* ===================================================================== */
/* Draws w x h pixels (px, with see-through pixels) on a black background. */
static void blit_on_black(const uint16_t *px, int x, int y, int w, int h)
{
    static uint16_t tmp[MASCOT_N * MASCOT_SCALE * MASCOT_N * MASCOT_SCALE];
    int n = w * h;

    for (int i = 0; i < n; i++)
        tmp[i] = px[i] == SPRITE_CLEAR ? (uint16_t)COL_BG : px[i];
    lcd_blit(tmp, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h);
}

static void draw_score(void)
{
    char line[PANEL_COLS + 1];

    snprintf(line, sizeof line, "%lu", (unsigned long)score);
    panel_text(PROW_SCORE, line, COL_WHITE);
}

/* One box for each shot still allowed before the ceiling drops. */
static void draw_gauge(void)
{
    uint16_t on = misses <= MISS_WARN_AT ? COL_YELLOW : COL_GREEN;

    if (warn_phase)
        on = COL_WHITE;                 /* blinks on the last shot before a drop */
    for (int i = 0; i < MISSES_START; i++)
        lcd_solid_rectangle(i < misses ? on : COL_FIELD, (uint16_t)(GAUGE_X + i * GAUGE_STEP),
                            GAUGE_Y, GAUGE_BOX, GAUGE_BOX);
}

/* The label over the gauge, yellow while the last-shot warning is lit. */
static void draw_miss_label(void)
{
    panel_text(PROW_MISS_LBL, "MISSES", warn_phase ? COL_YELLOW : COL_WHITE);
}

/* Redraws everything that blinks with the last-shot warning: the gauge, its
 * label and the ceiling's bright edge (there is none before the first drop). */
static void refresh_warning(void)
{
    draw_gauge();
    draw_miss_label();
    if (drops > 0)
        render(0, drops * ROW_PITCH - CEIL_LIP, FIELD_W, CEIL_LIP);
}

static void draw_next(void)
{
    lcd_solid_rectangle(COL_BG, NEXT_X, NEXT_Y, BUB_D, BUB_D);
    if (next_colour)
        blit_on_black(spr[next_colour], NEXT_X, NEXT_Y, BUB_D, BUB_D);
}

/* The mascot at three times its drawn size, with the eyes of a mood, with its
 * top left corner at (px, py) on the LCD. */
static void draw_mascot_at(int px, int py, int mood)
{
    static uint16_t big[MASCOT_N * MASCOT_SCALE * MASCOT_N * MASCOT_SCALE];
    const int side = MASCOT_N * MASCOT_SCALE;

    for (int y = 0; y < side; y++) {
        int ay = y / MASCOT_SCALE;
        const char *row = mascot_art[ay];

        if (ay == MASCOT_EYE_ROW)
            row = mascot_eyes[mood][0];
        else if (ay == MASCOT_EYE_ROW + 1)
            row = mascot_eyes[mood][1];
        for (int x = 0; x < side; x++) {
            char ch = row[x / MASCOT_SCALE];
            uint16_t v = SPRITE_CLEAR;

            for (int k = 0; k < MASCOT_COLOURS; k++)
                if (mascot_rgb[k][0] == (unsigned char)ch)
                    v = clamp_rgb(mascot_rgb[k][1], mascot_rgb[k][2], mascot_rgb[k][3]);
            big[y * side + x] = v;
        }
    }
    blit_on_black(big, px, py, side, side);
}

static void draw_mascot(int mood)
{
    draw_mascot_at(MASCOT_X, MASCOT_Y, mood);
}

/* Everything on the screen that does not change during a level. */
static void draw_panel_static(void)
{
    char line[PANEL_COLS + 1];

    lcd_clear_screen();
    lcd_solid_rectangle(COL_WALL, FIELD_X - FRAME_W, 0, FRAME_W, HEIGHT);
    lcd_solid_rectangle(COL_WALL, FIELD_X + FIELD_W, 0, FRAME_W, HEIGHT);
    panel_text(PROW_TITLE, "ICY BUBBLE", COL_CYAN);
    snprintf(line, sizeof line, "LEVEL %u", (unsigned)(level_no + 1) % LEVEL_LABEL_MOD);
    panel_text(PROW_LEVEL, line, COL_YELLOW);
    panel_text(PROW_SCORE_LBL, "SCORE", COL_WHITE);
    panel_text(PROW_NEXT_LBL, "NEXT", COL_WHITE);
    draw_miss_label();
    panel_text(PROW_HINT1, "L/R: AIM", COL_WHITE);
    panel_text(PROW_HINT2, "A: FIRE", COL_WHITE);
    panel_text(PROW_HINT3, "X: PAUSE", COL_WHITE);
    draw_sound_line();
}

static void show_message(const char *l1, const char *l2, uint16_t fg)
{
    panel_text(PROW_MSG1, l1, fg);
    panel_text(PROW_MSG2, l2, COL_WHITE);
}

/* ===================================================================== */
/*  Flying, landing, popping, falling                                     */
/* ===================================================================== */
/* One small step of the bubble in flight. Returns true when it has stopped,
 * against the ceiling or another bubble. */
static bool fly_step(void)
{
    fly_x += fly_vx;
    fly_y += fly_vy;

    int cx = fly_x >> 4, cy = fly_y >> 4;

    if (cx < BUB_R) {
        fly_x = 2 * BUB_R * 16 - fly_x;
        fly_vx = -fly_vx;
        cx = fly_x >> 4;
        snd_start(SND_BOUNCE);
    } else if (cx > FIELD_W - BUB_R) {
        fly_x = 2 * (FIELD_W - BUB_R) * 16 - fly_x;
        fly_vx = -fly_vx;
        cx = fly_x >> 4;
        snd_start(SND_BOUNCE);
    }
    if (cy - BUB_R <= drops * ROW_PITCH)
        return true;

    int rc = cy / ROW_PITCH;

    for (int r = rc - 2; r <= rc + 1; r++) {
        if (r < drops || r >= GRID_ROWS)
            continue;
        for (int c = 0; c < row_cols(r); c++) {
            if (!grid[r][c])
                continue;
            int dx = row_offset(r) + c * BUB_D + BUB_R - cx;
            int dy = r * ROW_PITCH + BUB_R - cy;

            if (dx * dx + dy * dy < COLLIDE_D2)
                return true;
        }
    }
    return false;
}

/* Puts the bubble that has stopped into the nearest empty cell. */
static void land_shot(void)
{
    int cx = fly_x >> 4, cy = fly_y >> 4;
    int rc = cy / ROW_PITCH, best_r = -1, best_c = -1, best_d = 0x7FFFFFFF;

    for (int r = rc - 1; r <= rc + 1; r++) {
        if (r < drops || r >= GRID_ROWS)
            continue;
        for (int c = 0; c < row_cols(r); c++) {
            if (grid[r][c])
                continue;
            int dx = row_offset(r) + c * BUB_D + BUB_R - cx;
            int dy = r * ROW_PITCH + BUB_R - cy;
            int d = dx * dx + dy * dy;

            if (d < best_d) {
                best_d = d;
                best_r = r;
                best_c = c;
            }
        }
    }
    if (best_r < 0) {                       /* nowhere left: the board is full */
        best_r = GRID_ROWS - 1;
        best_c = 0;
    }
    grid[best_r][best_c] = (uint8_t)loaded;
    fly_y = best_r;                         /* hand the cell back in the fly_ fields */
    fly_x = best_c;
}

/* Pops the group the new bubble joined, if it makes three. Returns true if
 * anything popped. */
static bool resolve_shot(int r, int c)
{
    uint8_t list[GRID_ROWS * GRID_COLS];
    int n = collect_group(r, c, list);

    if (n < POP_MIN)
        return false;
    snd_start(SND_POP);
    for (int f = 0; f < POP_FRAMES; f++) {      /* a ring that grows */
        for (int i = 0; i < n; i++)
            grid[list[i] / GRID_COLS][list[i] % GRID_COLS] = (uint8_t)(SPR_BURST + f);
        render_field();
        wait_ms(POP_FRAME_MS);
    }
    for (int i = 0; i < n; i++)
        grid[list[i] / GRID_COLS][list[i] % GRID_COLS] = 0;

    int dropped = remove_orphans(true);

    score += n * SCORE_POP + dropped * SCORE_FALL;
    if (dropped > 0)
        snd_start(SND_FALL);
    animate_fall();
    return true;
}

/* The bubbles that lost their hold drop off the bottom of the board. */
static void animate_fall(void)
{
    if (nfall == 0) {
        render_field();
        return;
    }
    while (nfall > 0) {
        render_field();
        frame_wait();
        for (int f = 0; f < nfall; f++) {
            fall[f].y16 += fall[f].vy;
            fall[f].vy += FALL_GRAVITY;
            if ((fall[f].y16 >> 4) > FIELD_H)
                fall[f--] = fall[--nfall];
        }
    }
    render_field();
}

/* ===================================================================== */
/*  Screens                                                               */
/* ===================================================================== */
static void menu_static(void)
{
    lcd_clear_screen();
    put_row(MENU_ROW_TITLE, "ICY BUBBLE", COL_CYAN);
    put_row(MENU_ROW_VERSION, VERSION, COL_CYAN);
    put_row(MENU_ROW_AUTHOR, "BY THOMAS DZUBIN", COL_WHITE);
    draw_mascot_at(MENU_MASCOT_X, MENU_MASCOT_Y, MOOD_NORMAL);
    put_row(MENU_ROW_NOTE, "SCORES ARE NOT SAVED", COL_YELLOW);
    put_row(MENU_ROW_HINT1, "UP/DOWN: CHOOSE  A: SELECT", COL_WHITE);
    put_row(MENU_ROW_HINT2, "LEFT/RIGHT: CHANGE  Y: BACK", COL_WHITE);
}

static void menu_items(int sel)
{
    char text[TCOLS - 3], line[TCOLS + 1];      /* "> " and " <" go round the text */

    for (int i = 0; i < MENU_COUNT; i++) {
        switch (i) {
        case MENU_PLAY:
            snprintf(text, sizeof text, "PLAY");
            break;
        case MENU_LEVEL:
            snprintf(text, sizeof text, "START LEVEL %d", start_level);
            break;
        case MENU_SCORES:
            snprintf(text, sizeof text, "HIGH SCORES");
            break;
        case MENU_SOUND:
            snprintf(text, sizeof text, "SOUND %s", sound_on ? "ON" : "OFF");
            break;
        default:
            snprintf(text, sizeof text, "BACK TO GAME MENU");
            break;
        }
        if (i == sel)
            snprintf(line, sizeof line, "> %s <", text);
        else
            snprintf(line, sizeof line, "%s", text);
        put_row(MENU_ROW_FIRST + i * MENU_ROW_STEP, line, i == sel ? COL_YELLOW : COL_WHITE);
    }
}

/* The title menu. Returns true when Play is chosen, false to go back to the
 * game menu (the last item, or the Y button). */
static bool title_menu(void)
{
    int sel = MENU_PLAY;

    menu_static();
    for (;;) {
        menu_items(sel);
        input_action_t k = wait_any_key();
        bool pick = (k == ACT_JUMP || k == ACT_CONFIRM);

        if (k == ACT_UP) {
            sel = (sel + MENU_COUNT - 1) % MENU_COUNT;
        } else if (k == ACT_DOWN) {
            sel = (sel + 1) % MENU_COUNT;
        } else if (k == ACT_QUIT) {
            return false;
        } else if (sel == MENU_PLAY && pick) {
            return true;
        } else if (sel == MENU_LEVEL && (pick || k == ACT_LEFT || k == ACT_RIGHT)) {
            start_level += (k == ACT_LEFT) ? -1 : 1;
            if (start_level < 1)
                start_level = LEVEL_COUNT;
            if (start_level > LEVEL_COUNT)
                start_level = 1;
        } else if (sel == MENU_SCORES && pick) {
            scores_screen();
            menu_static();
        } else if (sel == MENU_SOUND && (pick || k == ACT_LEFT || k == ACT_RIGHT)) {
            set_sound(!sound_on);
            snd_start(SND_BOUNCE);
        } else if (sel == MENU_QUIT && pick) {
            return false;
        }
    }
}

/* The table of best scores (kept until the Picosystem is switched off); any
 * button goes back. */
static void scores_screen(void)
{
    char line[TCOLS + 1];

    lcd_clear_screen();
    put_row(SCORES_ROW_TITLE, "HIGH SCORES", COL_CYAN);
    if (score_count == 0)
        put_row(SCORES_ROW_FIRST, "NO SCORES YET", COL_WHITE);
    for (int i = 0; i < score_count; i++) {
        snprintf(line, sizeof line, "%2d %-8.8s %7lu  L%d", i + 1, scores[i].name, scores[i].score,
                 scores[i].level);
        put_row(SCORES_ROW_FIRST + i, line, i == 0 ? COL_YELLOW : COL_WHITE);
    }
    put_row(SCORES_ROW_NOTE, "NOT SAVED WHEN SWITCHED OFF", COL_YELLOW);
    put_row(SCORES_ROW_HINT, "ANY BUTTON: BACK", COL_WHITE);
    wait_any_key();
}

/* If points make the table, asks for a name and puts the score in. The name
 * is picked a letter at a time: UP and DOWN change the letter under the mark,
 * RIGHT starts the next letter, LEFT drops the last one, A is done, Y skips. */
static void enter_score(unsigned long points, int level)
{
    char name[NAME_MAX + 1] = { NAME_FIRST_LETTER, '\0' }, line[TCOLS + 1];
    int len = 1, pos = score_count;

    if (points == 0)
        return;
    if (score_count == SCORE_ENTRIES && points <= scores[SCORE_ENTRIES - 1].score)
        return;

    lcd_clear_screen();
    put_row(ENTRY_ROW_TITLE, "NEW HIGH SCORE!", COL_YELLOW);
    snprintf(line, sizeof line, "SCORE %lu", points);
    put_row(ENTRY_ROW_SCORE, line, COL_WHITE);
    put_row(ENTRY_ROW_PROMPT, "PICK YOUR NAME", COL_CYAN);
    put_row(ENTRY_ROW_HINT1, "UP/DOWN: CHANGE LETTER", COL_WHITE);
    put_row(ENTRY_ROW_HINT2, "RIGHT: NEXT  LEFT: BACK UP", COL_WHITE);
    put_row(ENTRY_ROW_HINT3, "A: DONE   Y: SKIP", COL_WHITE);
    for (;;) {
        put_row(ENTRY_ROW_NAME, name, COL_GREEN);
        clear_row(ENTRY_ROW_CURSOR);
        lcd_set_foreground(COL_YELLOW);
        lcd_putstr((uint8_t)((TCOLS - len) / 2 + len - 1), ENTRY_ROW_CURSOR, "^");
        input_action_t k = wait_any_key();

        if (k == ACT_QUIT)
            return;
        if (k == ACT_JUMP || k == ACT_CONFIRM)
            break;
        if (k == ACT_UP)
            name[len - 1] = (name[len - 1] >= NAME_LAST_LETTER) ? NAME_FIRST_LETTER : name[len - 1] + 1;
        else if (k == ACT_DOWN)
            name[len - 1] = (name[len - 1] <= NAME_FIRST_LETTER) ? NAME_LAST_LETTER : name[len - 1] - 1;
        else if (k == ACT_RIGHT && len < NAME_MAX) {
            name[len] = name[len - 1];
            len++;
        } else if (k == ACT_LEFT && len > 1) {
            len--;
        }
        name[len] = '\0';
    }

    while (pos > 0 && scores[pos - 1].score < points)
        pos--;                              /* ties stay above the new score */
    if (score_count < SCORE_ENTRIES)
        score_count++;
    for (int i = score_count - 1; i > pos; i--)
        scores[i] = scores[i - 1];
    snprintf(scores[pos].name, sizeof scores[pos].name, "%s", name);
    scores[pos].level = level > SCORE_LEVEL_MAX ? SCORE_LEVEL_MAX : level;
    scores[pos].score = points;
}

/* The game from first_level (0 for level 1), returning at game over or a quit.
 * After the last hand-made level the levels are made up and never run out. */
static void run_game(int first_level)
{
    score = 0;
    for (int lv = first_level; ; lv++) {
        int res = play_level(lv);

        if (res == RESULT_QUIT) {
            enter_score((unsigned long)score, lv + 1);      /* a good score still counts */
            break;
        }
        if (res == RESULT_LOST) {
            draw_mascot(MOOD_SAD);
            show_message("GAME OVER", "ANY BUTTON", COL_YELLOW);
            wait_any_key();
            enter_score((unsigned long)score, lv + 1);
            break;
        }
        draw_mascot(MOOD_HAPPY);
        if (lv == LEVEL_COUNT - 1)
            show_message("ALL DONE!", "ENDLESS", COL_GREEN);
        else
            show_message("CLEARED", "ANY BUTTON", COL_GREEN);
        wait_any_key();
    }
}

/* A pause button pressed: show PAUSED and wait. Y leaves, any other button
 * carries on. Returns true if the player left. */
static bool pause_game(void)
{
    uint32_t began_ms = plat_now_ms();
    input_event_t ev;

    show_message("PAUSED", "Y: QUIT", COL_YELLOW);
    input_drain();
    for (;;) {
        if (input_poll(&ev) && ev.phase == PHASE_PRESS) {
            if (ev.action == ACT_QUIT)
                return true;
            break;
        }
        snd_tick();
        plat_sleep_ms(POLL_MS);
    }
    panel_text(PROW_MSG1, "", COL_WHITE);
    panel_text(PROW_MSG2, "", COL_WHITE);
    drain_keys();
    hurry_start_ms += plat_now_ms() - began_ms;     /* paused time is not waiting */
    hurry_shown = -1;
    frame_next_ms = plat_now_ms();
    return false;
}

/* One level. Returns RESULT_WON, RESULT_LOST or RESULT_QUIT. */
static int play_level(int level)
{
    level_no = level;
    nfall = 0;
    aim = 0;
    misses = MISSES_START;
    flying = false;
    slide_px = 0;
    warn_phase = false;
    hurry_shown = -1;
    show_pointer = show_loaded = true;
    loaded = next_colour = 0;
    load_level(level);
    fix_colours();

    draw_panel_static();
    draw_score();
    draw_gauge();
    draw_next();
    draw_mascot(MOOD_NORMAL);
    render_field();
    drain_keys();
    frame_next_ms = plat_now_ms();
    hurry_start_ms = plat_now_ms();

    for (;;) {
        frame_wait();
        input_t in = poll_input();
        uint32_t now = plat_now_ms();

        if (in.pause) {
            if (pause_game())
                return RESULT_QUIT;
            continue;
        }
        if (in.mute)
            toggle_sound();

        /* hurry-up: a countdown from HURRY_WARN_MS, then the launcher fires itself */
        uint32_t waited = now - hurry_start_ms;

        if (waited >= HURRY_FIRE_MS) {
            in.fire = true;
        } else if (waited >= HURRY_WARN_MS) {
            int left = (int)((HURRY_FIRE_MS - waited + MS_PER_SECOND - 1) / MS_PER_SECOND);

            if (left != hurry_shown) {
                char msg[PANEL_COLS + 1];

                hurry_shown = left;
                snprintf(msg, sizeof msg, "HURRY! %d", left);
                panel_text(PROW_HURRY, msg, COL_YELLOW);
                snd_start(SND_TICK);
            }
        }

        /* with one miss left before the ceiling drops, the warning blinks */
        if (misses == WARN_AT_MISSES) {
            if ((int32_t)(now - warn_next_ms) >= 0) {
                warn_phase = !warn_phase;
                warn_next_ms = now + WARN_BLINK_MS;
                refresh_warning();
            }
        } else if (warn_phase) {
            warn_phase = false;
            refresh_warning();
        }


        /* aiming: one degree per press, repeating while the key is held */
        int dir = (right_held ? 1 : 0) - (left_held ? 1 : 0);
        int was = aim;

        if (in.centre)
            aim = 0;
        if (dir != aim_dir) {
            aim_dir = dir;
            if (dir) {
                aim += dir;
                aim_next_ms = now + AIM_REPEAT_DELAY_MS;
            }
        } else if (dir) {
            while ((int32_t)(now - aim_next_ms) >= 0) {
                aim += dir;
                aim_next_ms += AIM_REPEAT_MS;
            }
        }
        if (aim > AIM_MAX_DEG)
            aim = AIM_MAX_DEG;
        if (aim < -AIM_MAX_DEG)
            aim = -AIM_MAX_DEG;
        if (aim != was)
            render_launcher();

        if (!in.fire)
            continue;

        /* fire: fly until the bubble stops */
        int idx = aim + AIM_MAX_DEG;

        fly_x = PIVOT_X * 16;
        fly_y = PIVOT_Y * 16;
        fly_vx = trig_sin[idx] * SHOT_STEP_PX * 16 / 256;
        fly_vy = -trig_cos[idx] * SHOT_STEP_PX * 16 / 256;
        flying = true;
        show_loaded = false;
        hurry_reset();
        snd_start(SND_SHOOT);
        draw_mascot(MOOD_NORMAL);

        bool stopped = false, pause_asked = false;

        while (!stopped) {
            int ox = fly_x >> 4, oy = fly_y >> 4;

            frame_wait();
            for (int s = 0; s < SHOT_STEPS_PER_FRAME && !stopped; s++)
                stopped = fly_step();
            render(ox - BUB_R - 2, oy - BUB_R - 2, BUB_D + 4, BUB_D + 4);
            render((fly_x >> 4) - BUB_R - 2, (fly_y >> 4) - BUB_R - 2, BUB_D + 4, BUB_D + 4);
            input_t fin = poll_input();         /* also keeps the FIFO empty */

            if (fin.mute)
                toggle_sound();
            if (fin.pause)
                pause_asked = true;             /* handled once the bubble has landed */
        }
        land_shot();
        flying = false;

        int r = fly_y, c = fly_x;               /* land_shot's answer */
        bool popped = resolve_shot(r, c);
        int mood = MOOD_NORMAL;

        if (popped) {
            misses = MISSES_START;
            mood = MOOD_HAPPY;
        } else if (--misses <= 0) {
            warn_phase = false;                 /* the board slides down a row */
            slide_ceiling();
            misses = MISSES_START;
            mood = MOOD_SAD;
        } else {
            snd_start(SND_LAND);
        }
        remove_orphans(false);

        if (count_bubbles() == 0) {
            score += (level + 1) * 100;
            draw_score();
            render_field();
            snd_start(SND_WIN);
            return RESULT_WON;
        }
        if (lowest_row_hit()) {
            render_field();
            snd_start(SND_LOSE);
            return RESULT_LOST;
        }
        loaded = next_colour;
        next_colour = 0;
        fix_colours();
        show_loaded = true;
        warn_phase = false;
        hurry_reset();
        draw_score();
        draw_gauge();
        draw_miss_label();
        draw_next();
        draw_mascot(mood);
        render_field();
        if (pause_asked && pause_game())
            return RESULT_QUIT;
    }
}
