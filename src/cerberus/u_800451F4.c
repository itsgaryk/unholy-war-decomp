#include "common.h"
#include "u_800451F4.h"
#include "u_8004D55C.h"
#include "u_800539F8.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800451F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045404);

void func_80045930(void)
{
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045938);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045B54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046A1C);

s16 func_80046A54(Object *object)
{
    SummonData *data = object->data;

    return data->kind->damage;
}

s32 func_80046A70(void)
{
    return 0x01990199;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046A7C);

s32 func_80046ABC(Summon *summon)
{
    return summon->maxCount != 0 && summon->count >= summon->maxCount;
}

s32 func_80046AE4(Object *object)
{
    SummonData *data = object->data;

    return data->unk3CC;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046AF8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046B54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046CF0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80046F0C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800471A0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800473A4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80047AC8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80047C80);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80047E24);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048040);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048090);

void func_8004822C(Summon *summon)
{
    func_8009D514(summon->sound);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048250);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800482A8);

void func_80048330(Object *object)
{
    if (object->flags & 0x200000) {
        func_800522EC(object, 10);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048364);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048E4C);
