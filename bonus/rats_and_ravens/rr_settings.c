/*
 *  Rats and Ravens: reading and writing the settings file
 *  Portable ISO C. This target has no file system, so the settings are the built-in defaults.
 *  Author: Thomas Dzubin.
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "rr_settings.h"

rr_settings_t cfg;

/* One row of a table, so it can be walked */
typedef struct {
    const char *key;
    int         offset;        /* of the field inside its structure */
    int         def, lo, hi;
    int         section;
    const char *text;
} row_t;

#define SETTING(sec, key, field, def, lo, hi, text) \
    { key, (int)offsetof(rr_settings_t, field), def, lo, hi, sec, text },
static const row_t GAME_ROWS[] = { SETTINGS_TABLE };
#undef SETTING
#define GAME_COUNT ((int)(sizeof GAME_ROWS / sizeof GAME_ROWS[0]))

#define LEVEL(key, field, lo, hi, text) \
    { key, (int)offsetof(level_cfg_t, field), 0, lo, hi, 0, text },
static const row_t LEVEL_ROWS[] = { SETTINGS_LEVEL_TABLE };
#undef LEVEL
#define LEVEL_COUNT ((int)(sizeof LEVEL_ROWS / sizeof LEVEL_ROWS[0]))

static const char *const SECTION_NAMES[] = SETTINGS_SECTIONS;

static int *at(void *base, const row_t *r)
{
    return (int *)((char *)base + r->offset);
}

static int get(const void *base, const row_t *r)
{
    return *(const int *)((const char *)base + r->offset);
}

/* ---- the default level parts, from the rules of the original game ---- */

void settings_level_default(int n, level_cfg_t *l)
{
    int coin_mult = (DEFLVL_COIN_EVERY > 0 && n % DEFLVL_COIN_EVERY == 0) ? 2 : 1;
    int jewel_mult = (DEFLVL_JEWEL_EVERY > 0 && n % DEFLVL_JEWEL_EVERY == 0) ? 2 : 1;
    int rat_mult = (DEFLVL_RAT_EVERY > 0 && n % DEFLVL_RAT_EVERY == 0) ? 2 : 1;
    int empty = (n == DEFLVL_EMPTY_LEVEL);
    int ramp_span = DEFLVL_GROUND_FOG_FULL - 1;
    int ramp_lvl = (n < DEFLVL_GROUND_FOG_FULL ? n : DEFLVL_GROUND_FOG_FULL) - 1;
    int want, tier, t;
    const char *msg;

    memset(l, 0, sizeof *l);
    l->screens = DEFLVL_SCREENS;
    l->time_limit_s = DEFLVL_TIME_S;
    l->gaps = empty ? 0 : DEFLVL_GAPS;
    l->platforms = DEFLVL_PLATFORMS;
    l->towers = DEFLVL_TOWERS;
    l->fog_patches = DEFLVL_FOG_PATCHES;
    l->fog_layer_h = (DEFLVL_FOG_LAYER_EVERY > 0 && n % DEFLVL_FOG_LAYER_EVERY == 0) ? DEFLVL_FOG_LAYER_H : 0;
    l->fog_drifts = (n >= DEFLVL_FOG_DRIFT_START);
    if (ramp_lvl < 0)
        ramp_lvl = 0;
    l->ground_fog_h_min = DEFLVL_GROUND_FOG_START +
        (DEFLVL_GROUND_FOG_MIN - DEFLVL_GROUND_FOG_START) * ramp_lvl / ramp_span;
    l->ground_fog_h_max = DEFLVL_GROUND_FOG_START +
        (DEFLVL_GROUND_FOG_MAX - DEFLVL_GROUND_FOG_START) * ramp_lvl / ramp_span;
    l->coins = DEFLVL_COINS * coin_mult;
    l->jewels = DEFLVL_JEWELS * jewel_mult;

    want = DEFLVL_RATS_START;
    tier = (n - 1) / DEFLVL_RATS_DOUBLE_EVERY;
    for (t = 0; t < tier && want < DEFLVL_RATS_CAP; t++)
        want *= 2;
    if (want > DEFLVL_RATS_CAP)
        want = DEFLVL_RATS_CAP;
    want *= rat_mult;
    l->rats = empty ? 0 : want;
    l->raven_chance = DEFLVL_RAVEN_CHANCE;

    l->speed_pct = 100;
    if (n > DEFLVL_SPEED_RAMP_START) {
        l->speed_pct += (n - DEFLVL_SPEED_RAMP_START) * DEFLVL_SPEED_RAMP_PCT;
        if (l->speed_pct > DEFLVL_SPEED_MAX_PCT)
            l->speed_pct = DEFLVL_SPEED_MAX_PCT;
    }

    if (empty)                    msg = MSG_NOTHING_BAD;
    else if (rat_mult > 1)        msg = MSG_MANY_RAT_RAVENS;
    else if (jewel_mult > 1)      msg = MSG_LOTS_JEWEL;
    else if (coin_mult > 1)       msg = MSG_LOTS_COIN;
    else if (l->fog_layer_h > 0)  msg = MSG_FOG_LEVEL;
    else if (n == 1)              msg = MSG_LEVEL_1;
    else if (n == 2)              msg = MSG_LEVEL_2;
    else                          msg = "";
    snprintf(l->message, sizeof l->message, "%s", msg);
}

