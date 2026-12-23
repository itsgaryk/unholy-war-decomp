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

/* A turn as a quaternion. 0x4000 is 1.0. */
typedef struct {
    s16 w;
    s16 x;
    s16 y;
    s16 z;
} Turn;

/* Macros, not functions: the compiler does not move instructions into or out of the loop. */
#define VEC_ADD(to, a, b)                                                     \
    do {                                                                      \
        (to)->x = (a)->x + (b)->x;                                            \
        (to)->y = (a)->y + (b)->y;                                            \
        (to)->z = (a)->z + (b)->z;                                            \
    } while (0)

#define VEC_ADD_TO(to, a)                                                     \
    do {                                                                      \
        s32 sum_;                                                             \
                                                                              \
        sum_ = (to)->x;                                                       \
        sum_ += (a)->x;                                                       \
        (to)->x = sum_;                                                       \
        sum_ = (to)->y;                                                       \
        sum_ += (a)->y;                                                       \
        (to)->y = sum_;                                                       \
        sum_ = (to)->z;                                                       \
        sum_ += (a)->z;                                                       \
        (to)->z = sum_;                                                       \
    } while (0)

#define VEC_SUB(to, a, b)                                                     \
    do {                                                                      \
        (to)->x = (a)->x - (b)->x;                                            \
        (to)->y = (a)->y - (b)->y;                                            \
        (to)->z = (a)->z - (b)->z;                                            \
    } while (0)

/* The same for the members of an SVECTOR. */
#define SV_ADD(to, a, b)                                                      \
    do {                                                                      \
        (to)->vx = (a)->vx + (b)->vx;                                         \
        (to)->vy = (a)->vy + (b)->vy;                                         \
        (to)->vz = (a)->vz + (b)->vz;                                         \
    } while (0)

#ifdef PORT
/* The low 32 bits of the 64-bit product a * b, shifted right. */
static __inline__ s32 FixedMul(s32 a, s32 b, s32 shift)
{
    return (s32)((s64)a * b >> shift);
}
#else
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

#define VEC_SCALE(to, a, factor, shift)                                       \
    do {                                                                      \
        (to)->x = FixedMul((a)->x, factor, shift);                            \
        (to)->y = FixedMul((a)->y, factor, shift);                            \
        (to)->z = FixedMul((a)->z, factor, shift);                            \
    } while (0)

#ifdef PORT
/* The dot products below, each term shifted right by 12, without the bits above 32. The arguments
 * may be pointers of any type, as with the original's inline assembly. */
#define VEC_DOT(a, b) DOT_PRODUCT(const s32 *, a, const s32 *, b)
#define VEC_DOT_SV(a, b) DOT_PRODUCT(const s32 *, a, const s16 *, b)
#define SV_DOT(a, b) DOT_PRODUCT(const s16 *, a, const s16 *, b)
#define DOT_PRODUCT(TypeA, a, TypeB, b)                                       \
    ({                                                                        \
        TypeA a_ = (TypeA)(a);                                                \
        TypeB b_ = (TypeB)(b);                                                \
        FixedMul(a_[0], b_[0], 12) + FixedMul(a_[1], b_[1], 12) +             \
            FixedMul(a_[2], b_[2], 12);                                       \
    })
#else
/* The dot product of two Vec3, each term shifted right by 12. Inline assembly in the original too. */
#define VEC_DOT(a, b)                                                         \
    ({                                                                        \
        s32 dot_;                                                             \
        __asm__ volatile(                                                     \
            "lw $12,0(%1)\n\tlw $13,0(%2)\n\tnop\n\tmult $12,$13\n\t"           \
            "lw $12,4(%1)\n\tlw $13,4(%2)\n\t"                                 \
            "mflo $8\n\tsrl $8,$8,12\n\tmfhi $9\n\tsll $9,$9,20\n\t"           \
            "mult $12,$13\n\tlw $12,8(%1)\n\tlw $13,8(%2)\n\t"                 \
            "mflo $10\n\tsrl $10,$10,12\n\tmfhi $11\n\tsll $11,$11,20\n\t"     \
            "mult $12,$13\n\taddu $8,$8,$10\n\taddu $9,$9,$11\n\t"             \
            "mflo $10\n\tsrl $10,$10,12\n\tmfhi $11\n\tsll $11,$11,20\n\t"     \
            "addu $8,$8,$10\n\taddu $9,$9,$11\n\taddu %0,$8,$9"                 \
            : "=r"(dot_)                                                      \
            : "r"(a), "r"(b)                                                  \
            : "$8", "$9", "$10", "$11", "$12", "$13");                        \
        dot_;                                                                 \
    })

