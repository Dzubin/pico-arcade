/* sprite_data.h: the pictures, drawn as rows of text (see palette_data.h
 * for the letters). Included by sprites.c only.
 * Author: Thomas Dzubin.
 */
#ifndef SPRITE_DATA_H
#define SPRITE_DATA_H

/* Each picture is an array of text rows. One character is one pixel: a dot
 * is see-through and a letter is a colour from palette_data.h (R is red,
 * Y yellow and so on). Drawing a sprite just walks over these characters.
 * The two frames of the runners differ only in the legs, so flipping between
 * them looks like running.
 *
 * The running boy, brown hair and a blue shirt: two frames */
static const char *const rows_boy_a[] = {
    "................",
    "....NNNNNNNN....",
    "...NNNNNNNNNN...",
    "...NSSSSSSSSN...",
    "...SSKSSSSKSS...",
    "...SSKSSSSKSS...",
    "...SSSSSSSSSS...",
    "...SSSKKKKSSS...",
    "....SSSSSSSS....",
    "..SBBBBBBBBBBS..",
    "..SBBBYYYYBBBS..",
    "...BBBBBBBBBB...",
    "....DDDDDDDD....",
    "....DDD..DDD....",
    "....DDD..DDD....",
    "...KKKK..KKKK..."
};

static const char *const rows_boy_b[] = {
    "................",
    "....NNNNNNNN....",
    "...NNNNNNNNNN...",
    "...NSSSSSSSSN...",
    "...SSKSSSSKSS...",
    "...SSKSSSSKSS...",
    "...SSSSSSSSSS...",
    "...SSSKKKKSSS...",
    "....SSSSSSSS....",
    "..SBBBBBBBBBBS..",
    "..SBBBYYYYBBBS..",
    "...BBBBBBBBBB...",
    "....DDDDDDDD....",
    "...DDD....DDD...",
    "..DDD......DDD..",
    ".KKKK......KKKK."
};

/* The running girl, long brown hair and a pink dress: two frames */
static const char *const rows_girl_a[] = {
    "................",
    "....NNNNNNNN....",
    "..NNNNNNNNNNNN..",
    "..NNSSSSSSSSNN..",
    "..NSSKSSSSKSSN..",
    "..NSSKSSSSKSSN..",
    "..NSSSSSSSSSSN..",
    "..NSSSKKKKSSSN..",
    "..NN.SSSSSS.NN..",
    "..SMMMMMMMMMMS..",
    "..SMMMYYYYMMMS..",
    "...MMMMMMMMMM...",
    "..MMMMMMMMMMMM..",
    "....SSS..SSS....",
    "....SSS..SSS....",
    "...KKKK..KKKK..."
};

static const char *const rows_girl_b[] = {
    "................",
    "....NNNNNNNN....",
    "..NNNNNNNNNNNN..",
    "..NNSSSSSSSSNN..",
    "..NSSKSSSSKSSN..",
    "..NSSKSSSSKSSN..",
    "..NSSSSSSSSSSN..",
    "..NSSSKKKKSSSN..",
    "..NN.SSSSSS.NN..",
    "..SMMMMMMMMMMS..",
    "..SMMMYYYYMMMS..",
    "...MMMMMMMMMM...",
    "..MMMMMMMMMMMM..",
    "...SSS....SSS...",
    "..SSS......SSS..",
    ".KKKK......KKKK."
};

static const char *const rows_star[] = {
    ".....YY.....",
    ".....YY.....",
    "....YYYY....",
    "YYYYYYYYYYYY",
    ".YYYYYYYYYY.",
    "..YYYYYYYY..",
    "...YYYYYY...",
    "..YYYYYYYY..",
    "..YYYYYYYY..",
    ".YYYY..YYYY.",
    ".YYY....YYY.",
    "YY........YY"
};

static const char *const rows_heart[] = {
    ".RRR...RRR.",
    "RRRRR.RRRRR",
    "RRRRRRRRRRR",
    "RRRRRRRRRRR",
    ".RRRRRRRRR.",
    "..RRRRRRR..",
    "...RRRRR...",
    "....RRR....",
    ".....R....."
};

static const char *const rows_mole[] = {
    ".....NNNNNN.....",
    "...NNNNNNNNNN...",
    "..NNNNNNNNNNNN..",
    "..NNWKNNNNKWNN..",
    "..NNNNNNNNNNNN..",
    "..NNNNNPPNNNNN..",
    "..NNNNPPPPNNNN..",
    "..NNNWWWWWWNNN..",
    "..NNNNNNNNNNNN..",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN."
};

