/* store_consts.h: sizes and markers for the saved data that survives power
 * off (see store.c). Author: Thomas Dzubin.
 */
#ifndef STORE_CONSTS_H
#define STORE_CONSTS_H

/* The saved data is kept in two areas ("slots") that take turns, so that a
 * write interrupted by power loss can only spoil the older copy. */
#define STORE_SLOTS         2
#define STORE_SLOT_SIZE     4096    /* bytes reserved for each slot: one flash
                                     * sector, the smallest part that can be
                                     * erased */
#define STORE_PAGE          256     /* flash is written in whole pages */

/* One copy as written: a header, the data and unused bytes. It is a whole
 * number of pages and fits in a slot. */
#define STORE_IMAGE_SIZE    2048
#define STORE_HEADER_SIZE   16
#define STORE_DATA_MAX      (STORE_IMAGE_SIZE - STORE_HEADER_SIZE)

/* Header layout, in bytes from the start of the image */
#define STORE_OFF_MAGIC     0       /* four bytes, STORE_MAGIC */
#define STORE_OFF_SEQ       4       /* four bytes, counts up with each save */
#define STORE_OFF_LEN       8       /* two bytes, length of the data */
#define STORE_OFF_CRC       12      /* four bytes, check value */

#define STORE_MAGIC         0x41524353UL    /* the letters ARCS */
#define STORE_MASK32        0xFFFFFFFFUL
#define STORE_HALF32        0x80000000UL

/* The check value is a CRC-32: this is its polynomial, in the bit order used
 * when the bits are taken from the low end */
#define STORE_CRC_POLY      0xEDB88320UL
#define STORE_CRC_START     0xFFFFFFFFUL

/* What an erased flash byte reads as; the unused tail of an image is left
 * like it */
#define STORE_BLANK         0xFF

#endif
