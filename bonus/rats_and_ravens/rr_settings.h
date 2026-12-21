/*
 *  Rats and Ravens: the settings structures and their functions
 *  The tables are in rats_and_ravens_settings.h. This part is portable ISO C;
 *  this target keeps no file, so only the defaults are used.
 *  Author: Thomas Dzubin.
 */
#ifndef RR_SETTINGS_H
#define RR_SETTINGS_H

#include "rats_and_ravens_settings.h"

/* The numbers of one level (a [level N] part of the file) */
#define LEVEL(key, field, lo, hi, text)   int field;
typedef struct {
    SETTINGS_LEVEL_TABLE
    char message[SETTINGS_LEVEL_MSG + 1];    /* the level's hint, "" for none */
} level_cfg_t;
#undef LEVEL

/* Everything in the file */
#define SETTING(sec, key, field, def, lo, hi, text)   int field;
typedef struct {
    SETTINGS_TABLE                            /* the [game] part */
    level_cfg_t levels[SETTINGS_LEVELS];      /* level 1 is levels[0] */
} rr_settings_t;
#undef SETTING

/* The settings in use. Set to the defaults until settings_load(). */
extern rr_settings_t cfg;

/* The part of the settings that applies to a level (1 or more); levels past
 * the last part use the last one.                                          */
const level_cfg_t *settings_level(int level_num);

/* What a load found, for the splash screen and for tests */
typedef struct {
    int  file_found;     /* 1 if the file existed */
    int  file_written;   /* 1 if a default file was written */
    int  no_storage;     /* 1 if there is no usable SD card (nothing was read or written) */
    int  changed;        /* values that differ from the default */
    int  adjusted;       /* values moved into their range or made consistent */
    int  unknown;        /* lines with a key the game does not know, or in the wrong part */
    int  bad;            /* lines that could not be read, or a file too long to read all of */
    int  problems;       /* adjusted + unknown + bad: the splash screen warns if not 0 */
} settings_report_t;

/* Put every setting back to its default */
void settings_defaults(rr_settings_t *s);

/* The default numbers of level n (1 to SETTINGS_LEVELS), worked out from the
 * rules of the original game (see the DEFLVL_ values).                     */
void settings_level_default(int n, level_cfg_t *out);

/* Read text (a settings file) into s, which should hold the defaults first.
 * Counts what it found in rep. Never fails: what cannot be used is skipped
 * and counted. A setting a level part leaves out, and a level with no part of
 * its own, are taken from the level before it.                             */
void settings_parse(rr_settings_t *s, const char *text, int len, settings_report_t *rep);

/* Move values into their ranges and make pairs consistent (a minimum above
 * its maximum, for example). Returns how many were changed.                */
int settings_check(rr_settings_t *s);

/* Write the file text for s into buf; returns its length, or -1 if cap is
 * too small.                                                               */
int settings_make_text(const rr_settings_t *s, char *buf, int cap);

/* The same, but with compact 1 each level lists only the settings that differ from the
 * level before it, and a level with no difference is left out (level 1 is always whole).  */
int settings_make_text_mode(const rr_settings_t *s, char *buf, int cap, int compact);

/* The whole start-up step: defaults, then the file (written with the
 * defaults first if it does not exist). Fills in cfg and rep, and puts a
 * short message in msg for the screen.                                     */
void settings_load(settings_report_t *rep, char *msg, int msg_cap);

#endif
