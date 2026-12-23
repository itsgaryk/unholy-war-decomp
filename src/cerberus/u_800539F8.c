#include "common.h"
#include "u_800539F8.h"

s32 D_800DE93C;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800539F8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800541D4);

void func_800545F8(s32 value)
{
    D_800DE93C = value;
}

/* Lowers D_800DE93C by the given amount and keeps it between 0 and 0x1000 (1.0). */
void func_80054604(s32 amount)
{
    D_800DE93C -= amount;
    if (D_800DE93C <= 0) {
        D_800DE93C = 0;
    } else if (D_800DE93C > 0x1000) {
        D_800DE93C = 0x1000;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005463C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054B58);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054C14);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054F5C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800550D8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800552C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055474);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055C3C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055D54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055E88);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056108);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056734);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056C10);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056DDC);

void func_80056FC8(Object *object)
{
    func_80056108(object, object->data);
    func_80056DDC(object, object->data);
    func_80056C10(object, object->data);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057010);

s32 func_80057278(s32 side)
{
    Object *object;
    WarriorData *data;

    if (side != -1) {
        object = func_800572CC(side);
        if (object != NULL) {
            data = object->data;
            if ((u32)(data->unk3F8 - 2) < 2) {
                return 1;
            }
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800572CC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800572F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057334);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005754C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057A3C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057E64);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800580D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058194);

void func_800582C0(Object **slots, s32 index)
{
    if (slots[index] != NULL) {
        slots[index] = NULL;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800582E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800583FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058524);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005861C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800587BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058DD8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005904C);

void func_800591BC(Object *object)
{
    WarriorData *data = object->data;

    data->side->flags &= ~8;
    func_8005904C(data->side->side);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80059208);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80059338);
