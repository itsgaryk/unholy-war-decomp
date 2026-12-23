#include "common.h"
#include "sfx_queue.h"
#include "random_trig.h"

u32 g_randomSeed; /* random number seed */

/* Steps the random number generator: the "minimal standard" one, by Schrage's method. */
u32 NextRandom(void)
{
    u32 quotient;
    u32 next;

    quotient = g_randomSeed / 127773;
    next = (g_randomSeed - quotient * 127773) * 16807 - quotient * 2836;
    g_randomSeed = next;
    if (next > 0x7FFFFFFF) {
        next -= 0x7FFFFFFF;
        g_randomSeed = next;
    } else if (next == 0) {
        next = 1;
        g_randomSeed = next;
    }
    return next;
}

/* Sets the random number seed and returns the old one. */
u32 SeedRandom(u32 seed)
{
    u32 old;
    s32 steps;

    if (seed == 0) {
        seed = 1;
    } else if (seed > 0x7FFFFFFF) {
        seed -= 0x7FFFFFFF;
    }
    old = g_randomSeed;
    g_randomSeed = seed;
    steps = seed & 7;
    while (--steps != -1) {
        NextRandom();
    }
    return old;
}

/* Sine. */
s32 Sine(s16 angle)
{
    s32 index = angle;

    index &= 0xFFF;
    if (index >= 0x800) {
        return -g_sineTable[index & 0x7FF];
    }
    return g_sineTable[index];
}

/* The angle of a vector. */
/* Name guessed. */
s32 FastVectorAngle(s32 x, s32 y)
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
        u32 inverse = g_reciprocalTable[absX];

        absX = g_atanTable[(((absY << 11) + (absX >> 1)) * inverse) >> 14];
    } else {
        u32 inverse = g_reciprocalTable[absY];

        absX = 0x400 - g_atanTable[(((absX << 11) + (absY >> 1)) * inverse) >> 14];
    }
    if (x < 0) {
        absX = 0x800 - absX;
    }
    if (y < 0) {
        absX = 0x1000 - absX;
    }
    return absX & 0xFFF;
}

s32 VectorAngle(s32 x, s32 y)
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
        absX = g_atanTable[(u32)((absY << 11) + (absX >> 1)) / (u32)absX];
    } else {
        absX = 0x400 - g_atanTable[(u32)((absX << 11) + (absY >> 1)) / (u32)absY];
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
inline s16 ArcSine(s32 opposite, s32 hypotenuse)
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
        size = g_asinTable[(u32)((size << 11) + (hypotenuse >> 1)) / (u32)hypotenuse];
    }
    if (opposite < 0 && size > 0) {
        size = 0x1000 - size;
    }
    return size;
}

/* Arccosine. */
s16 ArcCosine(s32 value, s32 hypotenuse)
{
    value = 0x400 - ArcSine(value, hypotenuse);
    if (value < 0) {
        value += 0x1000;
    } else if (value > 0x1000) {
        value -= 0x1000;
    }
    return value;
}

/* Starts a sample on a voice. A pan of 0 means the middle. */
void StartSample(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency,
                   s32 level, u16 pan)
{
    level >>= 4;
    if (frequency == 0) {
        frequency = sample->frequency;
    }
    if (pan-- == 0) {
        pan = 4;
    }
    SetVoiceLevel(voice, level);
    SetVoicePan(voice, pan);
    SetVoiceFrequency(voice, frequency);
    KeyOnVoice(voice, sample, sample->loops, arg2, arg3);
}
