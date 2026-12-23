#include "common.h"
#include "u_800539F8.h"

s32 D_800DE93C;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800539F8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800541D4);

void func_800545F8(s32 value)
{
    D_800DE93C = value;
}

/* Lowers D_800DE93C by the given amount and keeps it between 0 and 0x1000 (1.0). */
void func_80054604(s32 amount)
{
    D_800DE93C -= amount;
    if (D_800DE93C <= 0) {
        D_800DE93C = 0;
    } else if (D_800DE93C > 0x1000) {
        D_800DE93C = 0x1000;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005463C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054B58);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054C14);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054F5C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800550D8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800552C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055474);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055C3C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055D54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055E88);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056108);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056734);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056C10);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056DDC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056FC8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057010);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057278);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800572CC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800572F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057334);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005754C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057A3C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057E64);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800580D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058194);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800582C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800582E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800583FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058524);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005861C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800587BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058DD8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005904C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800591BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80059208);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80059338);
