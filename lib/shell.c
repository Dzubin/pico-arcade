/* shell.c: the program around the games: splash screen, menu, help card, the
 * game being played, result screen, input, battery message and idle standby.
 * It is handed a list of games, so it serves the whole arcade or one game.
 * Author: Thomas Dzubin.
 *
 * How it works, in short:
 *   - The program is a "state machine". The variable mode says which screen
 *     is showing (splash, menu, help card, play, result) and each screen has
 *     its own function that draws one frame and looks at the buttons.
 *   - shell_run() is the main loop. It runs 30 times a second: read the
 *     buttons, call the function for the current screen, draw the battery
 *     warning if needed, update the sound, send the picture to the screen,
 *     then sleep until the next frame is due.
 *   - A screen changes by setting mode (and mode_tick back to 0).
 *   - While a game is being played, play_frame() just calls the game's own
 *     step function once a frame; the game does everything else.
 */
#include <stdio.h>
#include <string.h>

#include "shell.h"
#include "shell_consts.h"
#include "gfx.h"
#include "platform.h"
#include "player.h"
#include "scores.h"
#include "snd.h"
#include "ui.h"
#include "util.h"

/* Which screen is being shown. An enum numbers the names 0, 1, 2... */
enum {
    MODE_SPLASH,        /* the title screen */
    MODE_MENU,          /* choosing a game */
    MODE_HELP,          /* the how to play card */
    MODE_PLAY,          /* a game is running */
    MODE_RESULT,        /* the round has ended */
    MODE_CLEAR,         /* asking whether to clear the saved scores */
    MODE_SCORES         /* the top three of the chosen game */
};

/* Forward declarations. A C function must be declared before it is used, and
 * shell_run() below is placed at the top of the file for easy reading, so
 * the helper functions it calls are listed here first. */
static void read_input(void);
static void check_loader(void);
static void enter_menu(void);
static void rainbow_text(int y, const char *s, int scale, int tick, int bob);
static void twinkle_stars(int tick);
static void splash_frame(void);
static void menu_frame(void);
static void help_frame(void);
static void play_frame(void);
static void result_frame(void);
static void clear_frame(void);
static void scores_frame(void);
static void draw_top_list(const ScoreEntry *top, int y0, int step, int hilite);
static void begin_game(void);
static void make_confetti(void);
static void battery_poll(void);
static void low_battery_banner(void);
static void go_standby(void);
static void enter_splash(void);
static void remember_key(unsigned int key);
static int keys_entered(const unsigned int *code, int len);
static void run_secret(void);
static void wait_release(void);
static void draw_battery(void);

/* The games on offer; a count of one means there is no menu */
static const Game *const *games;
static int num_games;

/* The six title colours, from RAINBOW in shell_consts.h */
static const unsigned short rainbow[RAINBOW_N] = RAINBOW;

/* The screen showing now and how many frames it has been showing */
static int mode;
static int mode_tick;
/* The title screen: whether the name may be changed, the latest direction
 * presses and the frames since the last one */
static int name_unlocked;
static unsigned int recent_keys[SPLASH_KEY_HISTORY];
static int splash_time;
/* What the second combination runs, or 0 for nothing */
static void (*secret_run)(void);
/* The game highlighted on the menu (an index into games) */
static int selected;
/* How the last round ended and where its score came in the game's top
 * three (1 to 3, or 0 when it did not get in) */
static int result_kind;
static int result_rank;
/* The frames the "scores cleared" message has been up (0 until the scores
 * are cleared) */
static int clear_shown;
/* Buttons of the frame before, and how long each direction has been held */
static unsigned int prev_held;
static int rep_count[4];
static int loader_count;        /* frames all four face buttons were held */
static int bat_pct = -1;        /* smoothed charge, -1 when unknown */
static int bat_sum = -1;        /* BAT_SMOOTH times that, with the fraction */
static int bat_usb;             /* 1 while USB power is plugged in */
static int bat_charging;        /* 1 while the battery is charging */
static int bat_low;             /* 1 while the low battery message is due */
static int low_tick;            /* frames since the message cycle began */
static int poll_count;          /* frames since the battery was last read */
static unsigned long last_active;   /* time of the last button press */
static const char *const low_lines[3] = TXT_LOW_LINES;
static const int low_line_y[3] = LOW_LINE_Y;
static const int low_line_scale[3] = LOW_LINE_SCALE;

/* Background stars for the menu screens, and falling confetti for a win */
static int star_x[MENU_STARS];
static int star_y[MENU_STARS];
static int conf_x[RES_CONFETTI];
static int conf_y[RES_CONFETTI];
static int conf_v[RES_CONFETTI];
static unsigned short conf_c[RES_CONFETTI];

