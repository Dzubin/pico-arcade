/* palette_data.h: the characters a sprite row may use, and their colours.
 * A dot or a space is see-through. Included by gfx.c only.
 * Author: Thomas Dzubin.
 */
#ifndef PALETTE_DATA_H
#define PALETTE_DATA_H

/* One letter and the colour it stands for in a sprite picture */
typedef struct {
    char key;                   /* the letter used in the picture rows */
    unsigned short colour;      /* the 16 bit colour it paints */
} PaletteEntry;

/* Letters are easy to remember: K black, W white, R red, O orange, Y yellow,
 * L lime, G green, C cyan, B blue, D dark blue, N brown, S skin (peach),
 * P pink, M magenta, U purple. */
static const PaletteEntry sprite_palette[] = {
    { 'K', COL_BLACK },
    { 'W', COL_WHITE },
    { 'R', COL_RED },
    { 'O', COL_ORANGE },
    { 'Y', COL_YELLOW },
    { 'L', COL_LIME },
    { 'G', COL_GREEN },
    { 'C', COL_CYAN },
    { 'B', COL_BLUE },
    { 'D', RGB565(20, 40, 160) },
    { 'N', COL_BROWN },
    { 'S', COL_PEACH },
    { 'P', COL_PINK },
    { 'M', COL_MAGENTA },
    { 'U', COL_PURPLE }
};

/* How many entries the table has (the size of the table divided by the size
 * of one entry) */
#define SPRITE_PALETTE_SIZE ((int)(sizeof(sprite_palette) / \
                                   sizeof(sprite_palette[0])))

#endif
