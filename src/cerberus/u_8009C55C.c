#include "common.h"
#include "u_8009C55C.h"
#include "u_8005CCB0.h"
#include "u_8009CC78.h"

s8 D_800DE874;
s8 D_800DE878;

s32 func_8009C55C(void)
{
    return D_800DE874 == 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009C55C", func_8009C568);

void func_8009CA70(s32 index)
{
    D_800DE874 = 1;
    D_800DE91C = index;
    D_800DE878 = 0;
    func_8009CC78(D_800DE91C++, D_800DE9A4, 0);
}