/* The whole program: set up, then one pass of the loop per frame */
void shell_run(const Game *const *list, int count)
{
    unsigned long next;         /* when the next frame is due */
    long wait;                  /* milliseconds left to wait for it */
    int i;

    games = list;
    /* Never more games than the tables are sized for */
    num_games = count < MAX_GAMES ? count : MAX_GAMES;
    pf_init();
    gfx_init();
    snd_init();
    scores_load();              /* the top scores saved last time */
    rnd_seed(pf_seed());
    /* Scatter the background stars once */
    for (i = 0; i < MENU_STARS; i++) {
        star_x[i] = rnd(SCREEN_W);
        star_y[i] = rnd(SCREEN_H);
    }
    enter_splash();
    next = pf_millis();
    last_active = next;
    battery_poll();

    /* Each pass reads the buttons, draws one screen and waits out the frame */
    for (;;) {
        read_input();
        check_loader();
        /* Any button restarts the idle clock; ten quiet minutes means
         * standby */
        if (inp_held) {
            last_active = pf_millis();
        } else if (pf_millis() - last_active >= IDLE_OFF_MS) {
            go_standby();
            next = pf_millis();
            continue;
        }
        poll_count++;
        /* The battery changes slowly, so it is not read every frame */
        if (poll_count >= BAT_POLL_FRAMES) {
            poll_count = 0;
            battery_poll();
        }
        mode_tick++;
        /* Each screen's function handles its own buttons and drawing */
        switch (mode) {
        case MODE_SPLASH:
            splash_frame();
            break;
        case MODE_MENU:
            menu_frame();
            break;
        case MODE_HELP:
            help_frame();
            break;
        case MODE_PLAY:
            play_frame();
            break;
        case MODE_CLEAR:
            clear_frame();
            break;
        case MODE_SCORES:
            scores_frame();
            break;
        default:
            result_frame();
            break;
        }
        low_battery_banner();   /* drawn last, so it sits on top */
        snd_update();           /* move the tune on to its next note */
        gfx_present();          /* show the finished frame */

        /* Wait until the next frame is due */
        next += FRAME_MS;
        wait = (long)(next - pf_millis());
        /* If the frame ran late, start timing afresh rather than racing to
         * catch up */
        if (wait > 0) {
            pf_sleep_ms((unsigned long)wait);
        } else {
            next = pf_millis();
        }
    }
}

/* Work out what is held, what has just gone down and what repeats */
static void read_input(void)
{
    /* The four directions, in the order of the rep_count array */
    static const unsigned int dirs[4] = {
        BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT
    };
    int i;

    inp_held = pf_buttons();
    /* Down now but not on the frame before: "~" flips every bit of
     * prev_held, and "&" keeps only the bits that were off before and are on
     * now */
    inp_pressed = inp_held & ~prev_held;
    prev_held = inp_held;
    inp_rep = inp_pressed;
    /* A direction held down repeats, after a pause, like a keyboard key */
    for (i = 0; i < 4; i++) {
        /* Count how long each direction has been down */
        if (inp_held & dirs[i]) {
            rep_count[i]++;
            /* Past the delay, fire again every REPEAT_RATE frames */
            if (rep_count[i] > REPEAT_DELAY &&
                (rep_count[i] - REPEAT_DELAY) % REPEAT_RATE == 0) {
                inp_rep |= dirs[i];
            }
        } else {
            rep_count[i] = 0;
        }
    }
}

/* All four face buttons held for a while: back to the USB loader so a new
 * program can be copied on. A child is unlikely to do this by accident. */
static void check_loader(void)
{
    /* All four buttons together have to be held, not just tapped */
    if ((inp_held & BTN_FACE) == BTN_FACE) {
        loader_count++;
        if (loader_count >= LOADER_HOLD) {
            snd_stop();
            pf_loader();
        }
    } else {
        loader_count = 0;
    }
}

