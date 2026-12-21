/* scores_consts.h: sizes of the top scores table and of its saved form.
 * Author: Thomas Dzubin.
 */
#ifndef SCORES_CONSTS_H
#define SCORES_CONSTS_H

#include "store_consts.h"

#define SCORES_TOP          3       /* scores kept for each game */
#define SCORE_NAME_BYTES    8       /* room for a name and its end mark */

/* Games the saved table has room for. A game is found by a number made from
 * its menu name, not by its place in the menu, so the menu can be put in a
 * new order or have games added without the scores moving to the wrong
 * game. */
#define SCORES_RECORDS      40

/* The saved form, byte by byte: a version, a spare byte, then for each game
 * its number (4 bytes) and its SCORES_TOP entries of a score (4 bytes) and a
 * name (SCORE_NAME_BYTES). A different version is not read. */
#define SCORES_VERSION      1
#define SCORES_HEAD_BYTES   2
#define SCORES_ENTRY_BYTES  (4 + SCORE_NAME_BYTES)
#define SCORES_RECORD_BYTES (4 + SCORES_TOP * SCORES_ENTRY_BYTES)
#define SCORES_DATA_BYTES   (SCORES_HEAD_BYTES + \
                             SCORES_RECORDS * SCORES_RECORD_BYTES)

/* The number of a game is a 32 bit FNV-1a hash of its menu name */
#define SCORES_HASH_START   2166136261UL
#define SCORES_HASH_PRIME   16777619UL
#define SCORES_MASK32       0xFFFFFFFFUL
#define SCORES_MAX          2147483647UL    /* biggest score kept */

#endif
