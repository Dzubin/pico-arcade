/* scale.h: stretching the picture to a bigger screen (portable ISO C). The
 * games always draw SCREEN_W by SCREEN_H pixels; a platform whose screen is
 * larger uses this when it shows the picture.
 * Author: Thomas Dzubin.
 *
 * A platform sends the picture one screen row at a time: for each row of the
 * big screen it asks scale_source_row() which small row to use, then
 * scale_row() to stretch that row sideways.
 */
#ifndef SCALE_H
#define SCALE_H

/* Fills dst_w pixels of dst from the src_w pixels of src, nearest pixel */
void scale_row(const unsigned short *src, int src_w, unsigned short *dst,
               int dst_w);

/* Which of src_h source rows belongs on destination row y of dst_h */
int scale_source_row(int y, int src_h, int dst_h);

#endif