/* Read the battery once a second or so and work out whether to nag */
static void battery_poll(void)
{
    int p = pf_battery_percent();

    bat_usb = pf_usb_power();
    bat_charging = bat_usb && pf_charging();
    /* Ease the figure toward each new reading so it does not jitter. The sum
     * keeps the fraction, so the figure can reach the reading exactly */
    if (p < 0) {
        /* The platform could not read the battery */
        bat_sum = -1;
        bat_pct = -1;
    } else {
        p = util_clamp(p, 0, 100);
        if (bat_sum < 0) {
            /* The first reading is taken as it is */
            bat_sum = p * BAT_SMOOTH;
        } else {
            /* Move a quarter of the way toward the new reading */
            bat_sum += p - (bat_sum + BAT_SMOOTH / 2) / BAT_SMOOTH;
        }
        bat_pct = (bat_sum + BAT_SMOOTH / 2) / BAT_SMOOTH;
    }
    /* The warning starts and stops at different levels, so it cannot flicker
     * on and off round one value */
    if (bat_low) {
        if (bat_usb || bat_pct < 0 || bat_pct >= BAT_OK_PCT) {
            bat_low = 0;
        }
    } else if (!bat_usb && bat_pct >= 0 && bat_pct < BAT_LOW_PCT) {
        bat_low = 1;
        low_tick = 0;
    }
}

/* The charge message: a box on the menu and cards, a strip in a game */
static void low_battery_banner(void)
{
    /* The message shows for LOW_SHOW frames at the start of each cycle */
    int cycle = (mode == MODE_PLAY) ? LOW_CYCLE_PLAY : LOW_CYCLE_MENU;
    int t;
    int i;
    unsigned short edge;

    if (!bat_low) {
        return;
    }
    t = low_tick % cycle;       /* frames into this cycle */
    low_tick++;
    /* Out of the showing part of the cycle: draw nothing */
    if (t >= LOW_SHOW) {
        return;
    }
    gfx_noclip();               /* a game may have left a clip box set */
    /* The edge flashes between yellow and orange every 6 frames */
    if ((t / 6) & 1) {
        edge = COL_YELLOW;
    } else {
        edge = COL_ORANGE;
    }
    /* In a game it is only a strip along the top, so play can carry on */
    if (mode == MODE_PLAY) {
        gfx_rect(0, 0, SCREEN_W, LOW_STRIP_H, COL_BLACK);
        gfx_rect(0, LOW_STRIP_H, SCREEN_W, 3, edge);
        /* The strip shows the three lines one after another */
        i = t * 3 / LOW_SHOW;
        gfx_text_c(LOW_STRIP_Y, low_lines[i], 2, COL_YELLOW);
        return;
    }
    gfx_rect(LOW_BOX_X, LOW_BOX_Y, LOW_BOX_W, LOW_BOX_H, edge);
    gfx_rect(LOW_BOX_X + 4, LOW_BOX_Y + 4, LOW_BOX_W - 8, LOW_BOX_H - 8,
             COL_BLACK);
    gfx_text_c(low_line_y[0], low_lines[0], low_line_scale[0], COL_YELLOW);
    gfx_text_c(low_line_y[1], low_lines[1], low_line_scale[1], COL_WHITE);
    gfx_text_c(low_line_y[2], low_lines[2], low_line_scale[2], COL_CYAN);
}

/* Ten quiet minutes: screen off until a button is pressed, then start
 * again from the splash screen */
static void go_standby(void)
{
    snd_stop();
    pf_standby();               /* does not return until a button is pressed */
    prev_held = 0;              /* forget the old button state */
    inp_held = 0;
    last_active = pf_millis();
    enter_splash();
}

/* Battery picture and percent in the corner; no number when unknown */
static void draw_battery(void)
{
    char num[16];

    ui_battery(BAT_ICON_X, BAT_ICON_Y, bat_pct, bat_charging);
    if (bat_pct >= 0) {
        sprintf(num, "%d%%", bat_pct);      /* %% prints one percent sign */
        gfx_text(BAT_TEXT_X, BAT_TEXT_Y, num, 1, COL_WHITE);
    }
}

/* With one game the help card does the menu's job */
static void enter_menu(void)
{
    mode = num_games > 1 ? MODE_MENU : MODE_HELP;
    mode_tick = 0;
}

/* Clear away the last screen's effects and start the chosen game */
static void begin_game(void)
{
    fx_clear();
    gfx_noclip();
    games[selected]->start();   /* the game's own start function */
    mode = MODE_PLAY;
    mode_tick = 0;
    snd_play(SND_SELECT);
}

/* Draws s across the middle of the screen, each letter in its own colour,
 * optionally bobbing up and down */
