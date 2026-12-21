/* store.h: a small block of data that survives switching off. Portable ISO C
 * on top of the pf_save functions in platform.h.
 * Author: Thomas Dzubin.
 *
 * The block is kept twice, in two slots that take turns. Each copy carries a
 * count of saves and a check value, so a copy that was cut short by a power
 * failure is noticed and the other, older one is used instead.
 */
#ifndef STORE_H
#define STORE_H

#include "store_consts.h"

/* Copies the newest good block into data and returns 1, or returns 0 when
 * there is none, or when it is not exactly len bytes (for example after the
 * layout changed). len must not be more than STORE_DATA_MAX. */
int store_load(void *data, int len);

/* Saves a block of len bytes (at most STORE_DATA_MAX) in the older slot and
 * checks that it reads back. Returns 1 when it did, 0 when not; the previous
 * copy is still good in that case. The write takes about a tenth of a second
 * during which nothing else runs. */
int store_save(const void *data, int len);

#endif
