#ifndef U_8005BAE0_H
#define U_8005BAE0_H

#include "types.h"

/* Angles are 0x1000 to a full turn, and ratios have 12 fraction bits. */
extern u32 g_randomSeed;
extern u16 D_800C5FD8[];    /* the first half turn of sine */
extern s16 D_800C6FD8[];    /* arctangent of a ratio */
extern s16 D_800C7FDC[];    /* arcsine of a ratio */
extern u16 D_800C8FE0[];    /* reciprocals */

u32 NextRandom(void);
u32 SeedRandom(u32 seed);
s32 Sine(s16 angle);
s32 FastVectorAngle(s32 x, s32 y);
s32 VectorAngle(s32 x, s32 y);
/* ArcSine, the arcsine, returns an s16, but func_80030D60 calls it without a declaration. */
s16 ArcCosine(s32 adjacent, s32 hypotenuse);

#endif
