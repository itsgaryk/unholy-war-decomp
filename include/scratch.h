#ifndef SCRATCH_H
#define SCRATCH_H

#include "sdk.h"

/* A rotation without the translation of Sony's MATRIX. The first 20 bytes of the two are the same. */
typedef struct {
    s16 m[3][3];
    s16 pad;
} RotMatrix;

/* The game's globals in the 1 KB of fast memory at 0x1F800000. */
typedef struct {
    u8 unk00[0x5C];
    RotMatrix unk5C; /* rotation about X, built in place */
    RotMatrix unk70; /* rotation about Y, built in place */
    u8 unk84[0x10C - 0x84];
    SVECTOR unk10C;
} Scratch;

extern Scratch g_scratch;

#endif
