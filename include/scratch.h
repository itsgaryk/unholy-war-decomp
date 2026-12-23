#ifndef SCRATCH_H
#define SCRATCH_H

#include "sdk.h"
#include "fixed.h"

/* A rotation without the translation of Sony's MATRIX. The first 20 bytes of the two are the same. */
typedef struct {
    s16 m[3][3];
    s16 pad;
} RotMatrix;

/* The game's globals in the 1 KB of fast memory at 0x1F800000. */
typedef struct {
    u32 time; /* compared with the times at which something ends */
    u8 unk04[0x10];
    s32 unk14;
    u8 unk18[0x44];
    RotMatrix rotationX; /* only the sines and cosines are written each time */
    RotMatrix rotationY;
    u8 unk84[0x2C];
    s32 flags; /* state of the whole game, tested everywhere */
    s32 flags2;
    u8 unkB8[0x54];
    SVECTOR normal; /* result of func_8009D838 */
    u8 unk114[0x14];
    u32 *orderingTable;
    void *nextPrim; /* where the next drawing packet goes */
    volatile u32 ticks; /* counted up by an interrupt, and waited on in loops */
} Scratch;

extern Scratch g_scratch;

#endif
