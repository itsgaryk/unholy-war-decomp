#include "common.h"
#include "u_8004CF94.h"

s32 D_800DE770;

void func_8004CF94(s32 first, s32 second)
{
    if (D_800DE770 < PAIR_LIST_LENGTH) {
        D_800E01C4[D_800DE770].first = first;
        D_800E01C4[D_800DE770].second = second;
        D_800DE770++;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004CF94", func_8004CFD8);