static const char *const rows_mole_hit[] = {
    ".....NNNNNN.....",
    "...NNNNNNNNNN...",
    "..NNNNNNNNNNNN..",
    "..NNKKNNNNKKNN..",
    "..NNNNNNNNNNNN..",
    "..NNNNNPPNNNNN..",
    "..NNNNPPPPNNNN..",
    "..NNNNKKKKNNNN..",
    "..NNNNNNNNNNNN..",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN.",
    ".NNNNNNNNNNNNNN."
};

static const char *const rows_rock[] = {
    "....KKKK....",
    "..KKNNNNKK..",
    ".KNNNNNNNNK.",
    "KNOONNNNNNNK",
    "KNNNNNNNNNNK",
    "KNNNNNNNNNNK",
    "KNNNNNNNNNNK",
    ".KNNNNNNNNK.",
    "..KKNNNNKK..",
    "....KKKK...."
};

static const char *const rows_cone[] = {
    "....OO....",
    "....OO....",
    "...OOOO...",
    "...OOOO...",
    "..WWWWWW..",
    "..WWWWWW..",
    "..OOOOOO..",
    "..OOOOOO..",
    ".WWWWWWWW.",
    ".WWWWWWWW.",
    ".OOOOOOOO.",
    ".OOOOOOOO.",
    "OOOOOOOOOO",
    "OOOOOOOOOO",
    "KKKKKKKKKK",
    "KKKKKKKKKK"
};

static const char *const rows_apple[] = {
    ".....GG.....",
    ".....N......",
    "..RRRRRRRR..",
    ".RRRRRRRRRR.",
    ".RRWRRRRRRR.",
    "RRRWRRRRRRRR",
    "RRRRRRRRRRRR",
    "RRRRRRRRRRRR",
    ".RRRRRRRRRR.",
    ".RRRRRRRRRR.",
    "..RRRRRRRR..",
    "...RR..RR..."
};

static const char *const rows_bug[] = {
    "....M......M....",
    ".....M....M.....",
    "....MMMMMMMM....",
    "...MMMMMMMMMM...",
    "..MMWWMMMMWWMM..",
    "..MMWKMMMMKWMM..",
    "..MMMMMMMMMMMM..",
    "..MMMMKKKKMMMM..",
    "...MMMMMMMMMM...",
    "..MM.MM..MM.MM..",
    ".MM..MM..MM..MM.",
    "................"
};

static const char *const rows_rocket[] = {
    ".....RR.....",
    "....RRRR....",
    "...WWWWWW...",
    "...WWWWWW...",
    "...WWCCWW...",
    "...WWCCWW...",
    "...WWWWWW...",
    "..WWWWWWWW..",
    "..WWWWWWWW..",
    ".RRWWWWWWRR.",
    ".RRWWWWWWRR.",
    "RRR.WWWW.RRR",
    "RR..WWWW..RR",
    ".....YY.....",
    "....YYYY....",
    ".....OO....."
};

static const char *const rows_flag[] = {
    "KYYYYYYY....",
    "KYYYYYYYY...",
    "KYYYYYYY....",
    "KYYYYY......",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "K...........",
    "KKKKKK......",
    "KKKKKK......"
};

static const char *const rows_basket[] = {
    "NNNNNNNNNNNNNNNN",
    ".NONONONONONONO.",
    ".ONONONONONONON.",
    "..NONONONONONO..",
    "...ONONONONON...",
    "....NNNNNNNN...."
};

/* The pictures themselves: width, height and the rows above. These are not
 * static, so that sprites.h can share them with every other file. */
const Sprite spr_boy_a  = { 16, 16, rows_boy_a };
const Sprite spr_boy_b  = { 16, 16, rows_boy_b };
const Sprite spr_girl_a  = { 16, 16, rows_girl_a };
const Sprite spr_girl_b  = { 16, 16, rows_girl_b };
const Sprite spr_star    = { 12, 12, rows_star };
const Sprite spr_heart   = { 11, 9,  rows_heart };
const Sprite spr_mole    = { 16, 14, rows_mole };
const Sprite spr_mole_hit = { 16, 14, rows_mole_hit };
const Sprite spr_rock    = { 12, 10, rows_rock };
const Sprite spr_cone    = { 10, 16, rows_cone };
const Sprite spr_apple   = { 12, 12, rows_apple };
const Sprite spr_bug     = { 16, 12, rows_bug };
const Sprite spr_rocket  = { 12, 16, rows_rocket };
const Sprite spr_flag    = { 12, 16, rows_flag };
const Sprite spr_basket  = { 16, 6,  rows_basket };

#endif
