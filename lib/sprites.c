/* sprites.c: holds the picture data (sprite_data.h) in one place.
 * Author: Thomas Dzubin.
 *
 * sprite_data.h contains the pictures themselves, written as rows of text.
 * It is included here, in exactly one .c file, so each picture exists once in
 * the program; sprites.h lets every other file refer to them by name.
 */
#include "gfx.h"
#include "sprites.h"
#include "sprite_data.h"