void settings_defaults(rr_settings_t *s)
{
    int i;

    for (i = 0; i < GAME_COUNT; i++)
        *at(s, &GAME_ROWS[i]) = GAME_ROWS[i].def;
    for (i = 0; i < SETTINGS_LEVELS; i++)
        settings_level_default(i + 1, &s->levels[i]);
}

const level_cfg_t *settings_level(int level_num)
{
    int i = level_num - 1;

    if (i < 0)
        i = 0;
    if (i >= SETTINGS_LEVELS)
        i = SETTINGS_LEVELS - 1;
    return &cfg.levels[i];
}

/* ---- reading ---- */

static int lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int same_key(const char *a, int alen, const char *b)
{
    int i;

    if ((int)strlen(b) != alen)
        return 0;
    for (i = 0; i < alen; i++)
        if (lower((unsigned char)a[i]) != lower((unsigned char)b[i]))
            return 0;
    return 1;
}

/* Read a whole number (an optional minus, then digits) that fills p up to
 * end exactly; 1 on success */
static int read_number(const char *p, const char *end, int *out)
{
    long v = 0;
    int neg = 0, digits = 0;

    if (p < end && *p == '-') {
        neg = 1;
        p++;
    }
    while (p < end && *p >= '0' && *p <= '9') {
        v = v * 10 + (*p - '0');
        if (v > 100000000L)
            v = 100000000L;               /* far past every range; avoids overflow */
        digits++;
        p++;
    }
    if (!digits || p != end)
        return 0;
    *out = (int)(neg ? -v : v);
    return 1;
}

/* Where the lines being read belong */
#define PART_GAME    (-1)      /* before any [ ] line, or after [game] */
#define PART_IGNORE  (-2)      /* a [ ] line the game does not know */

typedef struct {
    int part;                       /* PART_GAME, PART_IGNORE, or a level index */
    unsigned char seen[SETTINGS_LEVELS];
    unsigned short given[SETTINGS_LEVELS];   /* bit k: level key k was set; bit LEVEL_COUNT: the message */
} parse_t;

/* A value so far outside the row's range that it can only be a mistake */
static int is_wild(const row_t *r, int v)
{
    long span = (long)r->hi - r->lo;

    if (span < 1)
        span = 1;
    span *= SETTINGS_WILD_SPANS;
    return (long)v < (long)r->lo - span || (long)v > (long)r->hi + span;
}

static int find_row(const row_t *rows, int count, const char *k0, int klen)
{
    int i;

    for (i = 0; i < count; i++)
        if (same_key(k0, klen, rows[i].key))
            return i;
    return -1;
}

