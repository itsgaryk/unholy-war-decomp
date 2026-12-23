#include "common.h"
#include "u_8002F7F4.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002F7F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002FBD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_800303A8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8003083C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030B44);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030C04);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030D60);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030EF0);

s16 func_800311E8(void)
{
    if (g_scratch.flags & 0x10) {
        return 1;
    }
    return D_800DFE58;
}

void func_80031210(s16 value)
{
    D_800DFE58 = value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031220);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031B8C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031F98);
