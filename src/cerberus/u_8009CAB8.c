#include "common.h"
#include "u_8009CAB8.h"
#include "u_8009A3DC.h"

s32 D_800DE870;

void func_8009CAB8(s32 arg0, s32 arg1)
{
    if (arg1 == -1) {
        arg1 = D_800DE870;
    } else {
        D_800DE870 = arg1;
    }
    func_8009B4E0(arg0, arg0, arg1);
}

void func_8009CAF4(void)
{
    func_8009B180();
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009CAB8", func_8009CB14);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009CAB8", func_8009CBC0);
