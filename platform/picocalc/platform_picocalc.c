/* platform_picocalc.c: PicoCalc (RP2040 or RP2350) hardware layer, built on
 * the drivers of picocalc-text-starter by Blair Leduc. The second core does
 * nothing but talk to the keyboard controller (keys, battery, backlight), so
 * that its slow I2C bus never holds up a frame. The picture is stretched to
 * the screen a few rows at a time while the rows before are being sent.
 * Author: Thomas Dzubin.
 *
 * This file is the only place that knows about the PicoCalc. The rest of the
 * arcade calls the pf_ functions declared in platform.h. The games always
 * draw a 240 by 240 picture; pf_show() enlarges it to fit the 320 by 320
 * screen (every row and column of the picture is repeated or skipped as
 * needed, which is called nearest pixel scaling).
 *
 * Two processor cores are used. Core 0 runs the games. Core 1 only talks to
 * the keyboard controller over I2C, a slow bus, and passes the buttons and
 * the battery level to core 0 through a few shared variables. A
 * critical_section is a lock: while one core holds it the other waits, so
 * that a number is never read halfway through being changed.
 */
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "pico/critical_section.h"
#include "pico/rand.h"
#include "hardware/dma.h"
#include "hardware/i2c.h"
#include "hardware/spi.h"

#include "drivers/audio.h"
#include "drivers/keyboard.h"
#include "drivers/lcd.h"
#include "drivers/southbridge.h"

#include "consts.h"
#include "platform.h"
#include "scale.h"
#include "util.h"
#include "pf_picocalc.h"

static void keyboard_core(void);
static void key_event(uint16_t event);
static int controller_read(uint8_t reg, uint8_t *out);
static void set_window(int x0, int y0, int x1, int y1);

/* Which keyboard code stands for which game button. Several keys may stand
 * for the same button (Enter and Space are also A). */
typedef struct {
    unsigned char key;
    unsigned int bit;
} KeyMap;

static const KeyMap key_map[] = PF_KEY_MAP;

/* Shared between the cores, guarded by lock */
static critical_section_t lock;
static unsigned int now_held;       /* buttons down now */
static unsigned int tapped;         /* went down since last asked */

/* Written by the second core, read by the first, and the other way round */
static volatile int battery_pct = -1;
static volatile int battery_charging;
static volatile int light_off;      /* 1 while the backlight should be dark */

static unsigned char key_down[UTIL_COUNT(key_map)];    /* second core only */

static int dma_channel;

/* The audio driver looks at this flag (set elsewhere in the starter by the
 * Break key) while it plays a song; the games never use that */
volatile bool user_interrupt;

