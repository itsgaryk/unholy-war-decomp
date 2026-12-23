#include "common.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_8005242C.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"

s32 D_800DE754;
s32 D_800DE758;
Map *D_800DE958;
MapColumn *D_800DE97C;
s16 D_800DE8D8;
MapModel *D_800DE984;
s32 D_800DE9C4;
TerrainTable *D_800DE980;

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003A648);
#else
/* What is left: 35 of 46 words: the original keeps the return -1 ahead of the call; also two registers. */
s32 func_8003A648(s32 unused, s32 side, CellRef *cell)
{
    if (D_800DE980[side]
            .terrain[D_800DE97C[cell->x][cell->y + (cell->x >> 1) + (cell->x & 1)].terrain]
            .unk0
        == 7) {
        return -1;
    }
    return func_80078604(cell, side) != 0;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003A700);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003A934);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003AAE0);

void func_8003ACA0(TeamUnit *unit)
{
    Object *object = func_800518CC(D_8011B728[unit->character]);

    if (object != NULL) {
        u16 heading;

        object->flags |= 0x100;
        heading = unit->heading;
        object->targetHeading = heading;
        object->heading = heading;
        func_8009EB70(&object->rotation, heading + 0x800);
        object->position = unit->position;
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = D_800DE958->unk04 >> 5;
    }
    unit->object = object;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003AD84);

void func_8003B1B4(void)
{
    s32 side;
    s32 i;

    for (side = 0; side < 2; side++) {
        TeamUnit *unit;

        D_8011BEEC[side].timer = 0;
        for (i = 0, unit = D_8011C5B4[side].units; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0) {
                Object *object = func_800518CC(D_8011B728[unit->character]);

                if (object != NULL) {
                    u16 heading;

                    object->flags |= 0x100;
                    heading = unit->heading;
                    object->targetHeading = heading;
                    object->heading = heading;
                    func_8009EB70(&object->rotation, heading + 0x800);
                    object->position = unit->position;
                    object->lastPosition = object->position;
                    object->unk74 = object->unk76 = object->unk78 = object->unk7A =
                        (u32)D_800DE958->unk04 >> 5;
                }
                unit->object = object;
                func_80077E70(unit, side, i);
            }
        }
    }
}

void func_8003B33C(Team *team)
{
    TeamUnit *unit;
    s32 i;

    if (team->current == TEAM_UNITS || team->units[team->current].health <= 0) {
        unit = team->units;
        for (i = 0; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0) {
                break;
            }
        }
        team->current = i;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003B394);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003BCD0);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003BD04);
#else
/* What is left: one move of the second argument is scheduled after the load of D_8011BE5C, not before it. */
s32 func_8003BD04(s32 side, Vec3 *position, u16 *heading)
{
    TeamUnit *unit;

    if (D_8011BE5C == 2) {
        return 0;
    }
    unit = &D_8011C5B4[side].units[D_8011C5B4[side].current];
    *position = unit->position;
    *heading = unit->heading;
    return 1;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003BD90);

