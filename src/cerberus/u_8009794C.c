#include "common.h"
#include "u_8009794C.h"

void func_8009794C(void)
{
    func_800C150C();
    GsSetProjection_800C149C();
}

void func_80097974(u8 arg0, u8 arg1)
{
    D_800E0AFE = arg0;
    D_800E0AFF = arg1;
    D_800E0AF8[0] |= 2;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009794C", func_8009799C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009794C", func_80097AD8);
