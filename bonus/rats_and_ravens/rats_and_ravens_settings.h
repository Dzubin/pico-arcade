/*
 *  Rats and Ravens: the settings file
 *  ==================================
 *  Everything a player may edit to make the game easier or harder lives in
 *  one text file, RATSRAVN.CFG. This header is the table of it: the keys, the
 *  fields they fill, their ranges and the notes written into the default
 *  file. The structures, the default file and the parser in rr_settings.c are
 *  all made from these tables. Author: Thomas Dzubin.
 *
 *  The file has a [game] part (sizes, speeds, scoring, timers: the same for
 *  every level) and one [level N] part for each level, with the numbers of
 *  everything in that level. A setting a level part leaves out, and a level
 *  with no part of its own, is taken from the level before it; the last level
 *  part (level 99 when the game writes the file) is used for every level
 *  after it.
 *
 *  Units: pixels are for a 320 pixel wide screen (the game scales them to the
 *  real screen). The counts of gaps, platforms, towers, fog patches and
 *  jewels are for the PicoCalc's 320 pixel screen; a wider screen gets
 *  proportionally more, as it always has. Times are in seconds or
 *  milliseconds as the key says. A speed is in sixteenths of a pixel per
 *  tick, so 16 is one pixel per tick (about 60 pixels a second).
 *
 *  Three limits keep every level beatable whatever the file says: towers
 *  are never taller than a double jump clears, platforms never higher than a
 *  double jump reaches, and gaps never wider than a running jump clears.
 *  A value a little outside its range is moved to the nearest end of the range;
 *  a wildly wrong one is thrown away (see SETTINGS_WILD_SPANS). Either way the
 *  game warns on the splash screen.
 */
#ifndef RATS_AND_RAVENS_SETTINGS_H
#define RATS_AND_RAVENS_SETTINGS_H

#include "rr_input_text.h"     /* the wording that names keys, including level 1's hint */

#define SETTINGS_FILE_NAME   "RATSRAVN.CFG"
#define SETTINGS_FOLDER      "RATSRAVN"       /* SD card folder holding the file (PicoCalc); the desktop build uses the current folder */
#define SETTINGS_FILE_MAX    49152            /* largest file read, bytes (the default file is about 36000) */
#define SETTINGS_LINE_MAX    160              /* longest line looked at */
#define SETTINGS_MSG_MAX     64               /* the one-line load result */
#define STORAGE_PATH_MAX     32               /* folder, slash, file name */
#define STORAGE_RETRIES      3                /* tries at a read or write; SD cards fail now and then */

/* A number only a little outside a setting's range is moved to the nearest end of
 * it. A number further out than this many times the width of the range, beyond
 * either end, is taken as a mistake: it is thrown away and the setting keeps
 * its default. (Coins run from 0 to 60, so 70 becomes 60 but 1000 is thrown away.) */
#define SETTINGS_WILD_SPANS  1

#define SETTINGS_LEVELS      99               /* the most level parts; the last one serves every later level */
/* 1: the default file lists, for each level, only what differs from the level before it
 * (about 12000 bytes); 0: every level in full (about 31000 bytes) */
#define SETTINGS_DEFAULT_FILE_COMPACT  0
#define SETTINGS_PER_LINE    5                /* settings to a line in each [level N] part of the default file */
#define SETTINGS_LEVEL_MSG   48               /* longest level message, characters */

/* One line for the splash screen after the start-up load */
#define SETTINGS_MSG_READ        "%s READ, %d CHANGED"
#define SETTINGS_MSG_PROBLEMS    "WARNING: PROBLEM IN %s"
#define SETTINGS_MSG_WRITTEN     "%s WRITTEN WITH DEFAULTS"
#define SETTINGS_MSG_NO_STORAGE  "NO SETTINGS FILE, USING DEFAULTS"   /* the file could not be written */
#define SETTINGS_MSG_NO_CARD     "NO SD CARD, USING DEFAULTS"

/* The level hints of the default file (what the status line shows at the
 * start of a level). Where several apply, the first in this order is used.  */
#define MSG_NOTHING_BAD       "NOTHING BAD ON THIS LEVEL"
#define MSG_MANY_RAT_RAVENS   "MANY RATS AND RAVENS"
#define MSG_LOTS_JEWEL        "LOTS OF JEWELS"
#define MSG_LOTS_COIN         "LOTS TO COLLECT"
#define MSG_FOG_LEVEL         "THE FOG IS THICK"
#define MSG_LEVEL_1           INPUT_HINT_LEVEL1
#define MSG_LEVEL_2           "WATCH FOR RATS AND RAVENS"

/* ---- How the default level parts are worked out (used only to write the
 * default file; the game itself reads the file, not these) ---- */
