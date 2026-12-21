/*
 *  menuconsts.h: the game menu's text, colours and positions (bonus_menu.c)
 *  The screen is 30 text columns by 24 rows of 10 pixels.
 *  Author: Thomas Dzubin.
 */
#ifndef MENUCONSTS_H
#define MENUCONSTS_H

#define MENU_TITLE          "PICOSYSTEM GAMES"
#define MENU_BY             "A COLLECTION OF GAMES BY"
#define MENU_AUTHOR         "THOMAS DZUBIN"
#define MENU_VERSION        "V1.0"
#define MENU_HELP_CHOOSE   "UP/DOWN: CHOOSE   A: PLAY"
#define MENU_HELP_BACK      "Y: BACK TO THE ARCADE"
#define MENU_MARK           "> "              /* in front of the chosen game */
#define MENU_NO_MARK        "  "

/* Text rows */
#define MENU_ROW_TITLE      1
#define MENU_ROW_VERSION    2
#define MENU_ROW_BY         5
#define MENU_ROW_FIRST_GAME 11
#define MENU_ROW_GAP        2                 /* rows between one game and the next */
#define MENU_ROW_HELP       19
#define MENU_ROW_BACK       21

/* The author's name is drawn at twice the text size, at this pixel row */
#define MENU_AUTHOR_Y       70
#define MENU_AUTHOR_SCALE   2

/* Colours */
#define MENU_COL_BG         RGB(  0,   0,   0)
#define MENU_COL_TITLE      RGB(120, 225, 255)
#define MENU_COL_AUTHOR     RGB(255, 225,  70)
#define MENU_COL_LABEL      RGB(255, 160,  40)
#define MENU_COL_GAME       RGB(120, 225, 255)
#define MENU_COL_CHOSEN     RGB(235, 235, 235)

#define MENU_POLL_MS        3

#endif
