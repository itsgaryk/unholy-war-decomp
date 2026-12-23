#include "common.h"
#include "frontend_imports.h"
#include "u_8007E290.h"
#include "u_8007EC44.h"
#include "u_80079138.h"

s32 D_800DE7C8;
s32 D_800DE7CC;
s32 D_800DE98C;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007E290", func_8007E290);

s32 func_8007E9B0(s32 *out)
{
    out[0] = D_800DE7C8;
    out[1] = D_800DE7CC;
    return D_800E090E;
}

s32 func_8007E9D8(s32 arg)
{
    s32 result;

    D_800DE98C = 0;
    result = func_8007E290();
    if (result == 3) {
        if (D_8011DFB0.time != 0x2000) {
            result = 1;
            if (D_800E0910 == 0) {
                if (D_8011DFB0.time >= 0x1000) {
                    D_8011DFB0.time = 0x1000;
                } else if (D_8011DFB0.time >= 0x800) {
                    D_800E0914++;
                } else if (D_8011DFB0.time == 0) {
                    D_8011DFB0.time = 1;
                }
            } else {
                if (D_8011DFB0.time <= 0) {
                    D_8011DFB0.time = 0;
                } else if (D_8011DFB0.time == 0x1000) {
                    D_8011DFB0.time = 0xFFF;
                }
            }
            if (D_800E0924[-1](2, &D_800DE8CC) != 0) {
                D_8011DFB0.time = 0x2000;
            }
        }
    } else if (result == 2 || (arg != 0 && (D_800DDD00[D_8011C1C9] & 0x10) &&
                               !(D_800DDD08[D_8011C1C9] & 0x10))) {
        result = 2;
    }
    if (result == 3) {
        D_800E0912[0] = -1;
        D_800E0924[-1](1, &D_800DE8CC);
        if (D_800E0912[0] != -1) {
            func_80082498(D_800E0912[0] | 0x80000000);
            func_80031220(NULL, 0x1E);
        }
    }
    return result;
}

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
    Object *model = D_800DE7D8[index];

    if (model != NULL) {
        model->nodeFlags &= ~1;
    }
}

void func_8007EC0C(s32 index)
{
    Object *model = D_800DE7D8[index];

    if (model != NULL) {
        model->nodeFlags |= 1;
    }
}
