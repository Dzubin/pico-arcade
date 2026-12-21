/* pf_pins.h: pin map, LCD set-up table and audio settings for the
 * PicoSystem (RP2040). Only platform_picosystem.c includes this file.
 * Author: Thomas Dzubin.
 */
#ifndef PF_PINS_H
#define PF_PINS_H

/* LCD, an ST7789 on SPI 0 */
#define PF_PIN_LCD_RESET    4
#define PF_PIN_LCD_CS       5
#define PF_PIN_LCD_SCK      6
#define PF_PIN_LCD_MOSI     7
#define PF_PIN_LCD_TE       8       /* tearing effect (vertical sync) */
#define PF_PIN_LCD_DC       9
#define PF_PIN_BACKLIGHT    12
#define PF_LCD_BAUD         62500000UL
#define PF_TE_TIMEOUT_US    25000UL

/* Piezo speaker, PWM on slice 5 */
#define PF_PIN_AUDIO        11
#define PF_AUDIO_SLICE      5
#define PF_AUDIO_DIV        16
#define PF_AUDIO_DUTY_PCT   50      /* 50 is the loudest */
#define PF_AUDIO_IDLE_WRAP  1000    /* PWM period before the first note */
#define PF_TONE_MIN_HZ      120     /* lower than this is silence */

/* RGB LED, active low, PWM on slices 6 and 7 with the backlight */
#define PF_PIN_LED_G        13
#define PF_PIN_LED_R        14
#define PF_PIN_LED_B        15
#define PF_PWM_WRAP         255

/* Buttons, active low with pull ups */
#define PF_PIN_SW_Y         16
#define PF_PIN_SW_X         17
#define PF_PIN_SW_A         18
#define PF_PIN_SW_B         19
#define PF_PIN_SW_DOWN      20
#define PF_PIN_SW_RIGHT     21
#define PF_PIN_SW_LEFT      22
#define PF_PIN_SW_UP        23

/* Battery: voltage on an ADC pin through a divider, USB power detect and the
 * charger status (low while charging) */
#define PF_PIN_BAT_SENSE    26
#define PF_BAT_ADC_INPUT    0
#define PF_PIN_VBUS         2
#define PF_PIN_CHARGE_STAT  24
#define PF_BAT_DIVIDER      3       /* pin voltage times this is the battery */
#define PF_ADC_VREF_MV      3300L
#define PF_ADC_COUNTS       4096L
#define PF_BAT_SAMPLES      16
#define PF_BAT_MIN_OK_MV    2500    /* below this the reading is not a battery */
#define PF_BAT_MAX_OK_MV    4700
#define PF_BAT_EMPTY_MV     3300    /* shown as 0 percent */
#define PF_BAT_FULL_MV      4100    /* shown as 100 percent */

/* While the screen is off, how often to look at the buttons */
#define PF_STANDBY_POLL_MS  50

/* Backlight level, 0 to 256 */
#define PF_BACKLIGHT_LEVEL  256

/* ST7789 commands */
#define LCD_SWRESET         0x01
#define LCD_SLPIN           0x10
#define LCD_SLPOUT          0x11
#define LCD_INVON           0x21
#define LCD_DISPOFF         0x28
#define LCD_DISPON          0x29
#define LCD_CASET           0x2A
#define LCD_RASET           0x2B
#define LCD_RAMWR           0x2C
#define LCD_TEON            0x35
#define LCD_MADCTL          0x36
#define LCD_COLMOD          0x3A

/* Memory access control. Change this one byte if the picture comes out
 * mirrored or turned. */
#define PF_LCD_MADCTL       0x04

typedef struct {
    unsigned char cmd;
    unsigned char count;
    unsigned char data[14];
} LcdStep;

/* Set-up steps sent after the reset, before sleep out */
#define PF_LCD_STEPS { \
    { LCD_TEON,   1, { 0x00 } }, \
    { LCD_MADCTL, 1, { PF_LCD_MADCTL } }, \
    { LCD_COLMOD, 1, { 0x05 } }, \
    { 0xB2,       5, { 0x0C, 0x0C, 0x00, 0x33, 0x33 } }, \
    { 0xC0,       1, { 0x2C } }, \
    { 0xC2,       1, { 0x01 } }, \
    { 0xC3,       1, { 0x12 } }, \
    { 0xC4,       1, { 0x20 } }, \
    { 0xD0,       2, { 0xA4, 0xA1 } }, \
    { 0xC6,       1, { 0x0F } }, \
    { 0xB7,       1, { 0x35 } }, \
    { 0xBB,       1, { 0x1F } }, \
    { 0xE0,      14, { 0xD0, 0x08, 0x11, 0x08, 0x0C, 0x15, 0x39, \
                       0x33, 0x50, 0x36, 0x13, 0x14, 0x29, 0x2D } }, \
    { 0xE1,      14, { 0xD0, 0x08, 0x10, 0x08, 0x06, 0x06, 0x39, \
                       0x44, 0x51, 0x0B, 0x16, 0x14, 0x2F, 0x31 } }, \
    { LCD_INVON,  0, { 0 } } \
}

#endif
