/* player_consts.h: the names that can be chosen on the title screen. This is
 * the only file that names the people the games are for: change the list here
 * before passing the code on, and nothing else has to change.
 * Author: Thomas Dzubin.
 */
#ifndef PLAYER_CONSTS_H
#define PLAYER_CONSTS_H

/* The names, in the order Left and Right step through them; the first one is
 * chosen at power on. List at least one. Use capital letters A to Z, at most
 * PLAYER_MAX_LEN of them: small letters are shown as capitals, other
 * characters are left out and a longer name is cut short. The number says
 * which running figure goes with the name: 1 for the girl, 0 for the boy. */
#define PLAYER_LIST { \
    { "THOMAS", 0 } \
}

#endif
