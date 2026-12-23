#include "common.h"
#include "u_8009D0BC.h"
#include "sdk.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D0BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D164);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D188);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D278);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D330);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D384);

/* Tells whether one of the eight sound effect voices (16 to 23) is playing. */
s32 func_8009D420(u16 channel)
{
    return SpuGetKeyStatus(1 << (channel + 16)) == SPU_ON;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D450);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D514);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D5A0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D5CC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D5EC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D60C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D65C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8009D0BC", D_8001C268);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8009D0BC", D_8001C26C);