#define DEFLVL_SCREENS            10     /* a level is this many screens wide */
#define DEFLVL_TIME_S             120
#define DEFLVL_GAPS               3
#define DEFLVL_PLATFORMS          5
#define DEFLVL_TOWERS             6
#define DEFLVL_FOG_PATCHES        5
#define DEFLVL_FOG_LAYER_EVERY    4      /* every this many levels, a fog layer over the whole level ... */
#define DEFLVL_FOG_LAYER_H        88     /* ... this tall */
#define DEFLVL_FOG_DRIFT_START    10     /* from this level, fog patches drift */
#define DEFLVL_GROUND_FOG_START   16     /* ground fog height on level 1 ... */
#define DEFLVL_GROUND_FOG_MIN     48     /* ... growing to this range ... */
#define DEFLVL_GROUND_FOG_MAX     88
#define DEFLVL_GROUND_FOG_FULL    8      /* ... by this level */
#define DEFLVL_COINS              30
#define DEFLVL_JEWELS             3
#define DEFLVL_RATS_START         6      /* rats and ravens on levels 1 and 2 ... */
#define DEFLVL_RATS_DOUBLE_EVERY  2      /* ... doubling every this many levels ... */
#define DEFLVL_RATS_CAP           40     /* ... up to this many */
#define DEFLVL_RAVEN_CHANCE       25
#define DEFLVL_SPEED_RAMP_START   20     /* above this level they get faster ... */
#define DEFLVL_SPEED_RAMP_PCT     5      /* ... this many percent per level ... */
#define DEFLVL_SPEED_MAX_PCT      200    /* ... up to this */
#define DEFLVL_COIN_EVERY         7      /* every this many levels, twice the coins */
#define DEFLVL_JEWEL_EVERY        9      /* ... twice the jewels */
#define DEFLVL_RAT_EVERY          13     /* ... twice the rats and ravens */
#define DEFLVL_EMPTY_LEVEL        10     /* no gaps, rats or ravens on this one */

#define SETTINGS_HEADER_TEXT \
    "# Rats and Ravens: settings\n" \
    "#\n" \
    "# A setting is written  key=value  with no spaces. Several settings may\n" \
    "# share a line, separated by spaces or tabs. Lines that start with #\n" \
    "# are notes, and so is anything after a # that starts a word. Change a\n" \
    "# number, save the file, and start the game again. Delete this file to\n" \
    "# get the default one back. Keys may be in upper or lower case. A line or\n" \
    "# a word the game cannot read is skipped. A value a little outside the\n" \
    "# range the game accepts is moved to the nearest end of that range, and\n" \
    "# a number far outside the range is ignored.\n" \
    "#\n" \
    "# The [game] part holds what is the same for every level. After it comes\n" \
    "# one [level N] part for each level. A setting that a level part leaves\n" \
    "# out, or a level with no part at all, is taken from the level before\n" \
    "# it, so a change to one level carries on to the later ones that do not\n" \
    "# set it. The last part serves every level after it. Pixels are for a\n" \
    "# 320 pixel wide screen. Speeds are in\n" \
    "# sixteenths of a pixel per tick. Towers, platforms and gaps have upper\n" \
    "# limits so that every level can still be finished without a power-up.\n"

/* Section titles of the [game] part, in the order of the table below */
#define SETTINGS_SECTIONS { \
    "The level", "Gaps", "Platforms", "Towers", "Fog", "Score", \
    "Rats and ravens", "Timers" }

/* SETTING(section, key, field, default, min, max, comment)
 * `section` is the index into SETTINGS_SECTIONS.                            */
