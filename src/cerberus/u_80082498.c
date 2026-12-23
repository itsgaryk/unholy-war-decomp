#include "common.h"
#include "u_80082498.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80082498);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80082510);

s32 func_80082598(void)
{
    s32 result = 0;

    if (SCRATCHPAD->flags & 0x20000000) {
        result = D_800E09B1 == 2;
    }
    return result;
}

s32 func_800825CC(s32 index)
{
    return D_800C9DF0[index];
}

void func_800825E8(void)
{
    SCRATCHPAD->flags &= ~0x20000000;
    SCRATCHPAD->flags2 &= ~2;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80082624);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80082724);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800829D8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80082A88);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80082D90);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_8008310C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80083788);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800837B0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80083840);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800838E8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80083920);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80083ADC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80083B68);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80083BBC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80084418);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800847C8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800856C8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80085B4C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_8008675C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800869F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800879C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80087CCC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80088050);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80088104);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_8008824C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800887C4);

void func_80089398(Object *object)
{
    if (object != NULL) {
        HeldObject *held = ((WarriorData *)object->data)->unk4C0;
        Object *other = held->object;

        if (other != NULL) {
            other->nodeFlags |= NODE_DELETE;
            held->object = NULL;
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_800893DC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80089814);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_80089A48);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_8008A8B0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_8008ABB0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80082498", func_8008AC50);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80082498", D_8001BF1C);
