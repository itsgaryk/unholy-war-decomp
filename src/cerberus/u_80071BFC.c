#include "common.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_8005240C.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "u_800821EC.h"
#include "u_80098270.h"
#include "u_8009CC78.h"

s32 func_80071BFC(void)
{
    s32 result = 0;

    if (D_8011BE5C.unk03 < 0 || D_8011BE5C.state == 2 || (SCRATCHPAD->flags & 0x400000)) {
        result = 1;
    }
    return result;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80071C48);

s32 func_800728D4(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    NodeLists *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            func_800539F8(object, 0, 0);
            func_80098F48((u8 *)own, 0, 0x2C);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = own->nodes;
                own->nodes = node;
                own->nodeCount++;
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_80071C48(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if (mover->flags & 2) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &D_8011C1C8.teams[side].units[unit];
                if (piece->unk01 == 0) {
                    s32 health = piece->health;
                    s32 damage = (u32)mover->unk2C >> 16;
                    s32 score;

                    if (health < damage) {
                        damage = health;
                    }
                    score = (((piece->maxHealth >> 1) - (health - damage)) << 12) /
                            piece->maxHealth * ((Side *)D_800DE8EC)[piece->character].unk3E;
                    if (score > 0) {
                        func_800A7FF4(mover, score);
                    }
                }
            }
        }
        break;
    }
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80072B54);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007357C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_8007459C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80075334);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800758C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_800766FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80071BFC", func_80076C70);

s32 func_80077BC0(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    NodeLists *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            func_800539F8(object, 0, 0);
            func_80098F48((u8 *)own, 0, 0x2C);
            func_80098F48((u8 *)&own->otherCount, 0, 8);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = own->nodes;
                own->nodes = node;
                own->nodeCount++;
            } else {
                node->next = own->others;
                own->others = node;
                own->otherCount++;
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_80076C70(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && !(mover->unk16 & 8)) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &D_8011C1C8.teams[side].units[unit];
                if (piece->health < piece->maxHealth && piece->unk01 == 0 && piece->unk02 <= 0) {
                    s32 score = ((piece->maxHealth - piece->health * 2) << 12) / piece->maxHealth *
                                ((Side *)D_800DE8EC)[piece->character].unk3E;

                    if (score > 0) {
                        func_800A7FF4(mover, score);
                    }
                }
            }
        }
        break;
    }
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

void func_80077E70(TeamUnit *unit, s32 side, s32 index)
{
    MapPos pos;

    func_8003C8F4(&unit->position, &pos);
    if (unit->unk02 != 0 && unit->health > 0) {
        if (D_8011BDAC[side][index] == NULL) {
            D_8011BDAC[side][index] = func_8003C678(&pos, 9);
        }
    } else if (D_8011BDAC[side][index] != NULL) {
        D_8011BDAC[side][index]->nodeFlags |= NODE_DELETE;
        D_8011BDAC[side][index] = NULL;
    }
    if (unit->unk01 != 0 && unit->health > 0) {
        if (D_8011B7B8[side][index] == NULL) {
            D_8011B7B8[side][index] = func_8003C678(&pos, 10);
        }
    } else if (D_8011B7B8[side][index] != NULL) {
        D_8011B7B8[side][index]->nodeFlags |= NODE_DELETE;
        D_8011B7B8[side][index] = NULL;
    }
}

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

void func_8007809C(TeamUnit *unit, s32 side, s32 index)
{
    Object *object = D_8011BDAC[side][index];

    if (object != NULL) {
        func_800521F4(object);
        object->position = unit->position;
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x500;
        object->nodeFlags |= 0x40;
    }
    object = D_8011B7B8[side][index];
    if (object != NULL) {
        func_800521F4(object);
        object->position = unit->position;
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x500;
        object->nodeFlags |= 0x40;
    }
}

void func_800781D4(Object *object, s32 side, s32 index, TeamUnit *unused)
{
    Object *other = D_8011BDAC[side][index];

    if (other != NULL) {
        other->position = object->position;
        other->lastPosition = other->position;
        other->unk74 = other->unk76 = other->unk78 = other->unk7A = D_800DE958->unk04 >> 5;
    }
    other = D_8011B7B8[side][index];

    if (other != NULL) {
        other->position = object->position;
        other->lastPosition = other->position;
        other->unk74 = other->unk76 = other->unk78 = other->unk7A = D_800DE958->unk04 >> 5;
    }
}

