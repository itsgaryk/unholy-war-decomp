#include "common.h"
#include "frontend_imports.h"
#include "u_8007EC44.h"

s32 D_800DE640;
s32 D_800DE648;
s32 D_800DE680;
Target *D_800DE690;
Model *D_800DE7D8[2];
Model *D_800DE7E8;
s32 D_800DE9A0;

void func_8007EC44(s32 id)
{
    s32 sound = 0;

    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(D_8011CDD8[id], sound);
    }
    D_800DE648 = -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007ECE4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007EDC8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F0B4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F1E0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F3E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F500);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F7B0);
#else
/* What is left: the original loads D_800DE7E8 before moving $sp and splits the lui/ori of the flag
 * mask around other instructions. No C spelling tried does that. */
void func_8007F7B0(void)
{
    func_8002F238(D_800DE7E8, 0, 3);
    D_800DE9A0 = 2;
    D_800DE7E8->flags &= ~0x400000;
    func_8005CBDC(D_800DE8E0, 4, D_800DE7E8);
    if (D_800DE690 != NULL) {
        D_800DE7E8->unk38 = 0;
        D_800DE7E8->unk34 = (D_800DE690->x << 12) / 10;
        D_800DE7E8->unk3C = (D_800DE690->z << 12) / 10;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F868);
#else
/* What is left: the original loads D_800DE7E8 before moving $sp and splits the lui/ori of the flag
 * mask around other instructions. No C spelling tried does that. */
void func_8007F868(void)
{
    D_800DE9A0 = 0;
    D_800DE7E8->flags &= ~0x400000;
    func_8002F238(D_800DE7E8, 0, 0);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007F8A8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FA38);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FB5C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FD24);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_8007FEC4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081688);

void func_8008199C(void)
{
    if (D_800DE9A0 == 2) {
        D_800DE9A0 = 3;
        D_800DE7E8->flags |= 0x400000;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_800819D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081B7C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081C60);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_800192FC);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_80019320);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001933C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001935C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001937C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001938C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8007EC44", D_8001939C);