#define SETTINGS_TABLE \
    SETTING(0, "safe_margin",              safe_margin,            200, 100,  400,   "no gaps or obstacles this close to either end of the level, pixels") \
    SETTING(1, "gap_width_min",            gap_w_min,               70,  20,  130,   "narrowest gap, pixels") \
    SETTING(1, "gap_width_max",            gap_w_max,              110,  20,  130,   "widest gap, pixels (130 is the most a running jump clears)") \
    SETTING(1, "gap_spacing_min",          gap_spacing_min,         80,  20,  400,   "least solid ground between two gaps, pixels") \
    SETTING(2, "platform_width_min",       platform_w_min,          72,  16,  300,   "narrowest platform, pixels") \
    SETTING(2, "platform_width_max",       platform_w_max,         112,  16,  300,   "widest platform, pixels") \
    SETTING(2, "platform_above_min",       platform_above_min,      90,  40,  130,   "lowest platform top, pixels above the ground") \
    SETTING(2, "platform_above_max",       platform_above_max,     130,  40,  130,   "highest platform top, pixels above the ground (130 is a double jump)") \
    SETTING(3, "tower_width_min",          tower_w_min,             32,  16,  200,   "narrowest tower, pixels") \
    SETTING(3, "tower_width_max",          tower_w_max,             48,  16,  200,   "widest tower, pixels") \
    SETTING(3, "tower_height_min",         tower_h_min,             72,  16,  120,   "shortest tower, pixels") \
    SETTING(3, "tower_height_max",         tower_h_max,            120,  16,  120,   "tallest tower, pixels (120 is the most a double jump clears)") \
    SETTING(4, "fog_width_min",            foggy_w_min,             40,  16,  400,   "narrowest patch of fog, pixels") \
    SETTING(4, "fog_width_max",            foggy_w_max,             72,  16,  400,   "widest patch of fog, pixels") \
    SETTING(4, "fog_float_height_min",     foggy_float_h_min,       40,   8,  120,   "least height of a floating fog patch, pixels") \
    SETTING(4, "fog_float_height_max",     foggy_float_h_max,       72,   8,  120,   "greatest height of a floating fog patch, pixels") \
    SETTING(4, "fog_float_above_min",      foggy_float_above_min,   60,  20,  250,   "lowest floating fog top, pixels above the ground") \
    SETTING(4, "fog_float_above_max",      foggy_float_above_max,  180,  20,  250,   "highest floating fog top, pixels above the ground") \
    SETTING(4, "fog_sink_delay_ms",        fog_sink_delay_ms,     3000, 500,60000,   "standing still this long in fog starts a slow sink, milliseconds") \
    SETTING(5, "coin_value",               coin_value,              20,   0, 1000,   "points for a gold coin") \
    SETTING(5, "stomp_value",              stomp_value,             25,   0, 1000,   "points for stomping a rat or a raven") \
    SETTING(5, "time_bonus_per_second",    time_bonus_per_second,    3,   0, 1000,   "win screen: points for each second left") \
    SETTING(5, "missed_coin_penalty",      missed_coin_penalty,      5,   0, 1000,   "win screen: points taken off for each coin left behind") \
    SETTING(6, "rat_speed",                rat_speed,               16,   4,   64,   "speed of a rat on the ground; 16 is one pixel per tick") \
    SETTING(6, "raven_speed_pct",          raven_speed_pct,        200,  50,  400,   "speed of a flying raven, percent of the rat speed") \
    SETTING(6, "rat_spawn_distance",       rat_spawn_dist,         180,   0,  600,   "none start closer than this to the player, pixels") \
    SETTING(7, "powerup_ms",               powerup_ms,            7500,1000,60000,   "how long a jewel's jump boost lasts, milliseconds") \
    SETTING(7, "sick_cure_ms",             sick_cure_ms,         30000,1000,600000,  "how long before sickness wears off, milliseconds")

/* LEVEL(key, field, min, max, comment): the numbers in each [level N] part.
 * The default of each is worked out from the DEFLVL_ values above.          */
#define SETTINGS_LEVEL_TABLE \
    LEVEL("screens",               screens,        2,   10,  "how many screens wide the level is") \
    LEVEL("time_limit_seconds",    time_limit_s,  10, 3600,  "time allowed; running out is a death") \
    LEVEL("gaps",                  gaps,           0,    8,  "gaps in the ground") \
    LEVEL("platforms",             platforms,      0,   20,  "floating platforms") \
    LEVEL("towers",                towers,         1,   20,  "towers (at least 1)") \
    LEVEL("fog_patches",           fog_patches,    0,   10,  "patches of fog") \
    LEVEL("fog_layer_height",      fog_layer_h,    0,  120,  "height of a fog layer over the whole level, pixels; 0 for none") \
    LEVEL("fog_drifts",            fog_drifts,     0,    1,  "1 if the fog patches drift sideways") \
    LEVEL("ground_fog_height_min", ground_fog_h_min, 8, 120, "least height of fog standing on the ground, pixels") \
    LEVEL("ground_fog_height_max", ground_fog_h_max, 8, 120, "greatest height of fog standing on the ground, pixels") \
    LEVEL("coins",                 coins,          0,   60,  "gold coins") \
    LEVEL("jewels",                jewels,         0,   12,  "jewels") \
    LEVEL("rats_and_ravens",       rats,           0,   96,  "rats and ravens in all") \
    LEVEL("raven_chance_pct",      raven_chance,   0,  100,  "chance, percent, that one of them is a flying raven (at least one is)") \
    LEVEL("speed_pct",             speed_pct,     25,  400,  "rat and raven speed, percent of normal")

/* Pairs where the first must not be above the second; if it is, the two
 * are swapped. PAIR(smaller field, larger field).                           */
#define SETTINGS_PAIRS \
    PAIR(gap_w_min,         gap_w_max) \
    PAIR(platform_w_min,    platform_w_max) \
    PAIR(platform_above_min, platform_above_max) \
    PAIR(tower_w_min,       tower_w_max) \
    PAIR(tower_h_min,       tower_h_max) \
    PAIR(foggy_w_min,       foggy_w_max) \
    PAIR(foggy_float_h_min, foggy_float_h_max) \
    PAIR(foggy_float_above_min, foggy_float_above_max)

#define SETTINGS_LEVEL_PAIRS \
    PAIR(ground_fog_h_min, ground_fog_h_max)

#endif
