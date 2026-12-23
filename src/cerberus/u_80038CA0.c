#include "common.h"
#include "u_80038CA0.h"
#include "u_80098270.h"

s32 D_800DDCE0;
s32 D_800DDCE4;
s32 D_800DDCE8;
s32 D_800DDCEC;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80038CA0);

void func_80038E54(void)
{
    func_80098F48((u8 *)&g_scratch.unk18, 0, 0x12);
    g_scratch.unk54 = D_800DE988->unkA0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80038EB0);
#else
/* What is left: the form of FixedMul. */
void func_80038EB0(s32 x, s32 y)
{
    D_800DDCE8 = FixedMul(D_800DDCE8, x, 12);
    D_800DDCEC = FixedMul(D_800DDCEC, y, 12);
}
#endif

void func_80038EFC(s32 *a, s32 *b)
{
    *a = D_800DDCE0;
    *b = D_800DDCE4;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80038F14);

void func_80039448(Object *object, Light *light)
{
    Light *next;
    Light *previous = NULL;

    light->unk52 &= ~2;
    light->object = object;
    next = D_800DE988->lights;
    if (light->unk53 != 2) {
        while (next != NULL && next->unk53 == 2) {
            previous = next;
            next = next->next;
        }
    }
    light->next = next;
    if (previous == NULL) {
        D_800DE988->lights = light;
    } else {
        previous->next = light;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_800394C8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80039794);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80039ACC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80039D50);

void func_8003A218(Light *light, Vec3 *color)
{
    light->red = color->x <= 0 ? 0 : color->x;
    light->green = color->y <= 0 ? 0 : color->y;
    light->blue = color->z <= 0 ? 0 : color->z;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_8003A264);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_8003A394);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_8003A414);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_8003A538);
