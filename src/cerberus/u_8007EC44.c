#include "common.h"
#include "frontend_imports.h"
#include "u_8009CC78.h"
#include "u_8007EC44.h"
#include "scratch.h"
#include "u_80037384.h"

s32 D_800DE634;
s32 D_800DE63C;
s32 D_800DE640;
s32 D_800DE648;
s32 D_800DE654;
s32 D_800DE680;
Move *D_800DE690;
s32 D_800DE694;
PingPong D_800DE7EC;
s32 D_800DE8C8;
s32 D_800DE8FC;
s32 D_800DE910;
s32 D_800DE974;
s32 D_800DE66C;
s32 D_800DE670;
s32 D_800DE674;
s32 D_800DE678;
Model *D_800DE7D8[2];
Model *D_800DE7E8;
s32 D_800DE9A0;

void func_8007EC44(s32 id)
{
    s32 sound = 0;

    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(D_8011CDD8[id], sound);
    }
    D_800DE648 = -1;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007ECE4);
#else
/* What is left: the scratchpad flags at 0x1F8000B0 need a named member in scratch.h; the
 * original loads and stores them by symbol, not through an address register. */
void func_8007ECE4(void)
{
    s32 sound;
    s32 id;

    D_800DE634 = 0;
    *(s32 *)&g_scratch.unk84[0xB0 - 0x84] = *(s32 *)&g_scratch.unk84[0xB0 - 0x84] & ~0x10;
    func_80034480();
    sound = 0;
    id = D_800DE648;
    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(D_8011CDD8[id], sound);
    }
    D_800DE648 = -1;
    func_80037624();
    func_800401DC(D_8012487C, 6);
    D_800DE63C = 0;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007EDC8);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F0B4);
#else
/* What is left: 3 words: the original loads D_800DE9A4 between the lui and ori of 0x26800. */
void func_8007F0B4(s32 menu)
{
    s32 index;
    s32 file;

    func_8009CC78(menu + 0x1F, (u8 *)D_800DE9A4 + 0x26800, 0);
    switch (menu) {
    case 1:
        D_8011CDD8[1] = D_8011CDF0;
        index = 0x3F;
        break;
    case 2:
        D_8011CDD8[2] = D_8011B454;
        index = 0x52;
        break;
    case 3:
        D_8011CDD8[3] = D_8011DFD4;
        index = 0x1B;
        break;
    case 4:
        D_8011CDD8[4] = D_8011C050;
        index = 0x2B;
        break;
    }
    file = D_800E0994[menu];
    D_800DE920 = file;
    func_800401E4(0, file);
    func_80040028(D_8011CDD8[menu], index, 0);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F1E0);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F3E4);
#else
/* What is left: the original indexes D_800C9850 without folding the -1 into the address and
 * lays out the search loop with the exit after the match. Tried a group local and pointer loops. */
void func_8007F3E4(s32 to, s32 from)
{
    s32 anim = -1;
    s32 loop;
    s32 i;
    Move *move;

    for (i = 0;; i++) {
        move = &D_800C9850[D_800DE648 - 1][i];
        D_800DE690 = move;
        if (move->from == -1) {
            break;
        }
        if (move->from == from && move->to == to) {
            anim = move->anim;
            loop = move->loop;
            D_800DE9A0 = 1;
            D_800DE66C = move->startZ;
            D_800DE670 = move->z;
            D_800DE674 = move->startX;
            D_800DE678 = move->x;
            if (loop != 0) {
                D_800DE680 = 8;
            } else {
                D_800DE680 = 6;
            }
            break;
        }
    }
    if (anim != -1) {
        func_8002F238(D_800DE7E8, 0, anim);
        if (loop != 0) {
            D_800DE7E8->animSpeed = 0x100;
        } else {
            D_800DE7E8->animSpeed = 0xC0;
        }
        D_800DE7E8->flags |= 0x400000;
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F500);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F7B0);
#else
/* What is left: the original loads D_800DE7E8 before moving $sp and splits the lui/ori of the flag
 * mask around other instructions. No C spelling tried does that. */
