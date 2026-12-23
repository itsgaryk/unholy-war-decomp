#ifndef U_8005BAE0_H
#define U_8005BAE0_H

#include "types.h"

/* Angles are 0x1000 to a full turn, and ratios have 12 fraction bits. */
extern u32 D_800DDCFC;
extern u16 D_800C5FD8[];    /* the first half turn of sine */
extern s16 D_800C6FD8[];    /* arctangent of a ratio */
extern s16 D_800C7FDC[];    /* arcsine of a ratio */
extern u16 D_800C8FE0[];    /* reciprocals */

s32 func_8005BAE0(void);
u32 func_8005BBA8(u32 seed);
s32 func_8005BC24(s16 angle);
s32 func_8005BC74(s32 x, s32 y);
s32 func_8005BD64(s32 x, s32 y);
/* func_8005BE40, the arcsine, returns an s16, but func_80030D60 calls it without a declaration. */
s16 func_8005BED8(s32 adjacent, s32 hypotenuse);

#endif
