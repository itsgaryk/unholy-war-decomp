#include "common.h"
#include "u_80098128.h"

u16 D_800DE844;
u16 D_800DE846;
s16 D_800DE84A;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098128", func_80098128);

void func_80098248(void)
{
    D_800DE84A = 1;
    D_800DE844 = D_800C910C;
    D_800DE846 = D_800C910E;
}