static void parse_section(parse_t *ps, const char *p, const char *end, settings_report_t *rep)
{
    const char *close = p;
    int n = 0, digits = 0;

    while (close < end && *close != ']')
        close++;
    p++;                                        /* past the [ */
    while (p < close && (*p == ' ' || *p == '\t'))
        p++;
    if (close >= end) {
        rep->bad++;
        ps->part = PART_IGNORE;
        return;
    }
    if (close - p >= 4 && same_key(p, 4, "game")) {
        for (p += 4; p < close && (*p == ' ' || *p == '	'); p++)
            ;
        if (p == close) {
            ps->part = PART_GAME;
            return;
        }
        rep->bad++;
        ps->part = PART_IGNORE;
        return;
    }
    if (close - p >= 5 && same_key(p, 5, "level")) {
        p += 5;
        while (p < close && (*p == ' ' || *p == '\t'))
            p++;
        while (p < close && *p >= '0' && *p <= '9' && n < 100000) {
            n = n * 10 + (*p - '0');
            digits++;
            p++;
        }
        while (p < close && (*p == ' ' || *p == '	'))
            p++;
        if (digits && p == close && n >= 1 && n <= SETTINGS_LEVELS) {
            ps->part = n - 1;
            ps->seen[n - 1] = 1;
            return;
        }
    }
    rep->bad++;
    ps->part = PART_IGNORE;
}

static int is_blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/* One word, key=value, with no spaces. Counts it as bad or unknown if it
 * cannot be used; otherwise stores the value. */
static void apply_word(rr_settings_t *s, parse_t *ps, const char *k0, int klen, const char *v0,
                       const char *v1, settings_report_t *rep)
{
    int i, value;

    if (ps->part == PART_GAME) {
        i = find_row(GAME_ROWS, GAME_COUNT, k0, klen);
        if (i < 0) {
            rep->unknown++;
        } else if (!read_number(v0, v1, &value) || is_wild(&GAME_ROWS[i], value)) {
            rep->bad++;
        } else {
            *at(s, &GAME_ROWS[i]) = value;
        }
        return;
    }
    i = find_row(LEVEL_ROWS, LEVEL_COUNT, k0, klen);
    if (i < 0) {
        rep->unknown++;
    } else if (!read_number(v0, v1, &value) || is_wild(&LEVEL_ROWS[i], value)) {
        rep->bad++;
    } else {
        *at(&s->levels[ps->part], &LEVEL_ROWS[i]) = value;
        ps->given[ps->part] |= (unsigned short)(1u << i);
    }
}

static void parse_line(rr_settings_t *s, parse_t *ps, const char *line, int len, settings_report_t *rep)
{
    const char *end = line + len, *p = line;

    while (p < end && is_blank(*p))
        p++;
    if (p >= end || *p == '#')
        return;
    if (*p == '[') {
        parse_section(ps, p, end, rep);
        return;
    }
    if (ps->part == PART_IGNORE)
        return;

    /* words separated by blanks; a word starting with # ends the line */
    while (p < end) {
        const char *w0, *w1, *eq;

        while (p < end && is_blank(*p))
            p++;
        if (p >= end || *p == '#')
            break;
        w0 = p;
        while (p < end && !is_blank(*p))
            p++;
        w1 = p;
        for (eq = w0; eq < w1 && *eq != '='; eq++)
            ;
        if (eq == w0 || eq >= w1) {            /* no key, or no = */
            rep->bad++;
            continue;
        }
        if (ps->part != PART_GAME && same_key(w0, (int)(eq - w0), "message")) {
            /* the hint takes the rest of the line, spaces and all */
            level_cfg_t *l = &s->levels[ps->part];
            const char *m0 = eq + 1, *m1 = end;
            int n;

            while (m1 > m0 && is_blank(m1[-1]))
                m1--;
            n = (int)(m1 - m0);
            if (n > SETTINGS_LEVEL_MSG)
                n = SETTINGS_LEVEL_MSG;
            memcpy(l->message, m0, (size_t)n);
            l->message[n] = '\0';
            ps->given[ps->part] |= (unsigned short)(1u << LEVEL_COUNT);
            break;
        }
        if (eq + 1 >= w1) {                    /* key= with nothing after it */
            rep->bad++;
            continue;
        }
        apply_word(s, ps, w0, (int)(eq - w0), eq + 1, w1, rep);
    }
}

