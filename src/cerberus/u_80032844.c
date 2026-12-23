#include "common.h"
#include "u_80032844.h"

s16 D_800DE724;
s16 D_800DE726;

void func_80032844(s16 value)
{
    D_800DE724 = 10;
    D_800DE726 = value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80032844", func_80032858);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80032844", func_80033848);
