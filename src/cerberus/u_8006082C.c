#include "common.h"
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80060898);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80061ED8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_80062078);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8006082C", func_800632F4);
