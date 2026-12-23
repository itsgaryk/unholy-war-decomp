#include "common.h"
#include "u_8003A648.h"
#include "u_80079138.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079138);

/* The cell of the map where the side starts from, when it has one. */
static __inline__ s8 GetHomeCell(s32 side, MapPos *pos)
{
    MapPos *from = &D_8011C5B4[side].unk14;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

s8 func_80079224(MapPos *pos, s32 side)
{
    MapPos *from = &D_8011C5B4[side].unk14;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

Vec3 *func_80079284(s32 side)
{
    MapPos pos;

    if (GetHomeCell(side, &pos)) {
        func_8003C4FC(&pos, &D_800E08EC);
        return &D_800E08EC;
    }
    return NULL;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079318);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_800796A8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007992C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079A88);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079D40);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079E78);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079F08);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007ACEC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007B420);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007B608);

s32 func_8007B8B0(MapPos *pos)
{
    MapPos other;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (func_80079224(&other, i) != 0 && other.x == pos->x && other.y == pos->y) {
            return 1;
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007B93C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007BB18);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007BD8C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C0CC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C440);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C54C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C740);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C858);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007CAF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007D0E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007D7DC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007DB6C);

s32 func_8007DD14(MapPos *from, MapPos *to, s32 range)
{
    if (to == NULL) {
        return 0;
    }
    if (from == to || func_8003D9F4(to, &D_800E0920) <= range) {
        if (MAP_CELL(to)->distance == NO_DISTANCE) {
            D_8011CFEC[D_800DE9C4++] = *to;
        }
        return 0x1000;
    }
    return NO_DISTANCE;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007DE2C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007DEF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007E144);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FC4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FD0);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FDC);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FE8);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FF4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019000);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_8001900C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019018);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019024);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019030);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_8001903C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019048);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019054);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019060);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_800190F8);
