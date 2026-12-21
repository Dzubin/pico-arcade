/* scores.c: the top three scores of each game, saved through store.c.
 * Author: Thomas Dzubin.
 *
 * The lists are kept in RAM while the program runs and written out whenever
 * one changes. Each game's list is found by a number made from the game's menu
 * name (a hash), so reordering the menu does not mix the lists up.
 */
#include <string.h>

#include "scores.h"
#include "store.h"

/* One game's lists as kept in RAM; an id of 0 marks a free record */
typedef struct {
    unsigned long id;
    ScoreEntry top[SCORES_TOP];
} Record;

static Record records[SCORES_RECORDS];

/* What scores_top() gives for a game that has no record yet */
static const ScoreEntry empty_top[SCORES_TOP];

/* The saved form is built and read in this buffer */
static unsigned char block[SCORES_DATA_BYTES];

/* A number for a game, from its menu name: FNV-1a, which mixes in one byte
 * at a time by xor and then multiply. The result is kept to 32 bits so every
 * machine agrees, and 0 is avoided because 0 means "free record". */
static unsigned long game_id(const char *name)
{
    unsigned long h = SCORES_HASH_START;

    for (; *name; name++) {
        h ^= (unsigned char)*name;
        h = (h * SCORES_HASH_PRIME) & SCORES_MASK32;
    }
    if (h == 0) {
        h = 1;
    }
    return h;
}

/* The record for a game, or 0 if it has none */
static Record *find_record(unsigned long id)
{
    int i;

    for (i = 0; i < SCORES_RECORDS; i++) {
        if (records[i].id == id) {
            return &records[i];
        }
    }
    return 0;
}

/* The record for a game, started if it had none. When every record is in use
 * (only possible if many games have come and gone) the last one is reused. */
static Record *make_record(unsigned long id)
{
    Record *r = find_record(id);
    int i;

    if (r) {
        return r;
    }
    /* Look for the first free record */
    for (i = 0; i < SCORES_RECORDS && records[i].id != 0; i++) {
    }
    if (i == SCORES_RECORDS) {
        i = SCORES_RECORDS - 1;
    }
    memset(&records[i], 0, sizeof(records[i]));
    records[i].id = id;
    return &records[i];
}

/* Four bytes, least significant first, as in store.c */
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

/* Turn the records into the saved form and write it out */
static void save_all(void)
{
    unsigned char *p = block;
    int i;
    int k;

    memset(block, 0, sizeof(block));
    *p++ = SCORES_VERSION;
    p++;                        /* the spare byte stays zero */
    /* Each record: its id, then its entries */
    for (i = 0; i < SCORES_RECORDS; i++) {
        put_u32(p, records[i].id);
        p += 4;
        for (k = 0; k < SCORES_TOP; k++) {
            put_u32(p, (unsigned long)records[i].top[k].score);
            p += 4;
            memcpy(p, records[i].top[k].name, SCORE_NAME_BYTES);
            p += SCORE_NAME_BYTES;
        }
    }
    /* If the write fails the lists still work until power off */
    store_save(block, SCORES_DATA_BYTES);
}

void scores_load(void)
{
    const unsigned char *p = block;
    ScoreEntry *e;
    unsigned long v;
    int i;
    int k;
    int c;

    memset(records, 0, sizeof(records));
    if (!store_load(block, SCORES_DATA_BYTES) || block[0] != SCORES_VERSION) {
        return;
    }
    p += SCORES_HEAD_BYTES;
    for (i = 0; i < SCORES_RECORDS; i++) {
        records[i].id = get_u32(p);
        p += 4;
        for (k = 0; k < SCORES_TOP; k++) {
            e = &records[i].top[k];
            v = get_u32(p);
            p += 4;
            memcpy(e->name, p, SCORE_NAME_BYTES);
            p += SCORE_NAME_BYTES;
            /* The data passed its check, but be careful all the same: a
             * score must be a sensible number and a name only capitals,
             * ended by a zero byte. Anything odd makes an empty line. */
            e->name[SCORE_NAME_BYTES - 1] = 0;
            for (c = 0; e->name[c]; c++) {
                if (e->name[c] < 'A' || e->name[c] > 'Z') {
                    v = 0;
                }
            }
            if (v == 0 || v > SCORES_MAX) {
                e->score = 0;
                memset(e->name, 0, SCORE_NAME_BYTES);
            } else {
                e->score = (int)v;
            }
        }
    }
}

const ScoreEntry *scores_top(const char *game)
{
    const Record *r = find_record(game_id(game));

    return r ? r->top : empty_top;
}

int scores_add(const char *game, int score, const char *player)
{
    Record *r;
    int rank;
    int i;

    if (score <= 0) {
        return 0;
    }
    r = find_record(game_id(game));
    /* The first line this score beats or equals: a tie takes the place of
     * the older score and pushes it down. A game with no record yet has only
     * empty lines, so any score is in. */
    rank = 0;
    if (r) {
        for (; rank < SCORES_TOP && score < r->top[rank].score; rank++) {
        }
    }
    if (rank == SCORES_TOP) {
        return 0;
    }
    /* Only a score that gets in uses up a record */
    if (!r) {
        r = make_record(game_id(game));
    }
    /* Move the lines below down one to make room, the last one dropping off */
    for (i = SCORES_TOP - 1; i > rank; i--) {
        r->top[i] = r->top[i - 1];
    }
    r->top[rank].score = score;
    memset(r->top[rank].name, 0, SCORE_NAME_BYTES);
    strncpy(r->top[rank].name, player, SCORE_NAME_BYTES - 1);
    save_all();
    return rank + 1;
}

void scores_clear(void)
{
    memset(records, 0, sizeof(records));
    save_all();
}
