#ifndef FIXED_H
#define FIXED_H

#include "types.h"

/* Fixed-point numbers with 12 fraction bits: 0x1000 is 1.0. */
#define FIXED_ONE 0x1000

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Vec3;

/* Macros, not functions: the compiler does not move instructions into or out of the loop. */
#define VEC_ADD(to, a, b)                                                     \
    do {                                                                      \
        (to)->x = (a)->x + (b)->x;                                            \
        (to)->y = (a)->y + (b)->y;                                            \
        (to)->z = (a)->z + (b)->z;                                            \
    } while (0)

/* The 64-bit product a * b, shifted right. One block of inline assembly in the original: all of its
 * uses, over 800 of them, have these six instructions in a row. */
#define FixedMul(a, b, shift)                                                                      \
    ({                                                                                             \
        s32 low_ = (a);                                                                            \
        s32 high_ = (b);                                                                           \
        __asm__ volatile("mult %2,%3\n\tmflo %0\n\tmfhi %1\n\t"                                   \
                         "srl %0,%0,%4\n\tsll %1,%1,%5\n\tor %0,%0,%1"                            \
                         : "=r"(low_), "=r"(high_)                                                 \
                         : "r"(low_), "r"(high_), "n"(shift), "n"(32 - (shift)));                  \
        low_;                                                                                      \
    })

#endif