__inline__ void func_800782DC(void)
{
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *pos = &D_8011C1C8.state.sources[i];

        if (pos->x != -1 && D_8011BF10[i] == NULL) {
            D_8011BF10[i] = func_8003C678(pos, 0);
        }
    }
}

__inline__ s32 func_8007836C(s32 side)
{
    Team *team = &D_8011C1C8.teams[side];
    s32 income = team->home.pos.x != -1 ? 10 : 0;
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *pos = &D_8011C1C8.state.sources[i];

        if (pos->x != -1) {
            s32 holder = func_8003CBEC(side, pos); /* the unit, then its character */

            if (holder != NO_UNIT) {
                s32 value = 20;

                holder = team->units[holder].character;
                if (holder == 3 || holder == 10) {
                    value = 40;
                }
                income += value;
            }
        }
    }
    return income;
}

void func_8007845C(s32 side)
{
    s32 income = func_8007836C(side);

    D_8011C1C8.teams[side].unk04 += income;
    D_8011C1C8.teams[side].unk0C += income;
    func_800782DC();
}

s32 func_80078604(CellRef *cell, s32 side)
{
    CellEffect *effect = D_8011C1C8.state.effects;
    s32 i;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && cell->x == effect->pos.x && cell->y == effect->pos.y &&
            side != effect->side) {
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

__inline__ void func_8007871C(void)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && D_80123738[i] == NULL) {
            D_80123738[i] = func_8003C678(&effect->pos, effect->side == 5 ? 7 : 8);
        }
    }
}

void func_800787D0(void)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && --effect->turns == 0) {
            Object *object = D_80123738[i];

            if (object != NULL) {
                object->unk91 = 0;
                object->nodeFlags |= NODE_DELETE;
                D_80123738[i] = NULL;
            }
        }
    }
    func_8007871C();
}

void func_800788F4(void)
{
    PieceInfo *infos = D_800DE980;
    TeamUnit *unit = D_8011C1C8.teams[D_8011C1C8.state.side].units;
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0) {
            MapPos pos;
            TerrainRule *rule;

            func_8003C8F4(&unit->position, &pos);
            rule = &infos[unit->character].terrain[MAP_CELL(&pos)->terrain];
            if (rule->effect == 1) {
                unit->health -= rule->amount;
                if (unit->health <= 0) {
                    func_8003DF18(unit, D_8011C1C8.state.side, i, 1);
                }
            } else if (rule->effect == 2) {
                unit->health += rule->amount;
                if (unit->health > unit->maxHealth) {
                    unit->health = unit->maxHealth;
                }
            }
        }
    }
    func_8007845C(D_8011C1C8.state.side);
    func_800787D0();
}

void func_80078AB0(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        func_80034AA4(&D_8011CC6C[i * 4]);
        func_80034AA4(&D_8011CC6C[i * 4 + 1]);
    }
    func_800647E4();
    func_800401DC(D_8011CC6C, 42);
    FREE_SOUNDS(D_800DE9B0);
    func_800351FC(D_8011B6F8, 12);
    for (i = 12; i < 28; i++) {
        func_800582C0(D_8011B728, i - 12);
    }
}

void func_80078B78(void)
{
    s32 i;

    func_80040028(D_8011CC6C, 42, (s32)D_800DE904->unkA4);
    func_8006481C();
    for (i = 0; i < 2; i++) {
        func_80034A40(&D_8011CC6C[i * 4]);
        func_80034A40(&D_8011CC6C[i * 4 + 1]);
    }
    D_800DE980 = (PieceInfo *)(D_800DE944 + func_8009CED0(D_800DE91C++));
    D_800DE97C = (MapColumn *)(D_800DE944 + func_8009CED0(D_800DE91C++));
    D_800DE958 = (Map *)&D_800DE97C[MAP_SIZE];
    D_800DE9B0 = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C++)));
    func_8003517C(D_8011B6F8, 12, 0x2000000);
    for (i = 12; i < 28; i++) {
        func_80058194(D_8011B728, i - 12);
    }
}

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80071BFC", D_80018FAC);