static void rainbow_text(int y, const char *s, int scale, int tick, int bob)
{
    /* Centre the whole word, then draw it one letter at a time */
    int len = (int)strlen(s);
    int x = (SCREEN_W - len * 8 * scale) / 2;
    int i;
    int dy;                     /* how far this letter is moved up or down */
    char one[2];                /* a one letter string */

    one[1] = 0;
    /* Each letter is drawn on its own to give it a colour and a height; the
     * bob is a wave that travels along the word */
    for (i = 0; i < len; i++) {
        one[0] = s[i];
        dy = 0;
        /* For half of each 16 step cycle the letter is up, then down; adding
         * i * 2 shifts the cycle for each letter, which makes the wave */
        if (bob) {
            if (((tick / 3 + i * 2) & 15) < 8) {
                dy = -2 * scale / 2;
            } else {
                dy = 2 * scale / 2;
            }
        }
        gfx_text_sh(x + i * 8 * scale, y + dy, one, scale,
                    rainbow[(i + tick / 6) % RAINBOW_N]);
    }
}

/* The background: most stars are small and white, every third one flashes
 * larger and yellow, taking turns */
static void twinkle_stars(int tick)
{
    int i;

    /* Draw every star, choosing its look from the frame count */
    for (i = 0; i < MENU_STARS; i++) {
        if (((tick / 8) + i) % 3 != 0) {
            gfx_rect(star_x[i], star_y[i], 2, 2, COL_WHITE);
        } else {
            gfx_rect(star_x[i], star_y[i], 3, 3, COL_YELLOW);
        }
    }
}

/* Go to the title screen: lock the name, forget the keys typed so far and
 * play the start tune */
static void enter_splash(void)
{
    int i;

    mode = MODE_SPLASH;
    mode_tick = 0;
    splash_time = 0;
    /* the name is locked again each time the title screen comes up */
    name_unlocked = 0;
    for (i = 0; i < SPLASH_KEY_HISTORY; i++) {
        recent_keys[i] = 0;
    }
    clear_shown = 0;
    snd_play(SND_START);
}

/* Register the program that the secret button combination starts */
void shell_set_secret(void (*run)(void))
{
    secret_run = run;
}

/* Remember one new direction press */
static void remember_key(unsigned int key)
{
    int i;

    /* move the older presses down and put this one at the end */
    for (i = 0; i < SPLASH_KEY_HISTORY - 1; i++) {
        recent_keys[i] = recent_keys[i + 1];
    }
    recent_keys[SPLASH_KEY_HISTORY - 1] = key;
}

/* Whether the latest len presses are the combination in code */
static int keys_entered(const unsigned int *code, int len)
{
    int i;
    int match = 1;              /* stays 1 unless some press differs */

    /* Compare the end of the history with the combination, press by press */
    for (i = 0; i < len; i++) {
        if (recent_keys[SPLASH_KEY_HISTORY - len + i] != code[i]) {
            match = 0;
        }
    }
    return match;
}

/* Waits until no button is down, so that a press meant for one program is not
 * also seen by the next */
static void wait_release(void)
{
    while (pf_buttons()) {
        pf_sleep_ms(FRAME_MS);
    }
}

/* Hands the machine to the other program and takes it back afterwards */
static void run_secret(void)
{
    int i;

    snd_stop();
    wait_release();
    secret_run();               /* runs until that program returns */
    snd_stop();
    wait_release();
    /* Start again with no buttons remembered and the idle clock at zero */
    prev_held = 0;
    inp_held = 0;
    inp_pressed = 0;
    inp_rep = 0;
    for (i = 0; i < 4; i++) {
        rep_count[i] = 0;
    }
    last_active = pf_millis();
    enter_splash();
}

