/* pf_save_consts.h: where the saved scores live in the Pico's flash.
 * Author: Thomas Dzubin.
 */
#ifndef PF_SAVE_CONSTS_H
#define PF_SAVE_CONSTS_H

/* Bytes from the start of the flash chip to the first slot. One megabyte in
 * is past the program (well under half a megabyte) and inside every board
 * this runs on: the smallest has 2 MB. A fixed place near the start, rather
 * than the very end, also means a board whose chip is smaller than its
 * board file says cannot make the writes wrap round onto the program. A
 * new .uf2 copied over USB only replaces the blocks it contains, so the
 * saved scores stay. */
#define PF_SAVE_OFFSET      0x100000UL

/* How long to wait for the other core to stand still, in milliseconds */
#define PF_SAVE_LOCK_MS     1000

#endif
