#include "common.h"
#include "u_800451F4.h"
#include "u_8004D55C.h"
#include "u_8005C068.h"
#include "u_8009D0BC.h"
#include "u_800539F8.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800451F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045404);

void func_80045930(void)
{
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045938);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045B54);

void func_80046A1C(void)
{
    D_8011DCBC = func_80042B1C;
    D_8011D660 = func_80040C5C;
    D_801246F0 = func_80045B54;
}

s16 func_80046A54(Object *object)
{
    SummonData *data = object->data;

    return data->kind->damage;
}

s32 func_80046A70(void)
{
    return 0x01990199;
}

Object *func_80046A7C(Object *object)
{
    SummonData *data = object->data;
    s32 side = data->kind->side;

    if (side != -1) {
        return func_800572CC(side);
    }
    return NULL;
}

s32 func_80046ABC(Summon *summon)
{
    return summon->maxCount != 0 && summon->count >= summon->maxCount;
}

s32 func_80046AE4(Object *object)
{
    SummonData *data = object->data;

    return data->unk3CC;
}

void func_80046AF8(Object *object)
{
    SummonData *data = object->data;

    if ((s8)func_8005C32C((SfxSample *)data->unk3C8, data->unk3C4)) {
        func_8009D450(data->unk3C4);
    }
    data->unk3C8 = 0;
    data->unk3C4 = -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046B54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046CF0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046F0C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800471A0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800473A4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80047AC8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80047C80);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80047E24);

Object *func_80048040(Object *source, Summon *summon)
{
    Object *object = func_800518CC(summon->model);

    if (object != NULL) {
        func_80047E24(object, source);
    }
    return object;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048090);

void func_8004822C(Summon *summon)
{
    func_8009D514((SfxBank *)summon->sound);
}

void func_80048250(void)
{
    D_8011D664 = func_80046CF0;
    D_8011B798 = func_80046B54;
    D_8011DCC0 = func_80046F0C;
    D_80124700 = func_800473A4;
    D_8011B780 = func_80048330;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800482A8);

void func_80048330(Object *object)
{
    if (object->flags & 0x200000) {
        func_800522EC(object, 10);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048364);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048E4C);
