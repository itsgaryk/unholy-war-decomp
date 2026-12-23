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

/* The 64-bit product a * b, shifted right. It is inline assembly in the original: the compiler reads
 * the high half first for a 64-bit multiply in C, and the game reads the low half first. */
static __inline__ s32 FixedMul(s32 a, s32 b, s32 shift)
{
    u32 low;
    s32 high;
    s32 result;

    __asm__ volatile("mult %2,%3\n\tmflo %0\n\tmfhi %1" : "=r"(low), "=r"(high) : "r"(a), "r"(b));
    result = low >> shift;
    result |= high << (32 - shift);
    return result;
}

#endif
