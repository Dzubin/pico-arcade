/* scale.c: nearest pixel stretching of the picture.
 * Author: Thomas Dzubin.
 *
 * The PicoCalc screen is 320 by 320 but the games draw 240 by 240. Nearest
 * pixel stretching means every pixel of the bigger picture simply copies the
 * closest pixel of the smaller one: no blending, so edges stay sharp. Some
 * source pixels get used twice, which is what makes the picture bigger.
 */
#include "scale.h"

/* Stretch one row of pixels from src_w wide to dst_w wide */
void scale_row(const unsigned short *src, int src_w, unsigned short *dst,
               int dst_w)
{
    int x;
    int sx = 0;                 /* which source pixel is being copied */
    int err = 0;                /* how much of that pixel has been used up */

    /* step through the source without a division for every pixel: err gains
     * src_w for every destination pixel, and each time it reaches dst_w the
     * source moves on one pixel. Over the whole row that is src_w moves for
     * dst_w pixels, exactly the ratio needed. */
    for (x = 0; x < dst_w; x++) {
        dst[x] = src[sx];
        err += src_w;
        /* Move on to the next source pixel once enough has been used up */
        while (err >= dst_w) {
            err -= dst_w;
            sx++;
        }
    }
}

/* The same idea for rows: row y of the big picture copies this row of the
 * small one. The cast to long stops the multiplication overflowing. */
int scale_source_row(int y, int src_h, int dst_h)
{
    return (int)((long)y * src_h / dst_h);
}
