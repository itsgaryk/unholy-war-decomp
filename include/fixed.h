#ifndef FIXED_H
#define FIXED_H

#include "types.h"

/* Fixed-point numbers with 12 fraction bits: 0x1000 is 1.0. */
#define FIXED_ONE 0x1000
#define FIXED_MUL(a, b) ((s32)(((s64)(a) * (b)) >> 12))

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Vec3;

#endif
