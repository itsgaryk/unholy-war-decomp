#include "common.h"
#include "u_8005C068.h"
#include "u_8005BAE0.h"

s32 D_800DDCFC; /* random number seed */

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BAE0);
#else
/* What is left: the original reserves 8 bytes of stack, and shares no tail store. */
/* Steps the random number generator: the "minimal standard" one, by Schrage's method. */
void func_8005BAE0(void)
{
    u32 quotient;
    s32 modulus;

    modulus = 0x7FFFFFFF;
    quotient = (u32)D_800DDCFC / 127773;
    D_800DDCFC = (D_800DDCFC - quotient * 127773) * 16807 - quotient * 2836;
    if (D_800DDCFC < 0) {
        D_800DDCFC -= modulus;
    } else if (D_800DDCFC == 0) {
        D_800DDCFC = 1;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BBA8);
#else
/* What is left: stack frame and register choice. */
/* Sets the random number seed and returns the old one. */
s32 func_8005BBA8(s32 seed)
{
    s32 old;
    s32 steps;
    s32 modulus;

    modulus = 0x7FFFFFFF;
    if (seed == 0) {
        seed = 1;
    } else if (seed < 0) {
        seed -= modulus;
    }
    old = D_800DDCFC;
    D_800DDCFC = seed;
    for (steps = (seed & 7) - 1; steps != -1; steps--) {
        func_8005BAE0();
    }
    return old;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BC24);
#else
/* What is left: the order of the two table reads. */
/* Sine. */
u16 func_8005BC24(s32 angle)
{
    angle &= 0xFFF;
    if (angle < 0x800) {
        return D_800C5FD8[angle];
    } else {
        return -D_800C5FD8[angle & 0x7FF];
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BC74);
#else
/* What is left: register choice: the original keeps the angle in the register of |x|. */
/* The angle of a vector. */
s32 func_8005BC74(s32 x, s32 y)
{
    s32 absX;
    s32 absY;
    s32 angle;

    absY = y >> 5;
    absX = x >> 5;
    if (absX == 0) {
        if (absY == 0) {
            return 0x1000;
        }
    }
if (absX < 0) {
        absX = -absX;
    }
    if (absY < 0) {
        absY = -absY;
    }
    if (absY < absX) {
        angle = D_800C6FD8[(u32)(((absY << 11) + (absX >> 1)) * D_800C8FE0[absX]) >> 14];
    } else {
        angle = 0x400 - D_800C6FD8[(u32)(((absX << 11) + (absY >> 1)) * D_800C8FE0[absY]) >> 14];
    }
    if (x < 0) {
        angle = 0x800 - angle;
    }
    if (y < 0) {
        return (0x1000 - angle) & 0xFFF;
    }
    return angle & 0xFFF;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BD64);
#else
/* What is left: register choice: the original keeps the angle in the register of |x|. */
s32 func_8005BD64(s32 x, s32 y)
{
    s32 absX;
    s32 absY;
    s32 angle;

    absY = y;
    absX = x;
    if (absX == 0) {
        if (y == 0) {
            return 0x1000;
        }
    }
if (absX < 0) {
        absX = -absX;
    }
    if (absY < 0) {
        absY = -absY;
    }
    if (absY < absX) {
        angle = D_800C6FD8[(u32)((absY << 11) + (absX >> 1)) / (u32)absX];
    } else {
        angle = 0x400 - D_800C6FD8[(u32)((absX << 11) + (absY >> 1)) / (u32)absY];
    }
    if (x < 0) {
        angle = 0x800 - angle;
    }
    if (y < 0) {
        return (0x1000 - angle) & 0xFFF;
    }
    return angle & 0xFFF;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BE40);
#else
/* What is left: register choice for |opposite| and the angle. */
/* Arcsine. */
inline s32 func_8005BE40(s32 opposite, s32 hypotenuse)
{
    s32 size;
    s16 angle;

    size = opposite;
    if (hypotenuse == 0) {
        return 0x1000;
    }
    if (size < 0) {
        size = -size;
    }
    if (hypotenuse < 0) {
        hypotenuse = -hypotenuse;
        opposite = -opposite;
    }
    if (size >= hypotenuse) {
        angle = 0x400;
    } else {
        angle = D_800C7FDC[(u32)((size << 11) + (hypotenuse >> 1)) / (u32)hypotenuse];
    }
    if (opposite < 0 && angle > 0) {
        angle = 0x1000 - angle;
    }
    return angle;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BED8);
#else
/* What is left: depends on func_8005BE40, which it inlines. */
/* Arccosine. */
s16 func_8005BED8(s32 adjacent, s32 hypotenuse)
{
    s16 result;

    result = 0x400 - func_8005BE40(adjacent, hypotenuse);
    if (result < 0) {
        result += 0x1000;
    } else if (result > 0x1000) {
        result -= 0x1000;
    }
    return result;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BFA4);
#else
/* What is left: the pan test copies the register before masking it. */
/* Starts a sample on a voice. A pan of 0 means the middle. */
void func_8005BFA4(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency, s32 level, s32 pan)
{
    u16 side = pan;

    level >>= 4;
    if (frequency == 0) {
        frequency = sample->frequency;
    }
    if ((u16)side) {
        side = pan - 1;
    } else {
        side = 4;
    }
    func_8009D278(voice, level);
    func_8009D188(voice, side);
    func_8009D330(voice, frequency);
    func_8009D384(voice, sample, sample->unk6, arg2, arg3);
}
#endif