void func_8007F7B0(void)
{
    func_8002F238(D_800DE7E8, 0, 3);
    D_800DE9A0 = 2;
    D_800DE7E8->flags &= ~0x400000;
    func_8005CBDC(D_800DE8E0, 4, D_800DE7E8);
    if (D_800DE690 != NULL) {
        D_800DE7E8->unk38 = 0;
        D_800DE7E8->unk34 = (D_800DE690->x << 12) / 10;
        D_800DE7E8->unk3C = (D_800DE690->z << 12) / 10;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F868);
#else
/* What is left: the original loads D_800DE7E8 before moving $sp and splits the lui/ori of the flag
 * mask around other instructions. No C spelling tried does that. */
void func_8007F868(void)
{
    D_800DE9A0 = 0;
    D_800DE7E8->flags &= ~0x400000;
    func_8002F238(D_800DE7E8, 0, 0);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F8A8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FA38);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FB5C);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FD24);
#else
/* What is left: the original's frame is 8 bytes larger in the outgoing-argument area
 * (s0 at sp+0x18), as if a call with five or six arguments had been compiled out. */
void func_8007FD24(s32 menu)
{
    s32 pulse = D_800DE694 % 400;
    s32 x;
    s32 y;
    s32 first;
    s32 frame;

    if (pulse > 200) {
        pulse = 400 - pulse;
    }
    pulse += 0x30;
    switch (menu) {
    case 1:
        x = 99;
        y = D_800DE640 * 20 + 139;
        if (D_800DE640 == 2) {
            x = 101;
            y = D_800DE640 * 20 + 137;
        }
        first = 47;
        break;
    case 2:
        x = 99;
        first = 66;
        y = D_800DE640 * 17 + 129;
        break;
    case 3:
        return;
    }
    frame = first + (func_8005BAE0() & 7);
    func_80098270((x & 0xFFFF) | (y << 16), 0, D_8011CDD8[menu][frame].image, 2);
    D_800DE994 = ((u8)pulse << 16) | ((u8)pulse << 8) | pulse | 0x80000000;
    func_80098270((x & 0xFFFF) | (y << 16), 0, D_8011CDD8[menu][frame + 8].image, 2);
    D_800DE994 = 0;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FEC4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081688);

void func_8008199C(void)
{
    if (D_800DE9A0 == 2) {
        D_800DE9A0 = 3;
        D_800DE7E8->flags |= 0x400000;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_800819D0);
#else
/* What is left: the original tests the events one by one and takes the step multiply from
 * mflo/mfhi; this folds the tests and orders the multiply differently. */
s32 func_800819D0(s32 result, s32 event, s32 step, Widget *w)
{
    s32 value;
    s32 shade;

    if (event == 2 || event == 3 || event == 4) {
        if (D_800DE974 == 0 || D_800DE654 != 0) {
            return 0;
        }
        if (event == 2) {
            value = D_800DE640 == 0;
        } else if (event == 3) {
            value = D_800DE640 == 1;
        } else if (event == 4) {
            value = D_800DE640 == 2;
        } else {
            return result;
        }
        if (value == 1) {
            shade = func_8005EA70(&D_800DE7EC);
        } else {
            shade = 0x7F;
        }
        w->blue = shade;
        w->green = shade;
        w->red = shade;
    } else if (event == 0x10) {
        if (D_800DE8FC == 7 && D_800DE8C8 >= 0) {
            D_800DE8C8++;
            value = ((long long)D_800DE8C8 * step) >> 16;
            if (value == 15) {
                D_800DE8C8 = -1;
            }
        } else {
            value = 0;
        }
    } else if (event == 0xF) {
        if (D_800DE974 != 0) {
            value = 14;
        } else if (D_800DE910 >= 0) {
            D_800DE910++;
            value = ((long long)D_800DE910 * step) >> 16;
            if (value == 14) {
                D_800DE974 = 1;
                D_800DE910 = D_800DE910 - 1;
            }
        } else {
            value = 0;
        }
    } else {
        return result;
    }
    return value;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081B7C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081C60);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_800192FC);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_80019320);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001933C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001935C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001937C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001938C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001939C);