void func_8003BF1C(void)
{
    Object *object = func_800572CC(D_8011C1C9);

    if (object != NULL) {
        WarriorData *data = object->data;

        data->unk3D6 = 2;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003BF58);
#else
/* What is left: the original reads D_8011C1C9 after the pieces are stored, as in func_8003DE30. */
s32 func_8003BF58(CellRef *cell)
{
    MapPiece *pieces[2];
    MapCell *square;
    Object *warrior;
    s32 free;

    if (func_8003D2F4(cell)) {
        square = &D_800DE97C[cell->x][cell->y + (cell->x >> 1) + (cell->x & 1)];
        pieces[0] = square->pieces[0];
        pieces[1] = square->pieces[1];
        warrior = func_800572CC(D_8011C1C9);
        free = warrior == NULL || ((WarriorData *)warrior->data)->unk3D6 != 0;
        if (!free || (pieces[0]->flags & 4)) {
            return D_800DE97C[cell->x][cell->y + (cell->x >> 1) + (cell->x & 1)].unk08;
        }
    }
    return 0x7FFFF000;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003C0A8);
#else
/* What is left: registers, and when D_800DE984 is read for the last three additions. */
void func_8003C0A8(Face *face, Vec3 *centre)
{
    MapModel *model = D_800DE984;
    s32 i;

    centre->x = centre->y = centre->z = 0;
    for (i = 0; i < 4; i++) {
        centre->x += model->vertices[face->vertex[i]].x;
        centre->y += model->vertices[face->vertex[i]].y;
        centre->z += model->vertices[face->vertex[i]].z;
    }
    centre->x = centre->x >> 2 << 5;
    centre->y = centre->y >> 2 << 5;
    centre->z = centre->z >> 2 << 5;
    model = D_800DE984;
    centre->x += model->position.x;
    centre->y += model->position.y;
    centre->z += model->position.z;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003C1AC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003C4FC);

Object *func_8003C678(s32 cell, s32 index)
{
    Object *object = func_800518CC(D_8011B6F8[index]);

    if (object != NULL) {
        func_8003A700(cell, &object->position);
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = (u32)D_800DE958->unk04 >> 5;
    }
    return object;
}

s32 *func_8003C714(s32 side)
{
    if (!(g_scratch.flags & (4 << side)) || g_scratch.flags & (8 >> side)) {
        return D_8011C4F4[side];
    }
    return D_8011C4F4[1 - side];
}

s16 func_8003C768(void)
{
    return D_8011C1CC;
}

void func_8003C778(s16 value)
{
    D_8011C1CC = value;
}

/* True if the side being played has no warrior, or one that is busy. */
static __inline__ s32 IsSideBusy(void)
{
    Object *warrior = func_800572CC(D_8011C1C8.side);
    s32 busy = 0;

    if (warrior == NULL || ((WarriorData *)warrior->data)->unk3D6 != 0) {
        busy = 1;
    }
    return busy;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003C788);
#else
/* What is left: register allocation; the busy test is probably an inline function of a slightly different shape. */
s32 func_8003C788(Vec3 *position)
{
    if (IsSideBusy()) {
        Team *team = &D_8011C5B4[D_8011C1C8.side];

        if (D_8011BEEC[D_8011C1C8.side].timer != 0) {
            *position = team->units[D_8011BEEC[D_8011C1C8.side].unit].object->position;
        } else if (g_scratch.flags & 0x2000 && team->current != TEAM_UNITS) {
            *position = D_8011BF0C->position;
        } else {
            *position = D_80124780;
        }
        return 1;
    }
    return 0;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003C8F4);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003CBEC);
#else
/* What is left: the original keeps both bytes on the stack, in a way a local array does not reproduce. */
s8 func_8003CBEC(s32 side, CellRef *cell)
{
    s8 *entry = D_8011C1D4[cell->x][cell->y + (cell->x >> 1) + (cell->x & 1)];
    s32 found[2];

    found[0] = entry[0];
    found[1] = entry[1];
    if (side != found[0]) {
        return TEAM_UNITS;
    }
    return found[1];
}
#endif

s32 func_8003CC64(s32 mask, s32 side)
{
    s32 heading;

    func_8003CE9C();
    heading = func_8003CD50();
    if (mask & 1) {
        D_8011BDFE[side][0] = heading;
    }
    if (mask & 2) {
        D_8011BE12[side][0] = heading;
    }
    return heading;
}

void func_8003CCF0(void)
{
    D_8011BDFE[0][0] = D_8011BE12[0][0] = 0x1002;
    D_8011BDFE[1][0] = D_8011BE12[1][0] = 0x1002;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003CD1C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003CD50);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003CE9C);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003D2F4);
#else
/* What is left: 9 words: where the shared return 0 sits. */
__inline__ s8 func_8003D2F4(CellRef *cell)
{
    if (cell->x >= 0) {
        if (cell->x < D_800DE958->width) {
            s32 row = cell->y + (cell->x >> 1);

            if (row < D_800DE958->height - 1) {
                if (cell->x & 1 ? row >= -1 : row >= 0) {
                    return D_800DE97C[cell->x][cell->y + (cell->x >> 1) + (cell->x & 1)].terrain
                           != 0;
                }
            }
        }
        return 0;
    }
    return 0;
}
#endif

void func_8003D3C8(s32 side, s32 index)
{
    Team *team = &D_8011C5B4[side];
    TeamUnit *unit = &team->units[index];

    unit->heading = side << 11;
    func_8009EB70(&unit->object->rotation, (side << 11) + 0x800);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003D438);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003D828);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003D9F4);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003DA60);
#else
/* What is left: 8 words: the order in which the move and the team addresses are worked out, and their registers. */
void func_8003DA60(void)
{
    s32 side;

    for (side = 0; side < 2; side++) {
        Object *warrior = func_800572CC(side);
        UnitMove *move = &D_8011BEEC[side];
        Team *team = &D_8011C5B4[side];

        if (move->timer > 0) {
            TeamUnit *unit = &team->units[move->unit];

            if (unit->health > 0) {
                if (--move->timer == 0) {
                    unit->object->position = unit->position;
                } else {
                    unit->object->position.x += move->step.x;
                    unit->object->position.y += move->step.y;
                    unit->object->position.z += move->step.z;
                }
                unit->object->lastPosition = unit->object->position;
                unit->object->unk74 = unit->object->unk76 = unit->object->unk78 =
                    unit->object->unk7A = (u32)D_800DE958->unk04 >> 5;
                if (warrior != NULL) {
                    warrior->position = unit->object->position;
                }
                func_800781D4(unit->object, side, move->unit, unit);
            }
        }
    }
}
#endif

