#include "common.h"
#include "u_8002F398.h"

s32 D_800DE71C;

void func_8002F398(s32 value)
{
    D_800DFE30[D_800DE71C++] = value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F398", func_8002F3C4);
