/* sprites.h: the pictures defined in sprite_data.h.
 * Author: Thomas Dzubin.
 *
 * Each line says that a picture of this name exists somewhere else (in
 * sprites.c, through sprite_data.h). A game draws one with, for example,
 * gfx_sprite(&spr_star, x, y, 2, 0): the & passes the picture's address.
 */
#ifndef SPRITES_H
#define SPRITES_H

#include "gfx.h"

extern const Sprite spr_boy_a;      /* the running figures, two frames each */
extern const Sprite spr_boy_b;
extern const Sprite spr_girl_a;
extern const Sprite spr_girl_b;
extern const Sprite spr_star;
extern const Sprite spr_heart;
extern const Sprite spr_mole;
extern const Sprite spr_mole_hit;
extern const Sprite spr_rock;
extern const Sprite spr_cone;
extern const Sprite spr_apple;
extern const Sprite spr_bug;
extern const Sprite spr_rocket;
extern const Sprite spr_flag;
extern const Sprite spr_basket;

#endif
