#include "common.h"
#include "scratch.h"
#include "frontend_imports.h"
#include "u_80037384.h"
#include "u_8005E2E4.h"
#include "u_8006082C.h"

s8 D_800DE7A0;
s8 D_800DE7A4;

void func_8006082C(s32 index)
{
    D_800DE7A0 = index;
    D_800DE7A4 = D_800E06FC[index].current;
}

void func_8006085C(s32 *a, s32 *b)
{
    *a = D_800DE7A0;
    *b = D_800DE7A4;
}

s32 func_80060874(s32 index)
{
    return D_800E06FC[index].current;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80060898);
#else
/* What is left: the original's frame is 0x38 with s0 at sp+0x18; it keeps &D_800E06FC[1] in a
 * register and tests the character groups with branches instead of set instructions. */
void func_80060898(void)
{
    s32 first;
    s32 second;

    D_800E06FC[0].current = func_8005BAE0() % (u32)D_800E06FC[0].count;
    first = D_800E06FC[0].characters[D_800E06FC[0].current];
    func_800572F0(0, first);
    func_80058DD8(0, 0);
    do {
        D_800E06FC[1].current = func_8005BAE0() % (u32)D_800E06FC[1].count;
        second = D_800E06FC[1].characters[D_800E06FC[1].current];
    } while (second == first ||
             ((first == 2 || first == 6 || first == 11 || first == 12 || first == 14) &&
              (second == 2 || second == 6 || second == 11 || second == 12 || second == 14)));
    func_800572F0(1, second);
    func_80058DD8(1, 0);
}
#endif

s32 func_800609E8(s32 index)
{
    return D_800C9168[index];
}

void func_80060A04(s32 index, s32 *out)
{
    if (index < 4) {
        out[0] = D_800C9160;
    } else {
        out[0] = D_800C9144[index];
    }
    if (index == 0) {
        out[1] = D_800C9164;
    } else if (index >= 4) {
        out[1] = D_800C9160;
    } else {
        out[1] = D_800C9150[index];
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80060A7C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80061140);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_800616A0);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80061ED8);
#else
/* What is left: the multiplies by 200 and 63 are interleaved differently and two register
 * choices follow from it (22 words). */
void func_80061ED8(s32 step, s32 x, s32 y, s32 sprite)
{
    s32 t = (step << 12) / 15;
    s32 radius = 200 - ((t * 200) >> 12);
    s32 grey = (t * 0x3F) >> 12;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;

    left = (x - radius) & 0xFFFF;
    top = (y - radius) << 16;
    D_800DE994 = ((u8)grey << 16) | ((u8)grey << 8) | grey | 0x80000000;
    func_80098270(left | top, 0, sprite, 4);
    right = (x + radius) & 0xFFFF;
    func_80098270(right | top, 0, sprite, 4);
    bottom = (y + radius) << 16;
    func_80098270(right | bottom, 0, sprite, 4);
    func_80098270(left | bottom, 0, sprite, 4);
    func_80098270(left | (y << 16), 0, sprite, 4);
    func_80098270(right | (y << 16), 0, sprite, 4);
    func_80098270((x & 0xFFFF) | top, 0, sprite, 4);
    func_80098270((x & 0xFFFF) | bottom, 0, sprite, 4);
    D_800DE994 = 0;
}
#endif

#define PICTURE_WIDTH(picture) \
    (((picture)->flags & 0x1F400) ? (picture)->right - (picture)->left + 1 : (picture)->width)

/* Draws the two-part heading of a screen: the parts slide in one after the other. */
#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80062078);
#else
/* What is left: 10 words: before each func_800374C0 the original loads the picture pointer ahead of building xy, and the first branch on kind keeps a nop in its delay slot. */
void func_80062078(s32 kind, s32 step, s32 offset)
{
    Picture *picture;
    s32 y;
    s32 first;
    s32 second;
    s32 x;

    if (step < 25) {
        y = 100;
    } else if (step < 32) {
        y = 100 - (step - 25) * (60 - offset) / 7;
    } else {
        y = offset + 40;
    }
    if (kind == 0) {
        first = !(g_scratch.flags & 2) << 2;
        second = 1;
    } else {
        if (g_scratch.flags & 2) {
            second = 3;
            first = 2;
        } else {
            second = 3;
            first = 5;
            if (g_scratch.flags & 8) {
                first = D_800C9FA4 + 6;
            }
        }
    }
    func_8004045C(D_8011D64C, first, &picture);
    x = PICTURE_WIDTH(picture);
    func_8004045C(D_8011D64C, second, &picture);
    x += 8 + PICTURE_WIDTH(picture);
    x = 0xA0 - (x >> 1);
    func_8004045C(D_8011D64C, first, &picture);
    if (step < 15) {
        func_80061ED8(step, x, y, (s32)picture);
    } else {
        func_800374C0((u16)x | (y << 16), 0, (s32)picture, 2);
    }
    if (step >= 10) {
        x += 8 + PICTURE_WIDTH(picture);
        func_8004045C(D_8011D64C, second, &picture);
        if (step < 25) {
            func_80061ED8(step - 10, x, y, (s32)picture);
        } else {
            func_800374C0((u16)x | (y << 16), 0, (s32)picture, 2);
        }
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80062320);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018BC8);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018BD4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018BE0);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018BEC);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018BF8);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018C04);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018C10);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018C20);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018C2C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8006082C", D_80018C8C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80062C0C);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_800632F4);
#else
/* What is left: 2 words: in the counting loop the original loads flags before shifting 1. */
void func_800632F4(s32 player, s8 *list, s32 *values)
{
    SelectState *state = &D_800E06FC[player];
    s32 first;
    s32 left;
    s32 n;

    state->unk07 = 0;
    state->current = 0;
    D_800DE7A0 = -1;
    state->unk02 = 0;
    state->values = NULL;
    if ((s32)list == 3) {
        state->flags = (1 << state->count) - 1;
        return;
    }
    n = 0;
    state->count = 0;
    state->flags = 0;
    if ((s32)list == 0) {
        left = 7;
        first = 0;
    } else if ((s32)list == 1) {
        left = 7;
        first = 7;
    } else if ((s32)list == 2) {
        left = 14;
        first = 0;
    } else {
        state->values = state->valueStore;
        first = *list;
        left = 16;
        while (first != -1 && left-- != 0) {
            state->flags |= 1 << n;
            state->characters[n] = first;
            state->values[n] = *values;
            list++;
            state->count++;
            first = *list;
            n++;
            values++;
        }
        return;
    }
    while (left-- != 0) {
        state->flags |= 1 << n;
        state->characters[n++] = first++;
        state->count++;
    }
    if (g_scratch.flags2 & 0x2000) {
        if ((s32)list != 1) {
            state->flags |= 1 << n;
            state->characters[n] = 14;
            n++;
            state->count++;
        }
    }
    if (g_scratch.flags2 & 0x4000) {
        if ((s32)list != 0) {
            state->flags |= 1 << n;
            state->characters[n] = 15;
            state->count++;
        }
    }
}
#endif
