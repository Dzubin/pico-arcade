/*
 *  Pimoroni Picosystem: hardware constants and tables
 *  ==================================================
 *  Pins, the ST7789 start-up sequence, the sound pin and the button table.
 *  Every Picosystem fact the game needs lives here and in the four files of
 *  this folder (lcd.c, audio.c, buttons.c, picosystemconsts.h); the game files
 *  above it know nothing about the board. Author: Thomas Dzubin.
 */
#ifndef PICOSYSTEMCONSTS_H
#define PICOSYSTEMCONSTS_H

#include <stdint.h>

/* ------------------------------------------------------------------ */
/*  Pins (RP2040 GPIO numbers)                                         */
/* ------------------------------------------------------------------ */
#define PS_PIN_LCD_RESET     4
#define PS_PIN_LCD_CS        5
#define PS_PIN_LCD_SCK       6
#define PS_PIN_LCD_MOSI      7
#define PS_PIN_LCD_DC        9
#define PS_PIN_BACKLIGHT     12
#define PS_PIN_AUDIO         11

#define PS_PIN_Y             16
#define PS_PIN_X             17
#define PS_PIN_A             18
#define PS_PIN_B             19
#define PS_PIN_DOWN          20
#define PS_PIN_RIGHT         21
#define PS_PIN_LEFT          22
#define PS_PIN_UP            23

/* ------------------------------------------------------------------ */
/*  Screen                                                             */
/* ------------------------------------------------------------------ */
#define PS_LCD_SPI_BAUD      62500000u   /* the ST7789 allows 62.5 MHz writes */
#define PS_LCD_RESET_LOW_MS  100
#define PS_LCD_RESET_WAIT_MS 120
#define PS_BACKLIGHT_WRAP    65535u
#define PS_BACKLIGHT_LEVEL   65535u      /* full brightness */

/* Pixels in the scratch line used by rectangle fills and glyphs */
#define PS_LCD_BUF_PIXELS    400         /* one 8x10 glyph scaled by 2 is 320 */

/* ST7789 commands */
#define ST_SWRESET   0x01
#define ST_SLPOUT    0x11
#define ST_INVON     0x21
#define ST_DISPON    0x29
#define ST_CASET     0x2A
#define ST_RASET     0x2B
#define ST_RAMWR     0x2C
#define ST_MADCTL    0x36
#define ST_COLMOD    0x3A
#define ST_GAMSET    0x26
#define ST_TEON      0x35
#define ST_FRMCTR2   0xB2
#define ST_GCTRL     0xB7
#define ST_VCOMS     0xBB
#define ST_LCMCTRL   0xC0
#define ST_VDVVRHEN  0xC2
#define ST_VRHS      0xC3
#define ST_VDVS      0xC4
#define ST_FRCTRL2   0xC6
#define ST_PWRCTRL1  0xD0
#define ST_GMCTRP1   0xE0
#define ST_GMCTRN1   0xE1

/* One step of the start-up sequence: a command, up to 14 data bytes, and a
 * wait in milliseconds after it. */
typedef struct {
    uint8_t  cmd;
    uint8_t  len;
    uint8_t  data[14];
    uint16_t wait_ms;
} ps_lcd_step_t;

/* The sequence follows the maker's own start-up code for this screen. The
 * pixel format is changed to 16 bits (0x05) because the game sends plain
 * RGB565 words through the SPI port. */
#define PS_LCD_INIT_STEPS { \
    { ST_SWRESET,  0, { 0 }, 150 }, \
    { ST_MADCTL,   1, { 0x04 }, 0 }, \
    { ST_TEON,     1, { 0x00 }, 0 }, \
    { ST_FRMCTR2,  5, { 0x0C, 0x0C, 0x00, 0x33, 0x33 }, 0 }, \
    { ST_COLMOD,   1, { 0x05 }, 0 }, \
    { ST_GAMSET,   1, { 0x01 }, 0 }, \
    { ST_GCTRL,    1, { 0x14 }, 0 }, \
    { ST_VCOMS,    1, { 0x25 }, 0 }, \
    { ST_LCMCTRL,  1, { 0x2C }, 0 }, \
    { ST_VDVVRHEN, 1, { 0x01 }, 0 }, \
    { ST_VRHS,     1, { 0x12 }, 0 }, \
    { ST_VDVS,     1, { 0x20 }, 0 }, \
    { ST_PWRCTRL1, 2, { 0xA4, 0xA1 }, 0 }, \
    { ST_FRCTRL2,  1, { 0x1E }, 0 }, \
    { ST_GMCTRP1, 14, { 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, \
                        0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23 }, 0 }, \
    { ST_GMCTRN1, 14, { 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, \
                        0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23 }, 0 }, \
    { ST_INVON,    0, { 0 }, 115 }, \
    { ST_SLPOUT,   0, { 0 }, 120 }, \
    { ST_DISPON,   0, { 0 }, 20 } \
}

/* ------------------------------------------------------------------ */
/*  Sound: one piezo on a PWM pin                                      */
/* ------------------------------------------------------------------ */
#define PS_AUDIO_WRAP        5000u       /* PWM steps per period */
#define PS_AUDIO_DUTY        1250u       /* a quarter of the wrap: loud enough, not shrill */
#define PS_AUDIO_SYS_HZ      125000000u  /* system clock the divider is worked out from */

/* ------------------------------------------------------------------ */
/*  Buttons                                                            */
/* ------------------------------------------------------------------ */
#define PS_BUTTON_COUNT      8
#define PS_BUTTON_POLL_US    2000        /* at most this often is the port read */
#define PS_BUTTON_DEBOUNCE   3           /* reads in a row that must agree */
#define PS_EVENT_QUEUE       16

#endif