s32 func_8003DBEC(s32 side)
{
    TeamUnit *unit = D_8011C5B4[side].units;
    s32 i = TEAM_UNITS;

    do {
        i--;
        if (unit->health > 0) {
            return 0;
        }
        unit++;
    } while (i != 0);
    return 1;
}

Object *func_8003DC44(s32 index)
{
    Object *object = func_80035204(D_8011B6F8[index]);

    if (object != NULL) {
        object->flags &= ~0x800000;
    }
    return object;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003DC94);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003DE30);
#else
/* What is left: the original loads D_8011B704 only after both pieces are stored on the stack. */
void func_8003DE30(void)
{
    MapPiece *pieces[2];
    MapCell *cell;
    s32 i;

    if (D_800DE8D8 != -1) {
        cell = &D_800DE97C[D_800DE8D8][D_800DE8DA + (D_800DE8D8 >> 1) + (D_800DE8D8 & 1)];
        pieces[0] = cell->pieces[0];
        pieces[1] = cell->pieces[1];
        D_800DE8D8 = -1;
        D_8011B704[0]->nodeFlags |= NODE_VISIBLE;
        D_8011B704[1]->nodeFlags |= NODE_VISIBLE;
        for (i = 0; i < 2; i++) {
            pieces[i]->flags &= ~8;
        }
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003DF18);

void func_8003E0E8(void)
{
    D_8011BE60 = D_8011BE61 = -1;
    D_8011BE62 = 0;
    if (!(g_scratch.flags & 0x800000)) {
        func_8005904C(0);
        func_8005904C(1);
    }
    D_8011BE5C = 1;
    D_8011BE5D = 0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003E158);
#else
/* What is left: the original reloads D_8011BE8C before every use. Declaring it as an array gets to 17 words, where the store of D_8011BE88 is still ordered differently. */
void func_8003E158(void)
{
    if (D_8011BE8C != NULL) {
        if (D_8011BE88 == 0) {
            D_8011BE8C->object->flags &= ~0x100000;
        } else {
            D_8011BE8C->object->flags |= 0x100000;
            D_8011BE88 = 0;
            *(CVECTOR *)&D_8011BE8C->object->red = D_8011BE85;
        }
        D_8011BE8C = NULL;
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003E210);

void func_8003E424(s32 side, s8 other, s16 time)
{
    D_8011BE90 = side;
    D_8011BE91 = other;
    D_8011BE92 = time;
    D_8011BE94 = side == D_8011C1C9;
    if (D_8011BE94) {
        func_80057E64(side, 1);
    }
    func_80038EB0(0, 0);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003E488);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003E730);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003EAFC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003EBC8);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003F3FC);
#else
/* What is left: the original keeps the address of D_8011C1C8.side in a register across the loop setup. */
void func_8003F3FC(void)
{
    s32 i;
    TeamUnit *unit;

    func_8003DA60();
    unit = D_8011C5B4[D_8011C1C8.side].units;
    for (i = 0; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0 && unit->object != NULL) {
            if (D_8011C1C8.highlight != 0 && (D_8011C1C8.first >> i) & 1
                && (D_8011C1C8.second >> i) & 1) {
                unit->object->flags |= 0x100000;
                unit->object->red = unit->object->green = unit->object->blue = 0x3F;
            } else {
                unit->object->nodeFlags |= 0x40;
                unit->object->flags &= ~0x100000;
            }
        }
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003F524);

__inline__ s32 func_8003F6CC(void)
{
    if (g_scratch.flags & (4 << D_8011C1C9)) {
        func_800AAC54(D_800DE754, &D_800DE758);
    }
    if ((D_800DE758 & 3) == 1) {
        D_800DE758 &= ~1;
        if (D_800DE754 == 2) {
            D_800DE754 = 0;
        } else if (D_800DE754 == 1) {
            D_800DE754 = -1;
        }
    }
    return D_800DE754;
}

void func_8003F760(void)
{
    D_800DE758 |= 1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003F778);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003FB30);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003FD08);

void func_8003FF34(s32 arg0)
{
    s32 state = func_8003F6CC();

    if (arg0 != 0 && (state == 0 || (state == 2 && D_800DE9C4 == 0))) {
        func_80078F34();
        func_8003F778(&D_8011D670, func_8003FD08, arg0);
    }
}

s32 func_8004001C(void)
{
    return 0x7FFFF000;
}

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8003A648", D_800189AC);
