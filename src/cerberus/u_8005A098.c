#include "common.h"
#include "u_8005A098.h"
#include "u_80037384.h"
#include "u_8009D798.h"
#include "u_800386AC.h"
#include "u_80098270.h"
#include "u_8007EC44.h"
#include "u_8005E2E4.h"

s8 D_800DE77C;
s16 D_800DE784;
s16 D_800DE786;
u8 D_800DE9BC;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A098);

void func_8005A21C(Object *object)
{
    Object *holder = object->unk4C;

    if (holder != NULL && holder->unk93 == 1) {
        object->timer = 0;
    } else if (!(g_scratch.flags & 0x80) || object->unkC2 == -1) {
        object->timer--;
    }
    if (object->timer <= 0 || (g_scratch.flags & 0x1200)
        || ((g_scratch.flags & 0x80) && func_80038850())) {
        object->unk91 = 0;
        object->nodeFlags |= NODE_DELETE;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A2F0);
#else
/* What is left: 12 of 14 words, registers only: the original copies the second argument to $a2 and builds its constant in $a1. */
s32 func_8005A2F0(s32 unused, Object *object)
{
    if (object->unk50 != 3 || object->unk53 != 0x13) {
        return 0;
    }
    return (s32)object->unk60 >> 31;
}
#endif

void func_8005A328(s32 a, s32 b, s32 c)
{
    if (D_800DE77C < 40) {
        D_800E03F4[D_800DE77C++] = a | ((b + 1) << 12) | (c << 24);
    }
}

/* Turns a letter or digit into its place among the 62 of them. */
static __inline__ s32 ToDigit(u32 *c)
{
    if (*c - '0' < 10) {
        *c -= '0';
    } else if (*c - 'a' < 26) {
        *c -= 'a' - 10;
    } else if (*c - 'A' < 26) {
        *c -= 'A' - 36;
    } else {
        return -1;
    }
    return 0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A37C);
#else
/* What is left: the original keeps both arguments on the stack (an address is taken, probably by an inline function converting one character in place), and shares one return -1. */
s32 func_8005A37C(u32 first, u32 second)
{
    if (first == '_' || second == '_') {
        return 0;
    }
    if (ToDigit(&first) == -1 || ToDigit(&second) == -1) {
        return -1;
    }
    return first * 62 + second + 1;
}
#endif

/* func_8005A444 takes a count too, which the declaration in u_8005CCB0.h leaves out. */
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A444);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A4E4);

void func_8005A5A4(Object *object)
{
    u32 voice = (u8)object->flags;

    if ((s8)func_8005C32C(SoundSample(object), voice)) {
        func_8009D450(voice);
    }
    object->flags |= 0xFF;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A640);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A74C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A864);

void func_8005AFEC(s32 colour)
{
    D_800DE9BD = FADE_STEPS;
    D_800DE9C0 = colour;
    D_800DE9BC = 2;
}

void func_8005B010(void)
{
    if (D_800DE9BD != 0) {
        D_800DE9BD--;
        D_800DE9BE = (D_800DE9BD << 12) / FADE_STEPS;
        if (D_800DE9C0 == 0) {
            func_80098B2C(0, 0xF00140, D_800DE9BE | 0x30000, 0xFFFFFF);
        } else {
            func_80098B2C(0, 0xF00140, D_800DE9BE | 0x20000, D_800DE9C0);
        }
    } else {
        D_800DE9BC = 0;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005B0D4);

void func_8005B718(void)
{
    s32 x;

    func_80098D6C(0);
    if (D_800DE784 == 0) {
        D_800DE786 = func_8005CF68(D_800DE8BC, 2, -1, -1);
    }
    if (++D_800DE784 < 30) {
        x = D_800DE784 * 260 / 30 - 100;
    } else {
        x = 160;
    }
    func_8009D7E8();
    func_800986F0((x & 0xFFFF) | 0x780000, (s32)D_800DDCF4, 1, (s32)D_8011BF38);
    if (D_800DE784 >= 31) {
        if (D_800DE784 < 60) {
            x = -((D_800DE784 - 30) * 260) / 30 + 420;
        } else {
            x = 160;
        }
        func_800986F0((x & 0xFFFF) | 0x840000, func_80038504(D_800DE9AC), 1, (s32)D_8011BF38);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005B874);

void func_8005BA58(void)
{
    s32 first;

    func_800394C8(0, 0, -1, -1, 0);
    first = func_80038CA0(&D_800DE988->unkA8);
    func_80098E50(first, func_80038CA0(&D_800DE988->unkB0));
}

void func_8005BAC0(void)
{
    func_8005DFAC();
}
