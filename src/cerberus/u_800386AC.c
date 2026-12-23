#include "common.h"
#include "u_800386AC.h"

s8 D_800DDCDF;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800386AC", func_800386AC);

void func_800387E8(void)
{
    D_800DDCDF = -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800386AC", func_800387F8);

s32 func_80038850(void)
{
    return D_800DDCDF != -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800386AC", func_80038864);
