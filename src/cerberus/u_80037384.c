#include "common.h"
#include "frontend_imports.h"
#include "u_80037384.h"

s32 D_800DE998;
s32 D_800DE9A8;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_80037384);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80037384", func_800374C0);

void func_80037600(s32 a, s32 value)
{
    D_800DE998 = value;
    func_8009CC78(a, value, 0);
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
