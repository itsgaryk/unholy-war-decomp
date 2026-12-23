#include "common.h"
#include "u_8005C068.h"
#include "u_8005BAE0.h"

s32 D_800DDCFC; /* random number seed */

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BAE0);
#else
/* What is left: only the frame: the original reserves 8 bytes that nothing uses, as an unused local array would */
/* Steps the random number generator: the "minimal standard" one, by Schrage's method. */
s32 func_8005BAE0(void)
{
    u32 quotient;
    s32 next;
    s32 modulus;

    modulus = 0x7FFFFFFF;
    quotient = (u32)D_800DDCFC / 127773;
    next = (D_800DDCFC - quotient * 127773) * 16807 - quotient * 2836;
    D_800DDCFC = next;
    if (next < 0) {
        next -= modulus;
    } else if (next == 0) {
        next = 1;
    }
    return D_800DDCFC = next;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005BAE0", func_8005BBA8);
#else
/* What is left: only the frame: the original reserves 8 bytes that nothing uses, as an unused local array would */
/* Sets the random number seed and returns the old one. */
s32 func_8005BBA8(s32 seed)
{
    s32 old;
    s32 steps;
    s32 modulus;

    if (seed == 0) {
        seed = 1;
    } else {
        modulus = 0x7FFFFFFF;
        if (seed < 0) {
            seed -= modulus;
        }
    }
    old = D_800DDCFC;
    D_800DDCFC = seed;
    steps = seed & 7;
    while (--steps != -1) {
        func_8005BAE0();
    }
    return old;
}
#endif

/* Sine. */
/* Sine. */
s32 func_8005BC24(s16 angle)
{
    s32 index = angle;

    index &= 0xFFF;
    if (index >= 0x800) {
        return -D_800C5FD8[index & 0x7FF];
    }
    return D_800C5FD8[index];
}

/* The angle of a vector. */
s32 func_8005BC74(s32 x, s32 y)
{
    s32 absX;
    s32 absY;

    absX = x >> 5;
    absY = y >> 5;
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
        u32 inverse = D_800C8FE0[absX];

        absX = D_800C6FD8[(((absY << 11) + (absX >> 1)) * inverse) >> 14];
    } else {
        u32 inverse = D_800C8FE0[absY];

        absX = 0x400 - D_800C6FD8[(((absX << 11) + (absY >> 1)) * inverse) >> 14];
    }
    if (x < 0) {
        absX = 0x800 - absX;
    }
    if (y < 0) {
        absX = 0x1000 - absX;
    }
    return absX & 0xFFF;
}

s32 func_8005BD64(s32 x, s32 y)
{
    s32 absX;
    s32 absY;

    absX = x;
    absY = y;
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
        absX = D_800C6FD8[(u32)((absY << 11) + (absX >> 1)) / (u32)absX];
    } else {
        absX = 0x400 - D_800C6FD8[(u32)((absX << 11) + (absY >> 1)) / (u32)absY];
    }
    if (x < 0) {
        absX = 0x800 - absX;
    }
    if (y < 0) {
        absX = 0x1000 - absX;
    }
    return absX & 0xFFF;
}

/* Arcsine. */
inline s16 func_8005BE40(s32 opposite, s32 hypotenuse)
{
    s32 size;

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
        size = 0x400;
    } else {
        size = D_800C7FDC[(u32)((size << 11) + (hypotenuse >> 1)) / (u32)hypotenuse];
    }
    if (opposite < 0 && size > 0) {
        size = 0x1000 - size;
    }
    return size;
}

/* Arccosine. */
s16 func_8005BED8(s32 value, s32 hypotenuse)
{
    value = 0x400 - func_8005BE40(value, hypotenuse);
    if (value < 0) {
        value += 0x1000;
    } else if (value > 0x1000) {
        value -= 0x1000;
    }
    return value;
}

/* Starts a sample on a voice. A pan of 0 means the middle. */
void func_8005BFA4(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency, s32 level, s32 pan)
{
    u16 side = pan;
    level >>= 4;
    if (frequency == 0) {
        frequency = sample->frequency;
    }
    if (side--  == 0) {
        side = 4;
    }
    func_8009D278(voice, level);
    func_8009D188(voice, side);
    func_8009D330(voice, frequency);
    func_8009D384(voice, sample, sample->unk6, arg2, arg3);
}
