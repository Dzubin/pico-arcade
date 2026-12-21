/* platform_picosystem.c: PicoSystem (RP2040) hardware layer. LCD over SPI with
 * DMA, buttons, PWM speaker, PWM backlight and LED, timing, random seed.
 * Author: Thomas Dzubin.
 *
 * This file is the only place that knows about the PicoSystem's chips. The
 * rest of the arcade calls the pf_ functions declared in platform.h, so a
 * different machine needs only a different version of this file.
 *
 * Some words used below: a GPIO is a general purpose pin that the program can
 * read or drive; PWM (pulse width modulation) switches a pin on and off very
 * fast, and the fraction of time it is on sets the brightness of a light or
 * the pitch and loudness of a speaker; SPI is a simple serial link used to
 * talk to the screen; DMA lets the chip copy memory to a device by itself,
 * while the program does other things.
 */
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "hardware/spi.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/structs/rosc.h"

#include "consts.h"
#include "pf_pins.h"
#include "platform.h"
#include "util.h"

static void lcd_command(unsigned char cmd, const unsigned char *data, int n);
static void lcd_init(void);
static void pwm_pin_init(unsigned int pin);

static int dma_channel;
static int backlight_on;

/* dma_channel is the DMA channel kept for sending pictures; backlight_on
 * is 0 until the first picture has been sent (see pf_show). */
/* The screen's start-up commands, and which pin each button is on */
static const LcdStep lcd_steps[] = PF_LCD_STEPS;

/* One button: its pin number and the BTN_ bit it stands for in the mask
 * that pf_buttons() returns */
typedef struct {
    unsigned char pin;
    unsigned int bit;
} ButtonPin;

static const ButtonPin button_pins[] = {
    { PF_PIN_SW_UP,    BTN_UP },
    { PF_PIN_SW_DOWN,  BTN_DOWN },
    { PF_PIN_SW_LEFT,  BTN_LEFT },
    { PF_PIN_SW_RIGHT, BTN_RIGHT },
    { PF_PIN_SW_A,     BTN_A },
    { PF_PIN_SW_B,     BTN_B },
    { PF_PIN_SW_X,     BTN_X },
    { PF_PIN_SW_Y,     BTN_Y }
};

/* Set up the buttons, lights, speaker, battery sensing and screen */
void pf_init(void)
{
    int i;

    /* A button connects its pin to ground, so pull each pin up */
    for (i = 0; i < UTIL_COUNT(button_pins); i++) {
        gpio_init(button_pins[i].pin);
        gpio_set_dir(button_pins[i].pin, GPIO_IN);
        gpio_pull_up(button_pins[i].pin);
    }

    /* Backlight and LED share PWM slices 6 and 7 */
    pwm_pin_init(PF_PIN_BACKLIGHT);
    pwm_pin_init(PF_PIN_LED_G);
    pwm_pin_init(PF_PIN_LED_R);
    pwm_pin_init(PF_PIN_LED_B);
    pwm_set_gpio_level(PF_PIN_BACKLIGHT, 0);
    pf_led(0, 0, 0);

    /* Speaker */
    gpio_set_function(PF_PIN_AUDIO, GPIO_FUNC_PWM);
    pwm_set_clkdiv_int_frac(PF_AUDIO_SLICE, PF_AUDIO_DIV, 0);
    pwm_set_wrap(PF_AUDIO_SLICE, PF_AUDIO_IDLE_WRAP);
    pwm_set_gpio_level(PF_PIN_AUDIO, 0);
    pwm_set_enabled(PF_AUDIO_SLICE, true);

    /* Battery sensing */
    adc_init();
    adc_gpio_init(PF_PIN_BAT_SENSE);
    gpio_init(PF_PIN_VBUS);
    gpio_set_dir(PF_PIN_VBUS, GPIO_IN);
    gpio_init(PF_PIN_CHARGE_STAT);
    gpio_set_dir(PF_PIN_CHARGE_STAT, GPIO_IN);
    gpio_pull_up(PF_PIN_CHARGE_STAT);

    lcd_init();
    dma_channel = dma_claim_unused_channel(true);
}

/* The games subtract one time from another, which only gives the right answer
 * across a restart of the count if it uses all 32 bits first (49 days). The
 * microsecond timer divided by 1000 would restart after 71 minutes, short of
 * that. */
unsigned long pf_millis(void)
{
    return (unsigned long)to_ms_since_boot(get_absolute_time());
}

/* Wait for the given number of milliseconds */
void pf_sleep_ms(unsigned long ms)
{
    sleep_ms((uint32_t)ms);
}

/* Make the mask of the buttons that are down */
unsigned int pf_buttons(void)
{
    unsigned int mask = 0;
    int i;

    /* A pin reading low means pressed; set that button's bit in the mask */
    for (i = 0; i < UTIL_COUNT(button_pins); i++) {
        if (!gpio_get(button_pins[i].pin)) {
            mask |= button_pins[i].bit;
        }
    }
    return mask;
}