/* The title screen, where the name can also be chosen once unlocked */
static void splash_frame(void)
{
    char text[PLAYER_TEXT_MAX];
    int size;
    unsigned int press = inp_pressed & BTN_DIRS;    /* new direction presses */
    static const unsigned int unlock[SPLASH_UNLOCK_LEN] = SPLASH_UNLOCK_KEYS;
    static const unsigned int secret[SPLASH_SECRET_LEN] = SPLASH_SECRET_KEYS;

    splash_time++;
    /* Y asks whether to clear the saved scores. Nothing is cleared until
     * the question screen has been answered with Y. */
    if (inp_pressed & BTN_Y) {
        mode = MODE_CLEAR;
        mode_tick = 0;
        clear_shown = 0;
        snd_play(SND_SELECT);
        return;
    }
    /* Every direction key beeps, and starts the four seconds again so that
     * there is time to finish the combination */
    if (inp_rep & BTN_DIRS) {
        splash_time = 0;
        snd_play(SND_BLIP);
    }
    if (press) {
        remember_key(press);
        /* The second combination works whether or not the name is unlocked */
        if (secret_run && keys_entered(secret, SPLASH_SECRET_LEN)) {
            run_secret();
            return;
        }
    }
    /* Once unlocked Left and Right change the name; until then the presses
     * are only compared with the combination */
    if (name_unlocked) {
        if (inp_rep & (BTN_LEFT | BTN_RIGHT)) {
            player_step((inp_rep & BTN_LEFT) ? -1 : 1);
        }
    } else if (press && keys_entered(unlock, SPLASH_UNLOCK_LEN)) {
        name_unlocked = 1;
        snd_play(SND_GOOD);
    }

    /* Now draw the screen: background first, then the text on top */
    gfx_clear(COL_NAVY);
    twinkle_stars(mode_tick);
    if (name_unlocked) {
        gfx_text_c(SPLASH_PICK_Y, TXT_PICK_NAME, 1, COL_CYAN);
    }
    /* The arcade shows its own title; a single game shows the game's name */
    if (num_games > 1) {
        player_text(text, TXT_TITLE_1);
        size = gfx_fit_scale(text, SPLASH_TITLE_SCALE);
        /* a smaller title stays centred on the same line */
        rainbow_text(SPLASH_TITLE_Y + (SPLASH_TITLE_SCALE - size) * 4, text,
                     size, mode_tick, 1);
        gfx_text_c_sh(SPLASH_SUB_Y, TXT_TITLE_2, SPLASH_SUB_SCALE, COL_CYAN);
        gfx_text_c(SPLASH_INFO_Y, TXT_CREDIT_1, 1, COL_WHITE);
    } else {
        player_text(text, games[0]->name);
        rainbow_text(SPLASH_SUB_Y - 40, text,
                     gfx_fit_scale(text, SPLASH_SUB_SCALE), mode_tick, 1);
    }
    gfx_text_c(SPLASH_BY_Y, TXT_CREDIT_2, 2, COL_YELLOW);
    gfx_text_c_sh(SPLASH_NAME_Y, TXT_CREDIT_3, 2, COL_WHITE);
    player_text(text, TXT_CREDIT_4);
    gfx_text_c_sh(SPLASH_FOR_Y, text, gfx_fit_scale(text, 3), COL_PINK);
    /* "PRESS A" blinks: it is shown for 12 frames, then hidden for 12 */
    if ((mode_tick / 12) & 1) {
        gfx_text_c(SPLASH_PRESS_Y, TXT_PRESS_A, 2, COL_LIME);
    }

    /* Move on after four quiet seconds, unless the name is unlocked, or when
     * A is pressed */
    if ((!name_unlocked && splash_time >= SPLASH_FRAMES) ||
        (mode_tick >= SPLASH_MIN && (inp_pressed & BTN_A))) {
        enter_menu();
    }
}

