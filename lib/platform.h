/* platform.h: the only things the games need from the hardware.
 * Each target supplies these functions in its own file under platform/;
 * nothing above this layer knows about pins, SPI or PWM.
 * Author: Thomas Dzubin.
 *
 * For a beginner: this header is a list of promises. The PicoSystem folder
 * and the PicoCalc folder each contain a .c file that keeps every one of these
 * promises in its own way (different screen chip, different buttons, different
 * speaker). The rest of the program calls only these names, so it runs on
 * either machine without changing a line. A new machine needs one new file
 * that provides these functions, and nothing else changes.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

/* Set up the screen, buttons, speaker, LED and clock. Called once at start. */
void pf_init(void);

/* Milliseconds since start, wraps after about 49 days. The "unsigned long"
 * is a 32 bit number at least; when it passes its biggest value it starts
 * again from zero, so code that compares times subtracts them instead. */
unsigned long pf_millis(void);
void pf_sleep_ms(unsigned long ms);

/* Bit mask of the BTN_ values from consts.h that are held down now. The two
 * machines have different buttons; each platform file turns its own into
 * these same eight logical buttons. */
unsigned int pf_buttons(void);

/* Show a SCREEN_W by SCREEN_H picture of 16 bit pixels, row by row. The
 * games always draw 240 by 240; a platform with a bigger screen stretches the
 * picture itself. */
void pf_show(const unsigned short *pixels);

/* Square wave on the speaker; 0 is silence */
void pf_tone(unsigned int hz);

/* RGB LED, 0 to 255 for each colour */
void pf_led(unsigned int r, unsigned int g, unsigned int b);

/* A seed for the random number generator. It should differ every time the
 * machine starts, so no two runs play the same. */
unsigned long pf_seed(void);

/* Go back to the USB loader so a new program can be copied on */
void pf_loader(void);

/* Battery charge from 0 to 100 percent, or -1 when it cannot be read */
int pf_battery_percent(void);

/* 1 when USB power is plugged in, 0 when not */
int pf_usb_power(void);

/* 1 while the charger is charging the battery, 0 when not */
int pf_charging(void);

/* Screen, speaker and LED off until a button is pressed. Returns once a
 * button has been pressed and let go again, with the screen back on. */
void pf_standby(void);

/* Saved data that survives switching off. There are STORE_SLOTS areas, each
 * STORE_SLOT_SIZE bytes (store_consts.h), that start out holding whatever the
 * machine's storage holds when it is blank. store.c does the rest. */

/* Copy len bytes from the start of a slot into buf */
void pf_save_read(int slot, void *buf, int len);

/* Erase a slot and write len bytes at its start; len is a whole number of
 * STORE_PAGE bytes. Returns 1 when done, 0 when the machine could not. The
 * write can take about a tenth of a second, during which the program stands
 * still. */
int pf_save_write(int slot, const void *buf, int len);

#endif
