#include "common.h"
#include "u_80078CD4.h"
#include "frontend_imports.h"

s32 D_800DE8D4;
s32 D_800DE978;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80078CD4", func_80078CD4);

void func_80078F34(void)
{
    CellRef ref;
    s32 x;
    s32 y;
    s32 i;

    if (D_800DE9C4 != 0) {
        D_800DE9C4 = 0;
        for (x = 0; x < D_800DE958->width; x++) {
            for (y = 0; y < D_800DE958->height; y++) {
                ref.x = x;
                ref.y = y - (x >> 1) - (x & 1);
                if (func_8003D2F4(&ref) != 0) {
                    GET_CELL_FACES(ref.x, ref.y, ref.faces);
                    for (i = 0; i < 2; i++) {
                        ref.faces[i]->flags &= ~6;
                    }
                }
            }
        }
    }
}

void func_800790B0(void)
{
    s32 pulse;
    s32 level;

    if (D_800DE9C4 != 0) {
        pulse = func_8005EA70(&D_800DE7BC) + 0x7F;
        D_800DE978 = ((u8)pulse << 16) | ((u8)pulse << 8) | pulse;
        level = (u8)D_800DE8D4;
        if (level >= 0x40) {
            level -= 9;
            if (level < 0x3F) {
                level = 0x3F;
            }
            D_800DE8D4 = ((u8)level << 16) | ((u8)level << 8) | level;
        }
    }
}
