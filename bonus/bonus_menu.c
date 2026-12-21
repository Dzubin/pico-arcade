/*
 *  bonus_menu.c: the menu of the second set of games
 *  =================================================
 *  Shows a menu with the games of gamelist.h and runs the chosen one. A game
 *  returns here when the player quits it, and Y on the menu goes back to the
 *  arcade, which has already started the screen. Author: Thomas Dzubin.
 */
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "lcd.h"
#include "audio.h"
#include "buttons.h"
#include "bonus.h"
#include "gamelist.h"
#include "menuconsts.h"

static void draw_menu(int chosen);
static void put_centred(int row, const char *str, uint16_t colour);

static const game_t games[] = GAME_LIST;
#define GAME_COUNT  ((int)(sizeof games / sizeof games[0]))

void bonus_run(void)
{
    int chosen = 0;

    audio_init();

    draw_menu(chosen);
    /* One button press at a time: move, play, or leave */
    for (;;) {
        input_event_t ev = input_wait_press();

        /* Up and Down move the mark; A or X runs the marked game */
        if (ev.action == ACT_UP) {
            chosen = (chosen + GAME_COUNT - 1) % GAME_COUNT;
            draw_menu(chosen);
        } else if (ev.action == ACT_DOWN) {
            chosen = (chosen + 1) % GAME_COUNT;
            draw_menu(chosen);
        } else if (ev.action == ACT_JUMP || ev.action == ACT_CONFIRM) {    /* A or X */
            games[chosen].run();
            audio_stop();
            draw_menu(chosen);
        } else if (ev.action == ACT_QUIT) {                                /* Y */
            break;
        }
    }
    audio_stop();
}

/* Clear a text row and print a string centred on it */
static void put_centred(int row, const char *str, uint16_t colour)
{
    int col = (lcd_get_columns() - (int)strlen(str)) / 2;

    lcd_solid_rectangle(MENU_COL_BG, 0, (uint16_t)(row * GLYPH_HEIGHT), WIDTH, GLYPH_HEIGHT);
    lcd_set_foreground(colour);
    lcd_putstr((uint8_t)(col < 0 ? 0 : col), (uint8_t)row, str);
}

static void draw_menu(int chosen)
{
    int i;

    lcd_clear_screen();
    put_centred(MENU_ROW_TITLE, MENU_TITLE, MENU_COL_TITLE);
    put_centred(MENU_ROW_VERSION, MENU_VERSION, MENU_COL_TITLE);
    put_centred(MENU_ROW_BY, MENU_BY, MENU_COL_LABEL);
    lcd_putstr_scaled((WIDTH - (int)strlen(MENU_AUTHOR) * font_8x10.width * MENU_AUTHOR_SCALE) / 2,
                      MENU_AUTHOR_Y, MENU_AUTHOR, MENU_AUTHOR_SCALE, MENU_COL_AUTHOR);
    /* One row for each game, the chosen one marked and in white */
    for (i = 0; i < GAME_COUNT; i++) {
        char line[40];

        snprintf(line, sizeof line, "%s%s", i == chosen ? MENU_MARK : MENU_NO_MARK, games[i].name);
        put_centred(MENU_ROW_FIRST_GAME + i * MENU_ROW_GAP, line,
                    i == chosen ? MENU_COL_CHOSEN : MENU_COL_GAME);
    }
    put_centred(MENU_ROW_HELP, MENU_HELP_CHOOSE, MENU_COL_LABEL);
    put_centred(MENU_ROW_BACK, MENU_HELP_BACK, MENU_COL_LABEL);
}
