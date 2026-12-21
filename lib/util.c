/* util.c: random numbers and small integer helpers.
 * Author: Thomas Dzubin.
 *
 * Everything here is plain integer arithmetic: the program never uses
 * floating point, because the small processors it runs on do it slowly.
 */
#include "consts.h"
#include "util.h"

/* The generator's whole state; it must never be zero. "static" keeps the
 * variable private to this file, so no other file can change it by accident.
 * The number 2463534242 is the starting value that the xorshift method's
 * author suggests. */
static unsigned long rnd_state = 2463534242UL;

/* Start the random numbers from a given seed. The same seed always gives the
 * same series of numbers, so the seed should come from something that
 * changes, such as the time. */
void rnd_seed(unsigned long seed)
{
    /* A seed of zero would make xorshift give zero for ever */
    rnd_state = (seed & 0xFFFFFFFFUL);
    if (rnd_state == 0) {
        rnd_state = 2463534242UL;
    }
}

/* Marsaglia xorshift, kept to 32 bits so it acts the same everywhere.
 *
 * It is a "pseudo random" generator: each call scrambles the 32 bits of the
 * state by shifting them and mixing them back in with exclusive or (^), and
 * the result looks random. The "& 0xFFFFFFFF" parts throw away any bits
 * above 32, in case "unsigned long" is 64 bits wide on a machine. */
unsigned long rnd_next(void)
{
    unsigned long x = rnd_state;

    x ^= (x << 13) & 0xFFFFFFFFUL;      /* mix in a copy shifted left */
    x ^= (x >> 17);                     /* then one shifted right */
    x ^= (x << 5) & 0xFFFFFFFFUL;       /* then a small shift left */
    rnd_state = x & 0xFFFFFFFFUL;
    return rnd_state;
}

/* A number from 0 to n - 1. For example rnd(6) gives 0, 1, 2, 3, 4 or 5. */
int rnd(int n)
{
    /* Nothing to choose from: the only answer is 0 (this also stops a
     * divide by zero below) */
    if (n <= 1) {
        return 0;
    }
    /* The low bits are the weakest, so drop them (shift right 8 places).
     * "%" is the remainder after dividing by n, which folds the big number
     * into the range 0 to n - 1. */
    return (int)((rnd_next() >> 8) % (unsigned long)n);
}

/* A number from lo to hi, both ends possible. rnd_range(1, 6) is a die. */
int rnd_range(int lo, int hi)
{
    return lo + rnd(hi - lo + 1);
}

/* Square root of a whole number, rounded down, worked out one binary digit
 * at a time without floating point.
 *
 * The idea is the long hand square root from school, but in base two: the
 * answer is found from its biggest digit down to its smallest, and each digit
 * is either 1 or 0 depending on whether the number still has enough left to
 * pay for it. */
long util_isqrt(long v)
{
    long r = 0;             /* the root found so far */
    long bit = 1L << 30;    /* the digit being tried, a power of four */

    if (v <= 0) {
        return 0;
    }
    /* Start from the largest power of four that is not bigger than v */
    while (bit > v) {
        bit >>= 2;
    }
    /* Try each digit of the answer, from the top down */
    while (bit != 0) {
        /* This digit of the root is a one: take its share out of v */
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            /* This digit is a zero: just move the root along */
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/* Keep v between lo and hi: below lo gives lo, above hi gives hi, and
 * anything in between comes back unchanged. */
int util_clamp(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

/* Whole seconds left, rounded up so that 0 shows only at the very end.
 * Adding FPS - 1 before the divide is the usual trick for rounding up with
 * whole numbers. */
int util_seconds(int frames)
{
    if (frames <= 0) {
        return 0;
    }
    return (frames + FPS - 1) / FPS;
}