/* Choosing a game: its picture, its name and a dot for each one */
static void menu_frame(void)
{
    const Game *g = games[selected];
    int i;
    int x;
    int y;
    char text[PLAYER_TEXT_MAX];
    const char *sound_label;

    gfx_clear(COL_NAVY);
    twinkle_stars(mode_tick);

    /* Moving about the games, wrapping round at both ends. Adding
     * num_games before "%" keeps the answer from going negative. */
    if (inp_rep & BTN_LEFT) {
        selected = (selected + num_games - 1) % num_games;
        snd_play(SND_BLIP);
    }
    if (inp_rep & BTN_RIGHT) {
        selected = (selected + 1) % num_games;
        snd_play(SND_BLIP);
    }
    /* Up and Down jump a whole row of dots. The jump is reduced first, so
     * that a list shorter than a row cannot give a negative number */
    if (inp_rep & BTN_UP) {
        selected = (selected + num_games - MENU_PER_ROW % num_games) %
                   num_games;
        snd_play(SND_BLIP);
    }
    if (inp_rep & BTN_DOWN) {
        selected = (selected + MENU_PER_ROW) % num_games;
        snd_play(SND_BLIP);
    }
    /* X goes back to the title screen */
    if (inp_pressed & BTN_X) {
        enter_splash();
        return;
    }
    /* Y shows the top three of the chosen game */
    if (inp_pressed & BTN_Y) {
        mode = MODE_SCORES;
        mode_tick = 0;
        snd_play(SND_SELECT);
        return;
    }
    /* B switches the sound off or on */
    if (inp_pressed & BTN_B) {
        snd_set_mute(!snd_is_muted());
        if (!snd_is_muted()) {
            snd_play(SND_BLIP);
        }
    }
    g = games[selected];        /* the selection may just have changed */

    draw_battery();
    /* The label shows the present state of the sound */
    if (snd_is_muted()) {
        sound_label = TXT_SOUND_OFF;
    } else {
        sound_label = TXT_SOUND_ON;
    }
    gfx_text(4, MENU_SOUND_Y, sound_label, 1, COL_WHITE);
    gfx_text(SCREEN_W - 4 - gfx_text_w(TXT_MENU_TITLE, 1), MENU_SOUND_Y,
             TXT_MENU_TITLE, 1, COL_WHITE);
    gfx_text(MENU_SCORES_X, MENU_SOUND_Y, TXT_MENU_SCORES, 1, COL_WHITE);
    player_text(text, TXT_TITLE_1);
    /* Long names are drawn smaller so the corner labels stay readable */
    if (player_length() >= PLAYER_LONG) {
        rainbow_text(MENU_LONG_Y, text, 3, mode_tick, 1);
    } else {
        rainbow_text(MENU_TITLE_Y, text, 4, mode_tick, 1);
    }
    gfx_text_c(MENU_SUB_Y, TXT_TITLE_2, 2, COL_CYAN);

    /* The game's picture sits in a coloured frame with a white edge inside */
    gfx_rect(MENU_ICON_X - 6, MENU_ICON_Y - 6, MENU_ICON_SIZE + 12,
             MENU_ICON_SIZE + 12, g->colour);
    gfx_rect(MENU_ICON_X - 2, MENU_ICON_Y - 2, MENU_ICON_SIZE + 4,
             MENU_ICON_SIZE + 4, COL_WHITE);
    g->icon(MENU_ICON_X, MENU_ICON_Y);      /* the game draws its own icon */

    /* The arrows nudge outwards and back */
    if ((mode_tick / 10) & 1) {
        x = 4;
    } else {
        x = 0;
    }
    gfx_text_sh(MENU_ARROW_L_X - x, MENU_ARROW_Y, "<", 4, COL_YELLOW);
    gfx_text_sh(MENU_ARROW_R_X + x, MENU_ARROW_Y, ">", 4, COL_YELLOW);

    player_text(text, g->name);
    gfx_text_c_sh(MENU_NAME_Y, text, gfx_fit_scale(text, 3), COL_WHITE);

    /* The dots sit in rows; the chosen one is bigger and white */
    for (i = 0; i < num_games; i++) {
        /* Column from i % MENU_PER_ROW, row from i / MENU_PER_ROW */
        x = (SCREEN_W - (MENU_PER_ROW - 1) * MENU_DOT_STEP) / 2 +
            (i % MENU_PER_ROW) * MENU_DOT_STEP;
        y = MENU_DOTS_Y + (i / MENU_PER_ROW) * MENU_DOT_ROW;
        if (i == selected) {
            gfx_disc(x, y, 5, COL_WHITE);
        } else {
            gfx_disc(x, y, 3, games[i]->colour);
        }
    }
    if ((mode_tick / 15) & 1) {
        gfx_text_c(MENU_HINT_Y, TXT_PRESS_A, 2, COL_LIME);
    }

    /* A opens the help card of the chosen game */
    if (inp_pressed & BTN_A) {
        mode = MODE_HELP;
        mode_tick = 0;
        snd_play(SND_SELECT);
    }
}

/* The card that says how to play before a round starts */
static void help_frame(void)
{
    const Game *g = games[selected];
    char text[PLAYER_TEXT_MAX];
    const char *back_label;
    const ScoreEntry *top;
    int i;

    gfx_clear(COL_NAVY);
    twinkle_stars(mode_tick);
    gfx_rect(0, HELP_NAME_Y - 8, SCREEN_W, 8 * 3 + 16, g->colour);
    player_text(text, g->name);
    gfx_text_c_sh(HELP_NAME_Y, text, gfx_fit_scale(text, 3), COL_WHITE);
    /* The three lines of instructions, with the name filled in */
    for (i = 0; i < 3; i++) {
        player_text(text, g->help[i]);
        gfx_text_c_sh(HELP_LINE_Y + i * HELP_LINE_STEP, text, 2, COL_WHITE);
    }
    /* The best score so far and who made it, once there is one */
    top = scores_top(g->name);
    if (top[0].score > 0) {
        sprintf(text, "BEST %s %d", top[0].name, top[0].score);
        gfx_text_c(HELP_BEST_Y, text, gfx_fit_scale(text, 2), COL_LIME);
    }
    if ((mode_tick / 12) & 1) {
        gfx_text_c_sh(HELP_START_Y, TXT_HELP_START, 3, COL_LIME);
    }
    /* Y goes to the menu, or to the title screen when there is no menu */
    if (num_games > 1) {
        back_label = TXT_HELP_MENU;
    } else {
        back_label = TXT_HELP_TITLE;
    }
    gfx_text_c(HELP_MENU_Y, back_label, 2, COL_CYAN);
    /* With one game there is no menu to hold these */
    if (num_games == 1) {
        /* no menu, so the card carries the battery and the sound switch */
        draw_battery();
        /* B switches the sound off or on here too */
        if (inp_pressed & BTN_B) {
            snd_set_mute(!snd_is_muted());
            if (!snd_is_muted()) {
                snd_play(SND_BLIP);
            }
        }
    }

    if (inp_pressed & BTN_A) {
        begin_game();
    } else if (inp_pressed & BTN_Y) {
        /* Y goes back: to the menu, or to the title if there is only one
         * game */
        if (num_games > 1) {
            enter_menu();
        } else {
            enter_splash();
        }
    }
}