void settings_parse(rr_settings_t *s, const char *text, int len, settings_report_t *rep)
{
    parse_t ps;
    int start = 0, i, any = 0;

    memset(&ps, 0, sizeof ps);
    ps.part = PART_GAME;
    for (i = 0; i <= len; i++) {
        if (i == len || text[i] == '\n') {
            int n = i - start;

            if (n > SETTINGS_LINE_MAX)
                n = SETTINGS_LINE_MAX;
            parse_line(s, &ps, text + start, n, rep);
            start = i + 1;
        }
    }
    /* What a level part leaves out, and a level with no part at all, is taken
     * from the level before it (level 1 keeps its default). With no level
     * parts in the file every level keeps its own default.                  */
    for (i = 0; i < SETTINGS_LEVELS; i++)
        any |= ps.seen[i];
    if (any) {
        for (i = 1; i < SETTINGS_LEVELS; i++) {
            int k;

            for (k = 0; k < LEVEL_COUNT; k++)
                if (!(ps.given[i] & (1u << k)))
                    *at(&s->levels[i], &LEVEL_ROWS[k]) = get(&s->levels[i - 1], &LEVEL_ROWS[k]);
            if (!(ps.given[i] & (1u << LEVEL_COUNT)))
                memcpy(s->levels[i].message, s->levels[i - 1].message, sizeof s->levels[i].message);
        }
    }
}

/* ---- checking ---- */

static int clamp_rows(void *base, const row_t *rows, int count)
{
    int i, changed = 0;

    for (i = 0; i < count; i++) {
        int *f = at(base, &rows[i]);

        if (*f < rows[i].lo) {
            *f = rows[i].lo;
            changed++;
        } else if (*f > rows[i].hi) {
            *f = rows[i].hi;
            changed++;
        }
    }
    return changed;
}

int settings_check(rr_settings_t *s)
{
    int i, changed = clamp_rows(s, GAME_ROWS, GAME_COUNT);

#define PAIR(a, b) \
    if (s->a > s->b) { int t = s->a; s->a = s->b; s->b = t; changed++; }
    SETTINGS_PAIRS
#undef PAIR
    for (i = 0; i < SETTINGS_LEVELS; i++) {
        level_cfg_t *l = &s->levels[i];

        changed += clamp_rows(l, LEVEL_ROWS, LEVEL_COUNT);
#define PAIR(a, b) \
        if (l->a > l->b) { int t = l->a; l->a = l->b; l->b = t; changed++; }
        SETTINGS_LEVEL_PAIRS
#undef PAIR
    }
    return changed;
}

/* ---- writing ---- */

/* Append text to buf at *pos; 0 if it does not fit */
static int put(char *buf, int cap, int *pos, const char *text)
{
    int n = (int)strlen(text);

    if (*pos + n >= cap)
        return 0;
    memcpy(buf + *pos, text, (size_t)n);
    *pos += n;
    buf[*pos] = '\0';
    return 1;
}

