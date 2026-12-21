/* util.h: random numbers and small integer helpers (portable ISO C).
 * Author: Thomas Dzubin.
 *
 * "Portable ISO C" means nothing here depends on a particular machine, so the
 * same code runs on the PicoSystem, the PicoCalc and a PC.
 */
#ifndef UTIL_H
#define UTIL_H

/* The smaller or larger of two values. These are macros: the text is pasted
 * into the code where it is used, so they work for any number type. Take care
 * not to give them an argument with a side effect such as i++, because the
 * argument appears twice. */
#define UTIL_MIN(a, b)  ((a) < (b) ? (a) : (b))
/* How many entries an array has: the size of the whole array in bytes divided
 * by the size of one entry. Works only on a real array, not on a pointer. */
#define UTIL_COUNT(a)   ((int)(sizeof(a) / sizeof((a)[0])))
#define UTIL_MAX(a, b)  ((a) > (b) ? (a) : (b))

/* Start the generator from a seed, and fetch the next raw 32 bit number */
void rnd_seed(unsigned long seed);
unsigned long rnd_next(void);

/* 0 up to n - 1 */
int rnd(int n);

/* lo up to hi, both included */
int rnd_range(int lo, int hi);

/* Whole square root, and keeping a number inside a range */
long util_isqrt(long v);
int util_clamp(int v, int lo, int hi);

/* Seconds left for a count of frames, rounded up */
int util_seconds(int frames);

#endif