/* Start the confetti above the screen, each piece with its own speed */
static void make_confetti(void)
{
    static const unsigned short cols[RAINBOW_N] = RAINBOW;
    int i;

    /* Each piece gets a column, a height above the screen, a speed and a
     * colour */
    for (i = 0; i < RES_CONFETTI; i++) {
        conf_x[i] = rnd(SCREEN_W);
        conf_y[i] = -rnd(SCREEN_H);     /* negative: above the top edge */
        conf_v[i] = 2 + rnd(3);         /* falls 2 to 4 pixels a frame */
        conf_c[i] = cols[rnd(RAINBOW_N)];
    }
}

/* One frame of the game in progress */
static void play_frame(void)
{
    int r;                      /* the game's result for this frame */

    /* Y leaves a game at any moment */
    if (inp_pressed & BTN_Y) {
        snd_play(SND_BLIP);
        fx_clear();
        gfx_noclip();
        enter_menu();
        return;
    }
    r = games[selected]->step();    /* the game draws and updates itself */
    gfx_noclip();                   /* in case the game left a clip box */
    /* The round is over: note the score and show the result screen */
    if (r != GAME_RUN) {
        result_kind = r;
        make_confetti();
        if (r == GAME_WIN) {
            snd_play(SND_WIN);
        } else {
            snd_play(SND_LOSE);
        }
        mode = MODE_RESULT;
        mode_tick = 0;
        /* A score in the game's top three is entered under the chosen name
         * and saved. The save can pause the program for a moment, which is
         * why it is done after the tune has been started. A score of 0 never
         * counts. */
        result_rank = scores_add(games[selected]->name, game_score,
                                 player_name());
    }
}

/* Well done or try again, with the score */
static void result_frame(void)
{
    char buf[32];
    char name[PLAYER_TEXT_MAX];
    const char *heading;
    unsigned short heading_col;
    int i;

    gfx_clear(COL_NAVY);
    twinkle_stars(mode_tick);
    /* Confetti falls for a win, and goes back to the top when it drops off */
    if (result_kind == GAME_WIN) {
        /* Let every piece fall a step */
        for (i = 0; i < RES_CONFETTI; i++) {
            conf_y[i] += conf_v[i];
            if (conf_y[i] > SCREEN_H) {
                conf_y[i] = -4;
            }
            gfx_rect(conf_x[i], conf_y[i], 5, 5, conf_c[i]);
        }
    }
    /* A win and a loss get different words and colours */
    if (result_kind == GAME_WIN) {
        heading = TXT_WIN_1;
        heading_col = COL_YELLOW;
    } else {
        heading = TXT_LOSE_1;
        heading_col = COL_CYAN;
    }
    gfx_text_c_sh(RES_LINE1_Y, heading, 3, heading_col);
    player_text(name, TXT_RES_NAME);
    rainbow_text(RES_NAME_Y, name, gfx_fit_scale(name, 5), mode_tick, 1);

    sprintf(buf, "SCORE %d", game_score);
    gfx_text_c_sh(RES_SCORE_Y, buf, 2, COL_WHITE);

    /* The heading over the list: a new best or a place in the top three
     * flashes; otherwise it is a plain label */
    if (result_rank > 0) {
        if ((mode_tick / 8) & 1) {
            gfx_text_c_sh(RES_HEAD_Y,
                          result_rank == 1 ? TXT_NEW_BEST : TXT_TOP_NEW,
                          2, COL_YELLOW);
        }
    } else {
        gfx_text_c_sh(RES_HEAD_Y, TXT_TOP, 2, COL_LIME);
    }
    /* The list; the row this round made, if any, flashes */
    draw_top_list(scores_top(games[selected]->name), RES_ROW_Y, RES_ROW_STEP,
                  result_rank);
    gfx_text_c(RES_AGAIN_Y, TXT_AGAIN, 2, COL_WHITE);
    gfx_text_c(RES_MENU_Y, TXT_TO_MENU, 2, COL_CYAN);

    /* Buttons are ignored briefly so that play does not skip the result */
    if (mode_tick > RESULT_LOCK) {
        if (inp_pressed & BTN_A) {
            begin_game();
        } else if (inp_pressed & BTN_Y) {
            enter_menu();
        }
    }
}