int settings_make_text_mode(const rr_settings_t *s, char *buf, int cap, int compact)
{
    int pos = 0, i, k, sec = -1;
    char line[SETTINGS_LINE_MAX + 80];

    if (cap < 1)
        return -1;
    buf[0] = '\0';
    if (!put(buf, cap, &pos, SETTINGS_HEADER_TEXT) || !put(buf, cap, &pos, "\n[game]\n"))
        return -1;
    for (i = 0; i < GAME_COUNT; i++) {
        const row_t *r = &GAME_ROWS[i];

        if (r->section != sec) {
            sec = r->section;
            snprintf(line, sizeof line, "\n# ---- %s ----\n", SECTION_NAMES[sec]);
            if (!put(buf, cap, &pos, line))
                return -1;
        }
        snprintf(line, sizeof line, "\n# %s (default %d, from %d to %d)\n%s=%d\n",
                 r->text, r->def, r->lo, r->hi, r->key, get(s, r));
        if (!put(buf, cap, &pos, line))
            return -1;
    }

    /* what the keys of a level part mean, once */
    if (!put(buf, cap, &pos, "\n# ---- The levels ----\n#\n"
             "# Each [level N] part has these keys. The counts of gaps, platforms,\n"
             "# towers, fog patches and jewels are for the PicoCalc's screen; a wider\n"
             "# screen gets proportionally more. message is the hint shown at the\n"
             "# start of the level, up to 48 characters, or nothing for none; it\n"
             "# takes the rest of its line, so it goes last.\n#\n"))
        return -1;
    for (k = 0; k < LEVEL_COUNT; k++) {
        snprintf(line, sizeof line, "#   %s: %s (from %d to %d)\n",
                 LEVEL_ROWS[k].key, LEVEL_ROWS[k].text, LEVEL_ROWS[k].lo, LEVEL_ROWS[k].hi);
        if (!put(buf, cap, &pos, line))
            return -1;
    }
    for (i = 0; i < SETTINGS_LEVELS; i++) {
        const level_cfg_t *l = &s->levels[i];
        int wrote = 0, on_line = 0, msg_changed;

        /* in compact mode a level lists only what differs from the level before it, and
         * a level that differs in nothing is left out; level 1 is always written in full */
        msg_changed = i == 0 || !compact || strcmp(l->message, s->levels[i - 1].message) != 0;
        if (compact && i > 0) {
            int any = msg_changed;

            for (k = 0; k < LEVEL_COUNT; k++)
                any |= get(l, &LEVEL_ROWS[k]) != get(&s->levels[i - 1], &LEVEL_ROWS[k]);
            if (!any)
                continue;
        }
        snprintf(line, sizeof line, "\n[level %d]\n", i + 1);
        if (!put(buf, cap, &pos, line))
            return -1;
        for (k = 0; k < LEVEL_COUNT; k++) {
            if (compact && i > 0 && get(l, &LEVEL_ROWS[k]) == get(&s->levels[i - 1], &LEVEL_ROWS[k]))
                continue;
            /* a few settings to a line, separated by a space */
            snprintf(line, sizeof line, "%s%s=%d", on_line ? " " : "", LEVEL_ROWS[k].key, get(l, &LEVEL_ROWS[k]));
            if (!put(buf, cap, &pos, line))
                return -1;
            wrote = 1;
            if (++on_line == SETTINGS_PER_LINE) {
                if (!put(buf, cap, &pos, "\n"))
                    return -1;
                on_line = 0;
            }
        }
        if (on_line && !put(buf, cap, &pos, "\n"))
            return -1;
        if (msg_changed) {
            snprintf(line, sizeof line, "message=%s\n", l->message);
            if (!put(buf, cap, &pos, line))
                return -1;
            wrote = 1;
        }
        (void)wrote;
    }
    return pos;
}

int settings_make_text(const rr_settings_t *s, char *buf, int cap)
{
    return settings_make_text_mode(s, buf, cap, SETTINGS_DEFAULT_FILE_COMPACT);
}

/* How many values of a differ from the defaults */
static int count_differences(const rr_settings_t *a)
{
    level_cfg_t def;
    int i, k, n = 0;

    for (i = 0; i < GAME_COUNT; i++)
        n += get(a, &GAME_ROWS[i]) != GAME_ROWS[i].def;
    for (i = 0; i < SETTINGS_LEVELS; i++) {
        settings_level_default(i + 1, &def);
        for (k = 0; k < LEVEL_COUNT; k++)
            n += get(&a->levels[i], &LEVEL_ROWS[k]) != get(&def, &LEVEL_ROWS[k]);
        n += strcmp(a->levels[i].message, def.message) != 0;
    }
    return n;
}

void settings_load(settings_report_t *rep, char *msg, int msg_cap)
{
    memset(rep, 0, sizeof *rep);
    settings_defaults(&cfg);
    rep->no_storage = 1;                        /* no file system: the built-in settings are used */
    rep->changed = count_differences(&cfg);

    if (msg_cap > 0) {
        int problems;

        rep->problems = problems = rep->adjusted + rep->unknown + rep->bad;

        if (rep->file_found && problems)
            snprintf(msg, (size_t)msg_cap, SETTINGS_MSG_PROBLEMS, SETTINGS_FILE_NAME);
        else if (rep->file_found)
            snprintf(msg, (size_t)msg_cap, SETTINGS_MSG_READ, SETTINGS_FILE_NAME, rep->changed);
        else if (rep->file_written)
            snprintf(msg, (size_t)msg_cap, SETTINGS_MSG_WRITTEN, SETTINGS_FILE_NAME);
        else if (rep->no_storage)
            snprintf(msg, (size_t)msg_cap, "%s", SETTINGS_MSG_NO_CARD);
        else
            snprintf(msg, (size_t)msg_cap, "%s", SETTINGS_MSG_NO_STORAGE);
    }
}
