/*
 *  lcd.h: the screen of the Pimoroni Picosystem (ST7789, 240 x 240).
 *  The names and the 8x10 text grid match the screen driver the game was
 *  written against, so the game code needs no changes for them. Only the
 *  calls the game uses are here. Author: Thomas Dzubin.
 */
#ifndef LCD_H
#define LCD_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "font.h"                 /* GLYPH_HEIGHT, font_8x10 (Blair Leduc) */

#define WIDTH       240           /* pixels across */
#define HEIGHT      240           /* pixels down */
#define ROWS        (HEIGHT / GLYPH_HEIGHT)
#define MAX_ROW     (ROWS - 1)

#define RGB(r,g,b)  ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | ((b) >> 3)))

void    lcd_init(void);
void    lcd_clear_screen(void);
void    lcd_enable_cursor(bool cursor_on);       /* no cursor on this screen: does nothing */
uint8_t lcd_get_columns(void);
void    lcd_set_foreground(uint16_t colour);
void    lcd_set_background(uint16_t colour);
void    lcd_putstr(uint8_t column, uint8_t row, const char *str);
/* Text drawn at a pixel position, each glyph pixel scale x scale pixels, on the background colour */
void    lcd_putstr_scaled(int x, int y, const char *str, int scale, uint16_t colour);
void    lcd_solid_rectangle(uint16_t colour, uint16_t x, uint16_t y, uint16_t width, uint16_t height);
void    lcd_blit(const uint16_t *pixels, uint16_t x, uint16_t y, uint16_t width, uint16_t height);

#endif