/* Draws a game's top three: place, name and score on each row, the scores
 * lined up on the right. Row y0 is the first, step rows apart. The row with
 * place hilite (1 to 3, or 0 for none) flashes between yellow and white. */
static void draw_top_list(const ScoreEntry *top, int y0, int step, int hilite)
{
    char buf[16];
    unsigned short col;
    int y;
    int i;

    for (i = 0; i < SCORES_TOP; i++) {
        y = y0 + i * step;
        if (i + 1 == hilite) {
            col = ((mode_tick / 8) & 1) ? COL_YELLOW : COL_WHITE;
        } else {
            col = COL_CYAN;
        }
        sprintf(buf, "%d", i + 1);
        gfx_text(RES_RANK_X, y, buf, 2, col);
        /* An empty row shows dashes and no score */
        if (top[i].score > 0) {
            gfx_text(RES_NAME_X, y, top[i].name, 2, col);
            sprintf(buf, "%d", top[i].score);
            gfx_text(RES_SCORE_RIGHT - gfx_text_w(buf, 2), y, buf, 2, col);
        } else {
            gfx_text(RES_NAME_X, y, TXT_NO_NAME, 2, col);
        }
    }
}

/* Asking whether to clear the saved scores, reached by Y on the title
 * screen. Y on this screen clears every list; A, B or X gives up. For the
 * first half second the buttons are ignored, so that a double tap of Y on
 * the title screen cannot clear anything. Afterwards a message shows for a
 * moment, then the title screen returns. */
static void clear_frame(void)
{
    gfx_clear(COL_NAVY);
    twinkle_stars(mode_tick);

    /* After clearing: only the message, until it has been up long enough */
    if (clear_shown > 0) {
        gfx_text_c_sh(CLEAR_DONE_Y, TXT_CLEAR_DONE, 2, COL_YELLOW);
        clear_shown++;
        if (clear_shown > CLEAR_DONE_SHOW) {
            enter_splash();
        }
        return;
    }

    gfx_text_c_sh(CLEAR_1_Y, TXT_CLEAR_1, 4, COL_YELLOW);
    gfx_text_c_sh(CLEAR_2_Y, TXT_CLEAR_2, 2, COL_YELLOW);
    gfx_text_c(CLEAR_3_Y, TXT_CLEAR_3, 2, COL_WHITE);
    gfx_text_c(CLEAR_4_Y, TXT_CLEAR_4, 2, COL_WHITE);
    gfx_text_c_sh(CLEAR_YES_Y, TXT_CLEAR_YES, 2, COL_LIME);
    gfx_text_c(CLEAR_NO_Y, TXT_CLEAR_NO, 2, COL_CYAN);

    if (mode_tick > CLEAR_LOCK) {
        if (inp_pressed & BTN_Y) {
            scores_clear();
            clear_shown = 1;
            snd_play(SND_GOOD);
        } else if (inp_pressed & (BTN_A | BTN_B | BTN_X)) {
            enter_splash();
        }
    }
}

/* The top three of the game chosen on the menu, reached by Y there. Any
 * of Y, A, B or X goes back to the menu. */
static void scores_frame(void)
{
    const Game *g = games[selected];
    char text[PLAYER_TEXT_MAX];

    gfx_clear(COL_NAVY);
    twinkle_stars(mode_tick);
    /* The game's name on a band of its own colour, as on its help card */
    gfx_rect(0, HELP_NAME_Y - 8, SCREEN_W, 8 * 3 + 16, g->colour);
    player_text(text, g->name);
    gfx_text_c_sh(HELP_NAME_Y, text, gfx_fit_scale(text, 3), COL_WHITE);
    gfx_text_c_sh(SCORES_HEAD_Y, TXT_SCORES_HEAD, 2, COL_LIME);
    draw_top_list(scores_top(g->name), SCORES_ROW_Y, SCORES_ROW_STEP, 0);
    gfx_text_c(SCORES_BACK_Y, TXT_SCORES_BACK, 2, COL_CYAN);

    /* Ignore the buttons for a few frames so the press that came here is
     * not also taken as the way back */
    if (mode_tick > SCORES_LOCK &&
        (inp_pressed & (BTN_Y | BTN_A | BTN_B | BTN_X))) {
        snd_play(SND_BLIP);
        enter_menu();
    }
}
