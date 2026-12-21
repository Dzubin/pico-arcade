/*
 *  lcd.c: Picosystem screen driver (ST7789 on SPI0), see lcd.h.
 *  Draws straight to the screen, no frame buffer, like the game always has.
 *  Author: Thomas Dzubin.
 */
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"

#include "lcd.h"
#include "picosystemconsts.h"

#define LCD_PORT   spi0

static uint16_t foreground = RGB(255, 255, 255);
static uint16_t background = 0;
static uint16_t line_buf[PS_LCD_BUF_PIXELS];

/* A command with its data bytes, in 8 bit mode */
static void send_command(uint8_t cmd, const uint8_t *data, int len)
{
    spi_set_format(LCD_PORT, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_put(PS_PIN_LCD_CS, 0);
    gpio_put(PS_PIN_LCD_DC, 0);
    spi_write_blocking(LCD_PORT, &cmd, 1);
    if (len > 0) {
        gpio_put(PS_PIN_LCD_DC, 1);
        spi_write_blocking(LCD_PORT, data, (size_t)len);
    }
    gpio_put(PS_PIN_LCD_CS, 1);
}

/* Open a window and leave the port in 16 bit mode, chip selected, ready for
 * pixels. The caller ends with end_pixels(). */
static void begin_pixels(int x, int y, int w, int h)
{
    uint8_t col[4] = { (uint8_t)(x >> 8), (uint8_t)x, (uint8_t)((x + w - 1) >> 8), (uint8_t)(x + w - 1) };
    uint8_t row[4] = { (uint8_t)(y >> 8), (uint8_t)y, (uint8_t)((y + h - 1) >> 8), (uint8_t)(y + h - 1) };

    send_command(ST_CASET, col, 4);
    send_command(ST_RASET, row, 4);
    send_command(ST_RAMWR, 0, 0);
    gpio_put(PS_PIN_LCD_CS, 0);
    gpio_put(PS_PIN_LCD_DC, 1);
    spi_set_format(LCD_PORT, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}

static void end_pixels(void)
{
    gpio_put(PS_PIN_LCD_CS, 1);
}

void lcd_init(void)
{
    static const ps_lcd_step_t steps[] = PS_LCD_INIT_STEPS;
    unsigned i;

    spi_init(LCD_PORT, PS_LCD_SPI_BAUD);
    gpio_set_function(PS_PIN_LCD_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PS_PIN_LCD_MOSI, GPIO_FUNC_SPI);

    gpio_init(PS_PIN_LCD_CS);
    gpio_set_dir(PS_PIN_LCD_CS, GPIO_OUT);
    gpio_put(PS_PIN_LCD_CS, 1);
    gpio_init(PS_PIN_LCD_DC);
    gpio_set_dir(PS_PIN_LCD_DC, GPIO_OUT);
    gpio_init(PS_PIN_LCD_RESET);
    gpio_set_dir(PS_PIN_LCD_RESET, GPIO_OUT);

    gpio_put(PS_PIN_LCD_RESET, 0);
    sleep_ms(PS_LCD_RESET_LOW_MS);
    gpio_put(PS_PIN_LCD_RESET, 1);
    sleep_ms(PS_LCD_RESET_WAIT_MS);

    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        send_command(steps[i].cmd, steps[i].data, steps[i].len);
        if (steps[i].wait_ms)
            sleep_ms(steps[i].wait_ms);
    }

    lcd_clear_screen();

    gpio_set_function(PS_PIN_BACKLIGHT, GPIO_FUNC_PWM);          /* the light comes on once the screen is blank */
    pwm_set_wrap(pwm_gpio_to_slice_num(PS_PIN_BACKLIGHT), PS_BACKLIGHT_WRAP);
    pwm_set_gpio_level(PS_PIN_BACKLIGHT, PS_BACKLIGHT_LEVEL);
    pwm_set_enabled(pwm_gpio_to_slice_num(PS_PIN_BACKLIGHT), true);
}

void lcd_enable_cursor(bool cursor_on)
{
    (void)cursor_on;
}

uint8_t lcd_get_columns(void)
{
    return (uint8_t)(WIDTH / font_8x10.width);
}

void lcd_set_foreground(uint16_t colour)
{
    foreground = colour;
}

void lcd_set_background(uint16_t colour)
{
    background = colour;
}

void lcd_solid_rectangle(uint16_t colour, uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    int total, n, i;

    if (x >= WIDTH || y >= HEIGHT || width == 0 || height == 0)
        return;
    if (x + width > WIDTH)
        width = (uint16_t)(WIDTH - x);
    if (y + height > HEIGHT)
        height = (uint16_t)(HEIGHT - y);
    total = (int)width * (int)height;
    n = total < PS_LCD_BUF_PIXELS ? total : PS_LCD_BUF_PIXELS;
    for (i = 0; i < n; i++)
        line_buf[i] = colour;
    begin_pixels(x, y, width, height);
    while (total > 0) {
        n = total < PS_LCD_BUF_PIXELS ? total : PS_LCD_BUF_PIXELS;
        spi_write16_blocking(LCD_PORT, line_buf, (size_t)n);
        total -= n;
    }
    end_pixels();
}

void lcd_blit(const uint16_t *pixels, uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    if (x >= WIDTH || y >= HEIGHT || x + width > WIDTH || y + height > HEIGHT || width == 0 || height == 0)
        return;                          /* the game clips before it calls */
    begin_pixels(x, y, width, height);
    spi_write16_blocking(LCD_PORT, pixels, (size_t)width * height);
    end_pixels();
}

void lcd_clear_screen(void)
{
    lcd_solid_rectangle(background, 0, 0, WIDTH, HEIGHT);
}

void lcd_putstr(uint8_t column, uint8_t row, const char *str)
{
    int gw = font_8x10.width;

    if ((row + 1) * GLYPH_HEIGHT > HEIGHT)
        return;                          /* below the screen: nothing to draw */
    for (; *str && (column + 1) * gw <= WIDTH; str++, column++) {
        const uint8_t *glyph = &font_8x10.glyphs[(uint8_t)*str * GLYPH_HEIGHT];
        int r, c, k = 0;

        for (r = 0; r < GLYPH_HEIGHT; r++)
            for (c = 0; c < gw; c++)
                line_buf[k++] = (glyph[r] & (0x80 >> c)) ? foreground : background;
        begin_pixels(column * gw, row * GLYPH_HEIGHT, gw, GLYPH_HEIGHT);
        spi_write16_blocking(LCD_PORT, line_buf, (size_t)gw * GLYPH_HEIGHT);
        end_pixels();
    }
}

void lcd_putstr_scaled(int x, int y, const char *str, int scale, uint16_t colour)
{
    int gw = font_8x10.width;

    for (; *str && x + gw * scale <= WIDTH; str++, x += gw * scale) {
        const uint8_t *glyph = &font_8x10.glyphs[(uint8_t)*str * GLYPH_HEIGHT];
        int r, c, k = 0;

        for (r = 0; r < GLYPH_HEIGHT * scale; r++)
            for (c = 0; c < gw * scale; c++)
                line_buf[k++] = (glyph[r / scale] & (0x80 >> (c / scale))) ? colour : background;
        begin_pixels(x, y, gw * scale, GLYPH_HEIGHT * scale);
        spi_write16_blocking(LCD_PORT, line_buf, (size_t)gw * scale * GLYPH_HEIGHT * scale);
        end_pixels();
    }
}