/* Send one finished picture to the screen */
void pf_show(const unsigned short *pixels)
{
    static const unsigned char window[4] = { 0, 0, 0, SCREEN_W - 1 };
    unsigned long t0;
    unsigned char cmd = LCD_RAMWR;

    /* Wait for the start of the blanking period, but never for long */
    t0 = time_us_32();
    /* The screen's TE pin marks the gap between refreshes; drawing then
     * avoids tearing. First let any current gap finish, */
    while (gpio_get(PF_PIN_LCD_TE) && (time_us_32() - t0) < PF_TE_TIMEOUT_US) {
        tight_loop_contents();
    }
    /* then wait for the next one to begin */
    while (!gpio_get(PF_PIN_LCD_TE) && (time_us_32() - t0) < PF_TE_TIMEOUT_US) {
        tight_loop_contents();
    }

    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    lcd_command(LCD_CASET, window, 4);
    lcd_command(LCD_RASET, window, 4);

    gpio_put(PF_PIN_LCD_CS, 0);
    gpio_put(PF_PIN_LCD_DC, 0);
    spi_write_blocking(spi0, &cmd, 1);
    gpio_put(PF_PIN_LCD_DC, 1);

    /* Pixels go out 16 bits at a time, high byte first. A pixel is one
     * RGB565 value, so one transfer is exactly one pixel. */
    spi_set_format(spi0, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    /* DMA copies the whole picture to the SPI port; the braces let c be
     * declared here */
    {
        dma_channel_config c = dma_channel_get_default_config(dma_channel);

        /* Move 16 bits at a time, paced by the SPI port's "ready for more"
         * signal. The read address moves along the picture; the write
         * address stays on the SPI data register. */
        channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
        channel_config_set_dreq(&c, spi_get_dreq(spi0, true));
        channel_config_set_read_increment(&c, true);
        channel_config_set_write_increment(&c, false);
        dma_channel_configure(dma_channel, &c, &spi_get_hw(spi0)->dr, pixels,
                              (uint32_t)SCREEN_W * SCREEN_H, true);
        dma_channel_wait_for_finish_blocking(dma_channel);
    }
    /* Let the last bits leave before releasing the screen */
    while (spi_is_busy(spi0)) {
        tight_loop_contents();
    }
    gpio_put(PF_PIN_LCD_CS, 1);
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    /* The backlight stays off until the first picture is on the screen,
     * so the start-up noise of the controller memory is never seen. */
    if (!backlight_on) {
        backlight_on = 1;
        pwm_set_gpio_level(PF_PIN_BACKLIGHT, PF_BACKLIGHT_LEVEL);
    }
}

/* Play a square wave of hz on the speaker, or silence */
void pf_tone(unsigned int hz)
{
    unsigned long wrap;

    /* A tone too low for the speaker means silence */
    if (hz < PF_TONE_MIN_HZ) {
        pwm_set_gpio_level(PF_PIN_AUDIO, 0);
        return;
    }
    /* The clock divider is set for every note, because code that drives the
     * speaker by itself may have left it at something else */
    pwm_set_clkdiv_int_frac(PF_AUDIO_SLICE, PF_AUDIO_DIV, 0);
    /* The PWM period sets the pitch; the counter is only 16 bits. The period
     * in counts is the PWM clock (the system clock divided by PF_AUDIO_DIV)
     * divided by the wanted frequency. */
    wrap = (clock_get_hz(clk_sys) / PF_AUDIO_DIV) / hz;
    if (wrap > 65535UL) {
        wrap = 65535UL;
    }
    pwm_set_wrap(PF_AUDIO_SLICE, (uint16_t)wrap);
    /* The duty cycle (how much of each period the pin is high) sets the
     * loudness; 50 percent is the loudest */
    pwm_set_gpio_level(PF_PIN_AUDIO, (uint16_t)((wrap * PF_AUDIO_DUTY_PCT) / 100));
}

/* Set the colour of the RGB light, each part from 0 (off) to 255 (full) */
void pf_led(unsigned int r, unsigned int g, unsigned int b)
{
    /* The LED is lit when its pin is low, so the level is inverted */
    pwm_set_gpio_level(PF_PIN_LED_R, (uint16_t)(256 - r));
    pwm_set_gpio_level(PF_PIN_LED_G, (uint16_t)(256 - g));
    pwm_set_gpio_level(PF_PIN_LED_B, (uint16_t)(256 - b));
}

/* A random number to start the game's generator */
unsigned long pf_seed(void)
{
    unsigned long s = time_us_32();
    int i;

    /* Gather 32 bits from the ring oscillator, which is noisy, mixed with
     * the time */
    for (i = 0; i < 32; i++) {
        s = (s << 1) ^ (unsigned long)(rosc_hw->randombit & 1u);
        busy_wait_us(3);
    }
    /* The generator must not start from 0, so use 1 in that rare case */
    if (s == 0) {
        s = 1UL;
    }
    return s;
}

/* Restart the chip in USB boot mode, so a new program can be copied on */
void pf_loader(void)
{
    reset_usb_boot(0, 0);
}

/* Battery charge as a percentage, or -1 when the reading makes no sense */
int pf_battery_percent(void)
{
    unsigned long sum = 0;
    long mv;
    int i;

    adc_select_input(PF_BAT_ADC_INPUT);
    /* Average several readings to smooth out noise */
    for (i = 0; i < PF_BAT_SAMPLES; i++) {
        sum += adc_read();
    }
    /* Turn the reading into millivolts at the battery: counts to volts at
     * the pin, then times the divider to undo the resistors that shrink the
     * battery voltage into the ADC's range */
    mv = (long)(sum / PF_BAT_SAMPLES) * PF_ADC_VREF_MV / PF_ADC_COUNTS *
         PF_BAT_DIVIDER;
    /* Outside the believable range there is no sensible answer */
    if (mv < PF_BAT_MIN_OK_MV || mv > PF_BAT_MAX_OK_MV) {
        return -1;
    }
    if (mv <= PF_BAT_EMPTY_MV) {
        return 0;
    }
    if (mv >= PF_BAT_FULL_MV) {
        return 100;
    }
    return (int)((mv - PF_BAT_EMPTY_MV) * 100 /
                 (PF_BAT_FULL_MV - PF_BAT_EMPTY_MV));
}

/* 1 when USB power is connected, else 0 */
int pf_usb_power(void)
{
    if (gpio_get(PF_PIN_VBUS)) {
        return 1;
    }
    return 0;
}

/* 1 while the battery is charging, else 0. The charger pulls its status pin
 * low while it works, so a low pin means charging. */
int pf_charging(void)
{
    if (gpio_get(PF_PIN_CHARGE_STAT)) {
        return 0;
    }
    return 1;
}

/* Screen off and asleep until a button is pressed */
void pf_standby(void)
{
    pf_tone(0);
    pf_led(0, 0, 0);
    pwm_set_gpio_level(PF_PIN_BACKLIGHT, 0);
    lcd_command(LCD_DISPOFF, 0, 0);
    lcd_command(LCD_SLPIN, 0, 0);
    sleep_ms(10);
    /* Sleep until something is pressed */
    while (pf_buttons() == 0) {
        sleep_ms(PF_STANDBY_POLL_MS);
    }
    lcd_command(LCD_SLPOUT, 0, 0);
    sleep_ms(120);
    lcd_command(LCD_DISPON, 0, 0);
    /* Then wait for it to be let go, so it does not also act in the menu */
    while (pf_buttons() != 0) {
        sleep_ms(20);
    }
    /* The backlight comes back after the next picture is on the screen */
    backlight_on = 0;
}

/* Send one command and its data bytes (8 bit SPI) */
static void lcd_command(unsigned char cmd, const unsigned char *data, int n)
{
    gpio_put(PF_PIN_LCD_CS, 0);
    gpio_put(PF_PIN_LCD_DC, 0);
    spi_write_blocking(spi0, &cmd, 1);
    /* The D/C pin tells the screen whether a byte is a command or data */
    if (n > 0) {
        gpio_put(PF_PIN_LCD_DC, 1);
        spi_write_blocking(spi0, data, (size_t)n);
    }
    gpio_put(PF_PIN_LCD_CS, 1);
}

/* Start the SPI port and the screen controller */
static void lcd_init(void)
{
    static const unsigned char window[4] = { 0, 0, 0, SCREEN_W - 1 };
    int i;

    spi_init(spi0, PF_LCD_BAUD);
    gpio_set_function(PF_PIN_LCD_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PF_PIN_LCD_MOSI, GPIO_FUNC_SPI);
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_init(PF_PIN_LCD_CS);
    gpio_set_dir(PF_PIN_LCD_CS, GPIO_OUT);
    gpio_put(PF_PIN_LCD_CS, 1);
    gpio_init(PF_PIN_LCD_DC);
    gpio_set_dir(PF_PIN_LCD_DC, GPIO_OUT);
    gpio_init(PF_PIN_LCD_RESET);
    gpio_set_dir(PF_PIN_LCD_RESET, GPIO_OUT);
    gpio_init(PF_PIN_LCD_TE);
    gpio_set_dir(PF_PIN_LCD_TE, GPIO_IN);

    /* A short low pulse on the reset pin */
    gpio_put(PF_PIN_LCD_RESET, 0);
    sleep_ms(20);
    gpio_put(PF_PIN_LCD_RESET, 1);
    sleep_ms(120);

    lcd_command(LCD_SWRESET, 0, 0);
    sleep_ms(150);
    /* Send the table of settings, one command at a time */
    for (i = 0; i < (int)(sizeof(lcd_steps) / sizeof(lcd_steps[0])); i++) {
        lcd_command(lcd_steps[i].cmd, lcd_steps[i].data, lcd_steps[i].count);
    }
    lcd_command(LCD_SLPOUT, 0, 0);
    sleep_ms(120);
    lcd_command(LCD_DISPON, 0, 0);
    sleep_ms(100);
    lcd_command(LCD_CASET, window, 4);
    lcd_command(LCD_RASET, window, 4);
}

/* Put a pin on its PWM slice with the common wrap value */
static void pwm_pin_init(unsigned int pin)
{
    unsigned int slice;

    gpio_set_function(pin, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(pin);
    pwm_set_wrap(slice, PF_PWM_WRAP);
    pwm_set_enabled(slice, true);
}
