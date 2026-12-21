/* scores.h: the three best scores of each game, with the names of whoever
 * made them, kept through power off. Portable ISO C on top of store.h.
 * Author: Thomas Dzubin.
 */
#ifndef SCORES_H
#define SCORES_H

#include "scores_consts.h"

/* One line of a top list. An empty line has a score of 0 and no name. */
typedef struct {
    int score;
    char name[SCORE_NAME_BYTES];
} ScoreEntry;

/* Read the saved scores. Call once at start up; with nothing saved, or
 * nothing readable, every list is empty. */
void scores_load(void);

/* The top list of the game with this menu name: SCORES_TOP entries, best
 * first. Never null; a game with no scores yet gives empty lines. */
const ScoreEntry *scores_top(const char *game);

/* Offers a score made by player. If it beats or equals any of the three it
 * is entered in its place (an equal score goes above the older one, so the
 * newest name shows first), the list is saved and the rank 1 to SCORES_TOP
 * is returned. Otherwise, and for a score of 0 or less, nothing changes and
 * 0 is returned. */
int scores_add(const char *game, int score, const char *player);

/* Empty every list and save the empty tables */
void scores_clear(void);

#endif
