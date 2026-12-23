#include "common.h"
#include "frontend_imports.h"
#include "system_scratch.h"
#include "u_80098270.h"
#include "u_80099C40.h"
#include "u_8009CC78.h"
#include "u_80037384.h"

s32 D_800DE994;
s32 D_800DE998;
s32 D_800DE9A8;

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037384);
#else
/* What is left: the original's frame has 8 more bytes of outgoing-argument space than this
 * gives (s0 saved at sp+0x18, not sp+0x10), and loads 0x80000000 earlier. */
void func_80037384(s32 xy, s32 a, s32 b, s32 c)
{
    s32 colour = D_800DE994;

    if (colour < 0) {
        D_800DE994 = ((((((colour >> 16) & 0xFF) * 0x333) >> 10) & 0xFF) << 16) |
                     (((u32)(((colour >> 8) & 0xFF) * 0x333) >> 2) & 0xFF00) |
                     (((colour & 0xFF) * 0xCCC) >> 12) | 0x80000000;
    } else {
        D_800DE994 = 0x80404040;
    }
    func_800986F0(((xy - 1) & 0xFFFF) | (((xy >> 16) + 1) << 16), a, (b & 3) | 0xC, c);
    D_800DE994 = colour;
    func_800986F0(xy, a, b, c);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_800374C0);
#else
/* What is left: the original's frame has 8 more bytes of outgoing-argument space than this
 * gives (s0 saved at sp+0x18, not sp+0x10), and loads 0x80000000 earlier. */
void func_800374C0(s32 xy, s32 a, s32 b, s32 c)
{
    s32 colour = D_800DE994;

    if (colour < 0) {
        D_800DE994 = ((((((colour >> 16) & 0xFF) * 0x333) >> 10) & 0xFF) << 16) |
                     (((u32)(((colour >> 8) & 0xFF) * 0x333) >> 2) & 0xFF00) |
                     (((colour & 0xFF) * 0xCCC) >> 12) | 0x80000000;
    } else {
        D_800DE994 = 0x80404040;
    }
    func_80098270(((xy - 1) & 0xFFFF) | (((xy >> 16) + 1) << 16), a, b, (c & ~7) | 3);
    D_800DE994 = colour;
    func_80098270(xy, a, b, c);
}
#endif

void func_80037600(s32 a, s32 value)
{
    D_800DE998 = value;
    func_8009CC78(a, (void *)value, 0);
}

void func_80037624(void)
{
    if (D_800DE998 != 0) {
        D_800DE998 = 0;
    }
    D_800DE9A8 = 0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037644);
#else
/* What is left: the original keeps neither 0x30000 nor 0x20000 in a saved register across
 * the loop; this hoists one of them. */
void func_80037644(s32 a, s32 b)
{
    u32 now = SCRATCH->timerTicks;
    s32 remaining = 15;
    s32 i = 14;
    s32 grey = 0xEEE;

    for (; i >= 0; i--) {
        func_800992E4();
        func_8009978C(a);
        if (i != 0) {
            if (b == 0) {
                func_80098B2C(0, 0xF00140, grey | 0x30000, 0xFFFFFF);
            } else {
                func_80098B2C(0, 0xF00140, grey | 0x20000, 0xFFFFFF);
            }
        }
        func_800993E4();
        grey -= 0x111;
        now = func_80099E38(now, &remaining);
    }
}
#endif

void func_80037710(s32 colour)
{
    u32 now = SCRATCH->timerTicks;
    s32 remaining = 15;
    s32 i = 15;
    s32 grey = 0x111;

    func_8005CA00();
    for (; i != 0; i--) {
        func_800992E4();
        if (colour == 0) {
            goto whole;
        }
        if (colour == 0xFFFFFF) {
        whole:
            func_80099834(0x1000);
            if (colour == 0) {
                func_80098B2C(0, 0xF00140, grey | 0x30000, 0xFFFFFF);
            } else {
                func_80098B2C(0, 0xF00140, grey | 0x20000, 0xFFFFFF);
            }
        } else {
            func_80098B2C(0, 0xF00140, grey | 0x30000, ~colour | 0xFFFFFF);
            func_80098B2C(0, 0xF00140, grey | 0x20000, colour);
        }
        grey += 0x111;
        func_800993E4();
        if (grey > 0x1000) {
            grey = 0x1000;
        }
        now = func_80099E38(now, &remaining);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037848);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037AD8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037EBC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_8003814C);

/* Turns ASCII into the two-byte codes of the console's font, high byte first. */
void func_800383C4(u8 *in, u16 *out, s32 length)
{
    s32 code;
    s32 c;
    s32 base;
    s32 range;

    while ((code = *in++) != 0) {
        length--;
        c = code;
        if ((u32)(code - 0x20) >= 0x5F) {
            code = 0;
        } else {
            base = 0;
            if (code < 0x30) {
                base = 1;
            } else if (code < 0x3A) {
                range = 0;
            } else if (code < 0x41) {
                base = 0xB;
            } else if (code < 0x5B) {
                range = 1;
            } else if (code < 0x61) {
                base = 0x25;
            } else if (code < 0x7B) {
                range = 2;
            } else if (code < 0x7F) {
                base = 0x3F;
            }
            if (base != 0) {
                s32 first = base + 0x1F;

                code = D_800C5DD0[c - first];
            } else {
                code = D_800C5DC4[range].code + c - D_800C5DC4[range].first;
            }
        }
        *out++ = ((u32)(code & 0xFF00) >> 8) | ((code & 0xFF) << 8);
    }
    while (length-- != 0) {
        *out++ = 0;
    }
}

s32 func_80038504(s32 key)
{
    u32 i;

    for (i = 0; i < 28; i++) {
        if (key == D_800C5E14[i].key) {
            return D_800C5E14[i].value;
        }
    }
    return D_800C5E14[0].value;
}
