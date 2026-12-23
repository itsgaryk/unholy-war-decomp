#include "common.h"
#include "u_8002B57C.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002B57C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BB58);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BC74);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BF20);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BFA4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C1C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C4BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C628);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C9FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002CCB4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002CF00);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002D3B8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002D78C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002DDE0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E170);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E680);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E79C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E9B4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002ECE0);

s32 func_8002F134(Object *object)
{
    s32 index;

    if (object->unkA4.value & 1) {
        index = object->unkA4.value >> 4;
    } else {
        index = object->unkA4.array[0] >> 4;
    }
    return index & 0xFF;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002F164);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002F238);
