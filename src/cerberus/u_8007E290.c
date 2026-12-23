#include "common.h"
#include "u_80079138.h"
#include "u_8007E290.h"
#include "u_80082498.h"

s32 D_800DE7C8;
s32 D_800DE7CC;
TeamUnit *D_800DE98C;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007E290", func_8007E290);

s32 func_8007E9B0(s32 *out)
{
    out[0] = D_800DE7C8;
    out[1] = D_800DE7CC;
    return D_800E090C.unk02;
}

s32 func_8007E9D8(s32 arg)
{
    s32 result;

    D_800DE98C = NULL;
    result = func_8007E290();
    if (result == 3) {
        if (D_8011DFB0.time != 0x2000) {
            result = 1;
            if (D_800E090C.unk04 == 0) {
                if (D_8011DFB0.time >= 0x1000) {
                    D_8011DFB0.time = 0x1000;
                } else if (D_8011DFB0.time >= 0x800) {
                    D_800E090C.unk08++;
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
            if (D_800E090C.power[-1].handler(POWER_SHOW, &D_800DE8CC) != 0) {
                D_8011DFB0.time = 0x2000;
            }
        }
    } else if (result == 2 || (arg != 0 && (D_800DDD00[D_8011C1C8.state.side] & 0x10) &&
                               !(D_800DDD08[D_8011C1C8.state.side] & 0x10))) {
        result = 2;
    }
    if (result == 3) {
        D_800E090C.text = -1;
        D_800E090C.power[-1].handler(POWER_USE, &D_800DE8CC);
        if (D_800E090C.text != -1) {
            func_80082498(D_800E090C.text | 0x80000000);
            func_80031220(NULL, 0x1E);
        }
    }
    return result;
}

s32 func_8007EBAC(s32 player)
{
    s32 buttons = 0;

    if (player == 0) {
        buttons = D_800E090C.cost->unk18 | 0x10000;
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
