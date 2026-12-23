#include "common.h"
#include "frontend_imports.h"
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037644);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037710);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037848);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037AD8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037EBC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_8003814C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_800383C4);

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
