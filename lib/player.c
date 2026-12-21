/* player.c: the chosen name, its letters and its running figure.
 * Author: Thomas Dzubin.
 *
 * The games can use the player's name (spelling it, catching its letters and
 * so on). This file keeps the list of names, which one is chosen, and hands
 * out the name in a form every game can rely on: capital letters A to Z only
 * and not too long. The names themselves are in player_consts.h.
 */
#include <string.h>

#include "player.h"
#include "player_consts.h"
#include "sprites.h"

/* One entry of the list: the name and which running figure goes with it */
typedef struct {
    const char *name;
    int girl;                   /* 1 for the girl figure, 0 for the boy */
} Player;

/* The names to choose from and which one is chosen. PLAYER_LIST expands to
 * the braces and entries written in player_consts.h. Leaving the array size
 * empty lets the compiler count the entries. */
static const Player players[] = PLAYER_LIST;
static int current;             /* index of the chosen entry */

/* The chosen name with anything the games cannot use taken out, and which
 * entry of the list it was made from */
static char tidy[PLAYER_MAX_LEN + 1];
static int tidy_of = -1;

/* Copy a name from the list, turning small letters into capitals, dropping
 * anything that is not a letter and stopping at PLAYER_MAX_LEN. Bricks has
 * patterns for A to Z only, and several tables are sized to the longest name */
static void tidy_name(const char *s)
{
    int n = 0;                  /* letters kept so far */
    char c;

    /* One letter at a time until the listed name ends or the copy is full */
    for (; *s && n < PLAYER_MAX_LEN; s++) {
        c = *s;
        /* A small letter is 32 above its capital, so subtract 'a' and add
         * 'A' to convert it */
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        /* Keep letters only */
        if (c >= 'A' && c <= 'Z') {
            tidy[n++] = c;
        }
    }
    tidy[n] = 0;                /* a text string ends with a zero byte */
    /* Nothing usable at all: the games still need a name */
    if (n == 0) {
        strcpy(tidy, PLAYER_FALLBACK);
    }
}

/* Move to the next name (dir 1) or the one before (dir -1), going round at
 * either end of the list.
 * Adding n before the remainder keeps the result positive when dir is -1 */
void player_step(int dir)
{
    int n = (int)(sizeof(players) / sizeof(players[0]));    /* list length */

    current = (current + n + dir) % n;
}

/* The chosen name, tidied */
const char *player_name(void)
{
    /* Made again only when another entry has been chosen */
    if (tidy_of != current) {
        tidy_name(players[current].name);
        tidy_of = current;
    }
    return tidy;
}

/* How many letters the name has */
int player_length(void)
{
    return (int)strlen(player_name());
}

/* Letter i of the name; past the end it starts over, so a game can ask for
 * "the next letter" without checking where the name finishes */
char player_letter(int i)
{
    return player_name()[i % player_length()];
}

/* List each letter of the name once, for games that must not repeat them */
int player_letters(char *out)
{
    const char *s;
    int n = 0;                  /* letters listed so far */
    int i;

    /* For each letter, look for it among those already listed */
    for (s = player_name(); *s; s++) {
        /* (the empty loop body is on purpose: the loop only searches, and
         * stops at the matching letter or at the end of the list) */
        for (i = 0; i < n && out[i] != *s; i++) {
        }
        /* Reaching the end of the list means this one is new */
        if (i == n) {
            out[n++] = *s;
        }
    }
    out[n] = 0;
    return n;
}

/* Copy a line of text, putting the chosen name wherever the mark is */
const char *player_text(char *out, const char *s)
{
    const char *name;
    int n = 0;                  /* characters written to out so far */

    /* Stop early if the line would not fit */
    for (; *s && n < PLAYER_TEXT_MAX - 1; s++) {
        /* The mark itself is not copied, the name goes in instead */
        if (*s == PLAYER_MARK) {
            /* Copy the name's letters, again stopping if out is full */
            for (name = player_name();
                 *name && n < PLAYER_TEXT_MAX - 1; name++) {
                out[n++] = *name;
            }
        } else {
            out[n++] = *s;
        }
    }
    out[n] = 0;
    return out;
}

/* The running figure for this name; frame 0 and 1 alternate to look like
 * running */
const Sprite *player_sprite(int frame)
{
    /* Girl or boy, as the name list says */
    if (players[current].girl) {
        return frame ? &spr_girl_b : &spr_girl_a;
    }
    return frame ? &spr_boy_b : &spr_boy_a;
}