/* Start the keyboard, sound, screen and DMA, then set the second core going */
void pf_init(void)
{
    sb_init();
    audio_init();
    lcd_init();
    lcd_enable_cursor(false);
    dma_channel = dma_claim_unused_channel(true);
    critical_section_init(&lock);
    multicore_launch_core1(keyboard_core);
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

/* Buttons down now, plus any tapped and let go since the last call */
unsigned int pf_buttons(void)
{
    unsigned int mask;

    critical_section_enter_blocking(&lock);
    mask = now_held | tapped;
    tapped = 0;
    critical_section_exit(&lock);
    return mask;
}

/* Stretch the picture and send it to the screen. There are two buffers: one
 * is filled while the other is on its way. */
void pf_show(const unsigned short *pixels)
{
    static uint16_t band[2][PF_OUT_W * PF_BAND_ROWS];
    dma_channel_config c;
    int which = 0;
    int y;
    int r;
    int n;

    /* Aim the screen at the picture area and switch SPI to 16 bit words */
    set_window(PF_OUT_X, PF_OUT_Y, PF_OUT_X + PF_OUT_W - 1,
               PF_OUT_Y + PF_OUT_H - 1);
    spi_set_format(LCD_SPI, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_put(LCD_DCX, 1);
    gpio_put(LCD_CSX, 0);

    /* DMA copies a buffer to the SPI port without the processor's help */
    c = dma_channel_get_default_config(dma_channel);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
    channel_config_set_dreq(&c, spi_get_dreq(LCD_SPI, true));
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);

    /* Work through the screen one band of rows at a time */
    for (y = 0; y < PF_OUT_H; y += n) {
        /* A band is PF_BAND_ROWS rows, or fewer for the last one */
        n = PF_BAND_ROWS;
        if (PF_OUT_H - y < PF_BAND_ROWS) {
            n = PF_OUT_H - y;
        }
        /* Stretch each row of this band from the matching row of the picture */
        for (r = 0; r < n; r++) {
            scale_row(pixels +
                      (long)scale_source_row(y + r, SCREEN_H, PF_OUT_H) *
                      SCREEN_W, SCREEN_W, band[which] + r * PF_OUT_W,
                      PF_OUT_W);
        }
        /* Wait until the band before has gone, start this one, and swap
         * buffers (which is 0, then 1, then 0 again) */
        dma_channel_wait_for_finish_blocking(dma_channel);
        dma_channel_configure(dma_channel, &c, &spi_get_hw(LCD_SPI)->dr,
                              band[which], (uint32_t)(n * PF_OUT_W), true);
        which = !which;
    }

    dma_channel_wait_for_finish_blocking(dma_channel);
    /* Let the last bits leave before releasing the screen */
    while (spi_is_busy(LCD_SPI)) {
        tight_loop_contents();
    }
    gpio_put(LCD_CSX, 1);
    spi_set_format(LCD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}

/* A tone too low for the speaker means silence */
void pf_tone(unsigned int hz)
{
    if (hz < PF_TONE_MIN_HZ) {
        audio_stop();
    } else {
        audio_play_sound(hz, hz);
    }
}

/* The PicoCalc has no coloured light to flash */
void pf_led(unsigned int r, unsigned int g, unsigned int b)
{
    (void)r;
    (void)g;
    (void)b;
}

/* A random number to start the game's generator */
unsigned long pf_seed(void)
{
    unsigned long s = get_rand_32();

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

/* Battery charge as a percentage, or -1 when the controller has not said.
 * The second core keeps battery_pct up to date. */
int pf_battery_percent(void)
{
    return battery_pct;
}

/* The controller only says whether it is charging, which is as close to
 * knowing about USB power as this machine gets */
int pf_usb_power(void)
{
    return battery_charging;
}

/* 1 while the battery is charging, else 0 */
int pf_charging(void)
{
    return battery_charging;
}

/* Dark screen until a button is pressed */
void pf_standby(void)
{
    int waited;

    pf_tone(0);
    light_off = 1;
    lcd_display_off();
    /* Sleep until something is pressed */
    while (pf_buttons() == 0) {
        sleep_ms(PF_WAKE_POLL_MS);
    }
    lcd_display_on();
    light_off = 0;
    /* Then wait for it to be let go, so it does not also act in the menu
     * (but give up after a while) */
    for (waited = 0; waited < PF_WAKE_WAIT_MS && pf_buttons() != 0;
         waited += PF_WAKE_POLL_MS) {
        sleep_ms(PF_WAKE_POLL_MS);
    }
}

/* Tell the screen which rectangle the pixels that follow belong to */
static void set_window(int x0, int y0, int x1, int y1)
{
    lcd_write_cmd(LCD_CMD_CASET);
    lcd_write_data(4, UPPER8(x0), LOWER8(x0), UPPER8(x1), LOWER8(x1));
    lcd_write_cmd(LCD_CMD_RASET);
    lcd_write_data(4, UPPER8(y0), LOWER8(y0), UPPER8(y1), LOWER8(y1));
    lcd_write_cmd(LCD_CMD_RAMWR);
}

/* Everything on the I2C bus happens here, on the second core */
static void keyboard_core(void)
{
    uint8_t answer[2];
    uint32_t asked = 0;
    uint16_t event;
    int tries;
    int level;
    int dark = 0;
    int i;

    /* Let the first core stop this one while it writes the saved scores to
     * flash (this core's code is in flash too) */
    flash_safe_execute_core_init();
    /* Remember the brightness, to put it back after standby */
    level = sb_read_lcd_backlight();
    if (level == 0) {
        level = PF_BACKLIGHT_DEFAULT;
    }
    /* Old controller firmware does not answer about the battery, and asking
     * it anyway can stop the keyboard, so look at the version first */
    tries = 0;
    if (controller_read(PF_SB_REG_VERSION, answer) && answer[1] != 0) {
        tries = PF_BATTERY_TRIES;
    }

    /* Round and round for ever */
    for (;;) {
        /* Take the waiting key events, up to a limit per round */
        for (i = 0; i < PF_KEY_DRAIN; i++) {
            event = sb_read_keyboard();
            /* A state of zero means there are no more */
            if ((event >> 8) == 0) {
                break;
            }
            key_event(event);
        }
        /* Make the backlight match what the first core last asked for. Only
         * this core changes dark, so a request made while it is busy on the
         * bus is still seen next time round */
        if (light_off != dark) {
            dark = light_off;
            if (dark) {
                sb_write_lcd_backlight(0);
            } else {
                sb_write_lcd_backlight((uint8_t)level);
            }
        }
        /* Read the battery now and then; after several failures in a row
         * stop asking */
        if (tries > 0 && (asked == 0 ||
            to_ms_since_boot(get_absolute_time()) - asked >= PF_BATTERY_MS)) {
            asked = to_ms_since_boot(get_absolute_time());
            if (controller_read(SB_REG_BAT, answer) &&
                answer[0] == SB_REG_BAT) {
                /* The top bit of the answer says charging, the other seven
                 * are the percent */
                battery_charging = (answer[1] & 0x80) != 0;
                battery_pct = answer[1] & 0x7F;
                tries = PF_BATTERY_TRIES;
            } else {
                tries--;
            }
        }
        sleep_ms(PF_KEY_POLL_MS);
    }
}

/* One key going down, staying down or coming up */
static void key_event(uint16_t event)
{
    int state = event >> 8;
    int code = event & 0xFF;
    unsigned int mask = 0;
    unsigned int fresh = 0;
    int i;

    /* One particular key restarts into the USB loader */
    if (code == PF_KEY_BOOTSEL && state == KEY_STATE_PRESSED) {
        reset_usb_boot(0, 0);
    }
    /* Treat capitals as small letters */
    if (code >= 'A' && code <= 'Z') {
        code += 'a' - 'A';          /* Shift must not leave a key stuck */
    }
    /* Update every key that has this code, and rebuild the mask of all
     * buttons held */
    for (i = 0; i < UTIL_COUNT(key_map); i++) {
        if (key_map[i].key == code) {
            /* Note whether it went down, is still down or came up */
            if (state == KEY_STATE_PRESSED) {
                key_down[i] = 1;
                fresh |= key_map[i].bit;
            } else if (state == KEY_STATE_HOLD) {
                key_down[i] = 1;
            } else if (state == KEY_STATE_RELEASED) {
                key_down[i] = 0;
            }
        }
        if (key_down[i]) {
            mask |= key_map[i].bit;
        }
    }
    /* Hand the result to the first core; the lock stops the two clashing */
    critical_section_enter_blocking(&lock);
    now_held = mask;
    tapped |= fresh;
    critical_section_exit(&lock);
}

/* Ask the controller for a register, give it time, read two bytes */
static int controller_read(uint8_t reg, uint8_t *out)
{
    if (i2c_write_timeout_us(SB_I2C, SB_ADDR, &reg, 1, false,
                             PF_SB_TIMEOUT_US) != 1) {
        return 0;
    }
    sleep_ms(PF_SB_SETTLE_MS);
    return i2c_read_timeout_us(SB_I2C, SB_ADDR, out, 2, false,
                               PF_SB_TIMEOUT_US) == 2;
}
