#include "common.h"
#include "frontend_imports.h"
#include "u_8007E290.h"
#include "u_8007EC44.h"

s32 D_800DE7C8;
s32 D_800DE7CC;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007E290", func_8007E290);

s32 func_8007E9B0(s32 *out)
{
    out[0] = D_800DE7C8;
    out[1] = D_800DE7CC;
    return D_800E090E;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007E290", func_8007E9D8);

s32 func_8007EBAC(s32 player)
{
    s32 buttons = 0;

    if (player == 0) {
        buttons = D_800E092C->buttons | 0x10000;
    }
    return buttons;
}

void func_8007EBD4(s32 index)
{
    Model *model = D_800DE7D8[index];

    if (model != NULL) {
        model->unk51 &= ~1;
    }
}

void func_8007EC0C(s32 index)
{
    Model *model = D_800DE7D8[index];

    if (model != NULL) {
        model->unk51 |= 1;
    }
}