/* The dot product of a Vec3 and an SVECTOR. */
#define VEC_DOT_SV(a, b)                                                      \
    ({                                                                        \
        s32 dot_;                                                             \
        __asm__ volatile(                                                     \
            "lw $12,0(%1)\n\tlh $13,0(%2)\n\tnop\n\tmult $12,$13\n\t"           \
            "lw $12,4(%1)\n\tlh $13,2(%2)\n\t"                                 \
            "mflo $8\n\tsrl $8,$8,12\n\tmfhi $9\n\tsll $9,$9,20\n\t"           \
            "mult $12,$13\n\tlw $12,8(%1)\n\tlh $13,4(%2)\n\t"                 \
            "mflo $10\n\tsrl $10,$10,12\n\tmfhi $11\n\tsll $11,$11,20\n\t"     \
            "mult $12,$13\n\taddu $8,$8,$10\n\taddu $9,$9,$11\n\t"             \
            "mflo $10\n\tsrl $10,$10,12\n\tmfhi $11\n\tsll $11,$11,20\n\t"     \
            "addu $8,$8,$10\n\taddu $9,$9,$11\n\taddu %0,$8,$9"                 \
            : "=r"(dot_)                                                      \
            : "r"(a), "r"(b)                                                  \
            : "$8", "$9", "$10", "$11", "$12", "$13");                        \
        dot_;                                                                 \
    })
#endif

/* The squares of three numbers from -0x6882 to 0x6881 still fit in 32 bits when added. */
#define VEC_SMALL 0x6882
#define IS_SMALL(value) ((u32)((value) + VEC_SMALL) <= 2 * VEC_SMALL - 1)

/* The square of the length of a vector; long vectors take the slower way that can't overflow. */
#define VEC_LENGTH_SQUARED(v)                                                 \
    (IS_SMALL((v)->x) && IS_SMALL((v)->y) && IS_SMALL((v)->z)                 \
         ? ((v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z) >> 12        \
         : VEC_DOT(v, v))

/* SquareRoot12 is in sdk.h. */
#define VEC_LENGTH(v) SquareRoot12(VEC_LENGTH_SQUARED(v))

#ifndef PORT
/* The dot product of two SVECTORs, like VEC_DOT, as one block of inline assembly. */
#define SV_DOT(a, b)                                                          \
    ({                                                                        \
        s32 dot_;                                                             \
        __asm__ volatile(                                                     \
            "lh $12,0(%1)\n\tlh $13,0(%2)\n\tnop\n\tmult $12,$13\n\t"           \
            "lh $12,2(%1)\n\tlh $13,2(%2)\n\t"                                 \
            "mflo $8\n\tsrl $8,$8,12\n\tmfhi $9\n\tsll $9,$9,20\n\t"           \
            "mult $12,$13\n\tlh $12,4(%1)\n\tlh $13,4(%2)\n\t"                 \
            "mflo $10\n\tsrl $10,$10,12\n\tmfhi $11\n\tsll $11,$11,20\n\t"     \
            "mult $12,$13\n\taddu $8,$8,$10\n\taddu $9,$9,$11\n\t"             \
            "mflo $10\n\tsrl $10,$10,12\n\tmfhi $11\n\tsll $11,$11,20\n\t"     \
            "addu $8,$8,$10\n\taddu $9,$9,$11\n\taddu %0,$8,$9"                 \
            : "=r"(dot_)                                                      \
            : "r"(a), "r"(b)                                                  \
            : "$8", "$9", "$10", "$11", "$12", "$13");                        \
        dot_;                                                                 \
    })
#endif

#endif
