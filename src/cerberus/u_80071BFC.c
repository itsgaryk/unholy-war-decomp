#include "common.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_8005240C.h"
#include "u_80071BFC.h"

s32 func_80071BFC(void)
{
    s32 result = 0;

    if (D_8011BE5F < 0 || D_8011BE5C == 2 || (SCRATCHPAD->flags & 0x400000)) {
        result = 1;
    }
    return result;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80071C48);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800728D4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80072B54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007357C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007459C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80075334);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800758C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800766FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80076C70);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80077BC0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80077E70);

void func_80078000(Object *object, s32 side, s32 index)
{
    Object *other = D_8011BDAC[side][index];

    if (other != NULL) {
        func_80051EFC(other, object, object, 0);
    }
    other = D_8011B7B8[side][index];
    if (other != NULL) {
        func_80051EFC(other, object, object, 0);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007809C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800781D4);

void func_800782DC(void)
{
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *pos = &D_8011C1C8.state.sources[i];

        if (pos->x != -1 && D_8011BF10[i] == NULL) {
            D_8011BF10[i] = func_8003C678(pos, 0);
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007836C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007845C);

s32 func_80078604(CellRef *cell, s32 side)
{
    CellEffect *effect = D_8011C1C8.state.effects;
    s32 i;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && cell->x == effect->pos.x && cell->y == effect->pos.y && side != effect->side) {
            return effect->turns;
        }
    }
    return 0;
}

void func_8007867C(MapPos *pos, s32 side)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns == 0) {
            effect->side = side;
            effect->turns = 5;
            effect->pos = *pos;
            D_80123738[i] = func_8003C678(pos, side == 5 ? 7 : 8);
            return;
        }
    }
}

void func_8007871C(void)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && D_80123738[i] == NULL) {
            D_80123738[i] = func_8003C678(&effect->pos, effect->side == 5 ? 7 : 8);
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800787D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800788F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80078AB0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80078B78);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80071BFC", D_80018FAC);
