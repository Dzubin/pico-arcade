/* store.c: saved data that survives switching off, kept in two slots that
 * take turns. Portable ISO C; the hardware is behind pf_save_read() and
 * pf_save_write() (platform.h).
 * Author: Thomas Dzubin.
 *
 * Each copy is written as one image: a 16 byte header (a marker, a count of
 * saves, the length of the data and a CRC-32 check value) followed by the
 * data. To save, the older slot is erased and rewritten while the newer one
 * stays untouched. If the power fails part way, the half written slot fails
 * its check value and the next start simply uses the other one.
 */
#include <string.h>

#include "store.h"
#include "platform.h"

/* One image, used for reading and for building the next write. It lives in
 * RAM because the flash cannot be read while it is being written. */
static unsigned char image[STORE_IMAGE_SIZE];

/* Which slot holds the newest good copy (-1 when none does or when the slots
 * have not been looked at yet) and that copy's count of saves */
static int newest_slot = -1;
static unsigned long newest_seq;
static int scanned;

/* Little endian numbers in the image, so the layout does not depend on the
 * machine */
static void put_u32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)(v & 0xFF);
    p[1] = (unsigned char)((v >> 8) & 0xFF);
    p[2] = (unsigned char)((v >> 16) & 0xFF);
    p[3] = (unsigned char)((v >> 24) & 0xFF);
}

static unsigned long get_u32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

/* CRC-32 of len bytes, carrying on from crc. Each byte is mixed in one bit
 * at a time: shift right, and when a 1 falls off the end, flip bits with the
 * polynomial. Slow but tiny, and it only runs on a couple of kilobytes. */
static unsigned long crc_add(unsigned long crc, const unsigned char *p, int len)
{
    int i;
    int bit;

    for (i = 0; i < len; i++) {
        crc ^= p[i];
        for (bit = 0; bit < 8; bit++) {
            if (crc & 1UL) {
                crc = (crc >> 1) ^ STORE_CRC_POLY;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc & STORE_MASK32;
}

/* The check value of the image now in memory: the header up to the check
 * value itself, then the data */
static unsigned long image_crc(int len)
{
    unsigned long crc = STORE_CRC_START;

    crc = crc_add(crc, image, STORE_OFF_CRC);
    crc = crc_add(crc, image + STORE_HEADER_SIZE, len);
    return crc ^ STORE_MASK32;
}

/* 1 when a count of saves is later than another. The difference is taken
 * modulo 2 to the power 32 and a "small" one counts as later, so the
 * comparison still works after the count wraps round to zero. */
static int is_later(unsigned long a, unsigned long b)
{
    unsigned long d = (a - b) & STORE_MASK32;

    return d != 0 && d < STORE_HALF32;
}

/* Reads a slot into image and says whether it holds a good copy. On success
 * *seq is its count of saves and *len its data length. */
static int read_slot(int slot, unsigned long *seq, int *len)
{
    int n;

    pf_save_read(slot, image, STORE_IMAGE_SIZE);
    /* An erased or never written slot has no marker */
    if (get_u32(image + STORE_OFF_MAGIC) != STORE_MAGIC) {
        return 0;
    }
    n = image[STORE_OFF_LEN] | (image[STORE_OFF_LEN + 1] << 8);
    if (n > STORE_DATA_MAX) {
        return 0;
    }
    /* A copy cut short, or damaged, does not match its check value */
    if (get_u32(image + STORE_OFF_CRC) != image_crc(n)) {
        return 0;
    }
    *seq = get_u32(image + STORE_OFF_SEQ);
    *len = n;
    return 1;
}

/* Look at every slot once to find the newest good copy */
static void scan(void)
{
    unsigned long seq;
    int len;
    int slot;

    newest_slot = -1;
    newest_seq = 0;
    for (slot = 0; slot < STORE_SLOTS; slot++) {
        /* Keep the slot with the latest count of saves */
        if (read_slot(slot, &seq, &len) &&
            (newest_slot < 0 || is_later(seq, newest_seq))) {
            newest_slot = slot;
            newest_seq = seq;
        }
    }
    scanned = 1;
}

int store_load(void *data, int len)
{
    unsigned long seq;
    int n;

    scan();
    if (newest_slot < 0) {
        return 0;
    }
    /* Read the winner again: scanning left the last slot in image */
    if (!read_slot(newest_slot, &seq, &n) || n != len) {
        return 0;
    }
    memcpy(data, image + STORE_HEADER_SIZE, (size_t)len);
    return 1;
}

int store_save(const void *data, int len)
{
    unsigned long seq;
    int n;
    int slot;

    if (len < 0 || len > STORE_DATA_MAX) {
        return 0;
    }
    /* Never write before knowing which slot is the newer one */
    if (!scanned) {
        scan();
    }
    /* The other slot from the newest copy; the first slot if there is none */
    if (newest_slot < 0) {
        slot = 0;
        seq = 1;
    } else {
        slot = (newest_slot + 1) % STORE_SLOTS;
        seq = (newest_seq + 1) & STORE_MASK32;
    }
    /* Build the image: unused bytes stay at the erased value */
    memset(image, STORE_BLANK, sizeof(image));
    put_u32(image + STORE_OFF_MAGIC, STORE_MAGIC);
    put_u32(image + STORE_OFF_SEQ, seq);
    image[STORE_OFF_LEN] = (unsigned char)(len & 0xFF);
    image[STORE_OFF_LEN + 1] = (unsigned char)((len >> 8) & 0xFF);
    memcpy(image + STORE_HEADER_SIZE, data, (size_t)len);
    put_u32(image + STORE_OFF_CRC, image_crc(len));
    if (!pf_save_write(slot, image, STORE_IMAGE_SIZE)) {
        return 0;
    }
    /* Read it back through the same checks as at start up */
    if (!read_slot(slot, &seq, &n) || n != len) {
        return 0;
    }
    newest_slot = slot;
    newest_seq = seq;
    return 1;
}
