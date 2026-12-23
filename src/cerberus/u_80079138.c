#include "common.h"
#include "u_8003A648.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "u_800821EC.h"
#include "u_80082498.h"
#include "u_80083BBC.h"

/* Changes the health of a piece. It may lose the piece or stop at its most. */
static __inline__ void ChangeHealth(s32 side, s32 index, s32 amount)
{
    TeamUnit *unit = &D_8011C1C8.teams[side].units[index];

    unit->health += amount;
    if (unit->health <= 0) {
        func_8003DF18(unit, side, index, 1);
    } else if (unit->health > unit->maxHealth) {
        unit->health = unit->maxHealth;
    }
}

/* Whose piece stands on a cell: 1 the player's own, -1 the opponent's, 0 none. */
static __inline__ s32 GetRelation(MapPos *pos)
{
    s32 side;
    s32 unit;

    GET_CELL_OWNER(pos, &side, &unit);
    if ((u32)side < 2) {
        s32 relation = -1;

        if (D_800E090C.side == side) {
            relation = 1;
        }
        return relation;
    }
    return 0;
}

/* Fires the weapon that shows the power of the current warrior. */
static __inline__ void FirePower(void)
{
    Object *object = func_800572CC(D_8011C1C8.state.side);
    Weapon *weapon = ((WarriorData *)object->data)->side->unkB0[0];

    if (weapon != NULL) {
        WeaponSlot slot;

        slot.unk04 = 0;
        slot.weapon = weapon;
        slot.unk08 = 0;
        slot.unk0C = 0;
        slot.unk10 = 0;
        func_800449C8(object, object, &slot);
        D_800E090C.unk04 = 0;
    }
}

__inline__ void func_80079138(s32 side)
{
    Home *home = &D_8011C1C8.teams[side].home;

    if (home->pos.x != -1 && func_8003CBEC(1 - side, &home->pos) != NO_UNIT) {
        Object *object;

        func_80031220(0, 30);
        object = func_8003C678(&home->pos, 11);
        if (object != NULL) {
            object->flags |= 0x800000;
        }
        func_8005CBDC(D_800DE9B0, 21);
        home->pos.x = -1;
        func_80082498(0x80000032);
        if (home->object != NULL) {
            home->object->nodeFlags |= NODE_DELETE;
            home->object = NULL;
        }
    }
}

/* The cell of the map where the side starts from, when it has one. */
static __inline__ s8 GetHomeCell(s32 side, MapPos *pos)
{
    MapPos *from = &D_8011C5B4[side].home.pos;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

s8 func_80079224(MapPos *pos, s32 side)
{
    MapPos *from = &D_8011C5B4[side].home.pos;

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

s32 func_8007992C(s32 side)
{
    func_80079138(1 - side);
    if (func_8003DBEC(1 - side) && D_8011C1C8.teams[1 - side].home.pos.x == -1) {
        func_8003BCD0(side);
        return 1;
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079A88);

void func_80079D40(SavedMatch *slots, s32 index)
{
    SavedMatch *slot = &slots[index];
    s32 i;

    slot->state = D_8011C1C8.state;
    for (i = 0; i < 2; i++) {
        slot->teams[i].header = *(TeamHeader *)&D_8011C1C8.teams[i];
        *(UnitList *)slot->teams[i].units = *(UnitList *)D_8011C1C8.teams[i].units;
    }
    if (SCRATCHPAD->flags2 & 0x440000) {
        slot->state.side = -1;
    }
}

void func_80079E78(SaveLabel *labels, SavedMatch *slots)
{
    s32 i;

    for (i = 0; i < 4; i++, labels++, slots++) {
        if (slots->state.unk04 != 0) {
            labels->unk04 = slots->state.unk06;
            labels->unk00 = slots->state.unk04;
            if (slots->state.side < 0) {
                labels->round = -1;
            } else {
                labels->round = ((slots->state.unk02 - 1) >> 1) + 1;
            }
        } else {
            labels->unk00 = -1;
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079F08);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007ACEC);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007B420);
#else
/* What is left: the address of the home cell is copied to a saved register after the
 * first call (6 words). */
s32 func_8007B420(s32 side)
{
    MapPos *home = &D_8011C1C8.teams[side].home.pos;

    D_800DE914 = 0;
    if (home->x != -1) {
        s32 i;

        if (func_8003D2F4(home) && func_8003CBEC(side, home) == NO_UNIT &&
            func_8003CBEC(1 - side, home) == NO_UNIT) {
            D_80123E3C[D_800DE914++] = *home;
        }
        for (i = 0; i < 6; i++) {
            MapPos pos;

            pos.x = home->x + D_800C5F64[i].x;
            pos.y = home->y + D_800C5F64[i].y;
            if (func_8003D2F4(&pos) && func_8003CBEC(side, &pos) == NO_UNIT &&
                func_8003CBEC(1 - side, &pos) == NO_UNIT) {
                D_80123E3C[D_800DE914++] = pos;
            }
        }
    }
    return D_800DE914 > 0;
}
#endif

void func_8007B608(MapPos *pos, s32 amount, s32 around)
{
    s32 side;
    s32 unit;

    if (amount != 0) {
        GET_CELL_OWNER(pos, &side, &unit);
        if (side != -1) {
            ChangeHealth(side, unit, amount);
        }
    }
    if (around != 0) {
        s32 i;

        for (i = 0; i < 6; i++) {
            MapPos other;
            MapPos home;

            other.x = pos->x + D_800C5F64[i].x;
            other.y = pos->y + D_800C5F64[i].y;
            if (func_8003D2F4(&other)) {
                GET_CELL_OWNER(&other, &side, &unit);
                if (side != -1 && (around >= 0 || !func_80079224(&home, side) ||
                                   home.x != other.x || home.y != other.y)) {
                    ChangeHealth(side, unit, around);
                }
            }
        }
    }
}

__inline__ s32 func_8007B8B0(MapPos *pos)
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

s32 func_8007B93C(CellRef *to, PieceInfo *info, s32 a)
{
    s32 text = -1;

    if (GetRelation((MapPos *)to) != 0) {
        text = 3;
    } else if (func_8007B8B0((MapPos *)to)) {
        text = 0;
    } else if (func_80078604(to, a)) {
        text = 1;
    } else if (info->terrain[MAP_CELL(to)->terrain].effect == 7) {
        text = 22;
    }
    return text;
}

s32 func_8007BB18(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        s32 side;
        s32 unit;

        GET_CELL_OWNER(pos, &side, &unit);
        if ((D_8011C1C8.teams[side].units + unit)->unk02 != 0) {
            REFUSE_POWER(25);
            return 0;
        }
        return D_800E090C.cost->unk18 | 0x10000;
    }
    if (event == POWER_USE) {
        TeamUnit *unit = &D_8011C1C8.teams[1 - D_8011C1C8.state.side].units[D_800E090C.unit];

        unit->unk02 = 4;
        if (D_8011BDAC[1 - D_8011C1C8.state.side][D_800E090C.unit] == NULL) {
            D_8011BDAC[1 - D_8011C1C8.state.side][D_800E090C.unit] = func_8003C678(pos, 9);
        }
        SET_POWER_TEXT(53);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007BD8C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C0CC);

s32 func_8007C440(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->unk18 | (150 << 16);
    }
    if (event == POWER_USE) {
        s32 text;

        func_8007B608(pos, -150, 0);
        text = D_8011BF0C->character == 3 ? 55 : 64;
        SET_POWER_TEXT(text);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007C54C(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->unk18 | 0x10000;
    }
    if (event == POWER_USE) {
        TeamUnit *unit = &D_8011C1C8.teams[D_8011C1C8.state.side].units[D_800E090C.unit];

        if (unit->unk01 != 0) {
            func_8003DF18(unit, D_8011C1C8.state.side, D_800E090C.unit, 1);
            SET_POWER_TEXT(61);
            return 0;
        }
        unit->unk01 = 3;
        unit->maxHealth = (unit->maxHealth * 3 + 1) / 2;
        unit->unk0A = (unit->unk0A * 3 + 1) / 2;
        unit->health = unit->maxHealth;
        unit->unk06 = unit->unk0A;
        D_8011B7B8[D_8011C1C8.state.side][D_800E090C.unit] = func_8003C678(pos, 10);
        SET_POWER_TEXT(56);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007C740(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->unk18 | 0x10000;
    }
    if (event == POWER_USE) {
        s32 text;

        func_8007867C(pos, D_8011BF0C->character);
        text = D_8011BF0C->character == 5 ? 57 : 65;
        SET_POWER_TEXT(text);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007C858);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007CAF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007D0E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007D7DC);

s32 func_8007DB6C(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->unk18 | (250 << 16);
    }
    if (event == POWER_USE) {
        TeamUnit *unit;

        func_8007B608(pos, 250, 0);
        unit = &D_8011C1C8.teams[D_8011C1C8.state.side].units[D_800E090C.unit];
        if (unit->unk02 > 0) {
            s32 mask = ~(1 << D_800E090C.unit);

            D_8011C1C8.state.first &= mask;
            D_8011C1C8.state.second &= mask;
            unit->object->nodeFlags |= 0x40;
            unit->unk02 = 0;
            func_80077E70(unit, D_8011C1C8.state.side, D_800E090C.unit);
        }
        SET_POWER_TEXT(59);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007DD14(MapPos *from, MapPos *to, s32 range)
{
    if (to == NULL) {
        return 0;
    }
    if (from == to || func_8003D9F4(to, &D_800E090C.pos) <= range) {
        if (MAP_CELL(to)->distance == NO_DISTANCE) {
            D_8011CFEC[D_800DE9C4++] = *to;
        }
        return 0x1000;
    }
    return NO_DISTANCE;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_8007DE2C);
#else
/* What is left: the original also loads the pointer to the cost before the last line and
 * does not use it (20 words). */
void func_8007DE2C(s32 side, TeamUnit *unit)
{
    D_800E090C.index = 0;
    D_800E090C.side = side;
    D_800E090C.info = &D_800DE980[unit->character];
    D_800E090C.cost = &D_800E090C.info->special;
    func_8003C8F4(&unit->position, &D_800E090C.pos);
    D_800E090C.unit = NO_UNIT;
    D_800E090C.power = &D_800C96F0[unit->character][D_800E090C.index];
}
#endif

s8 func_8007DEF4(MapPos *pos)
{
    s32 text;

    D_800E090C.text = NO_TEXT;
    switch (D_800E090C.power->target) {
    case 2:
        if (GetRelation(pos) <= 0) {
            D_800E090C.text = 4;
        }
        break;
    case 1:
        if (GetRelation(pos) >= 0) {
            D_800E090C.text = 5;
        } else if (func_8007B8B0(pos)) {
            D_800E090C.text = 0;
        }
        break;
    case 3:
        text = func_8007B93C((CellRef *)pos, D_800E090C.info, -1);
        if (text >= 0) {
            D_800E090C.text = text;
        }
        break;
    }
    return D_800E090C.text == NO_TEXT;
}

s32 func_8007E144(MapPos *pos, s32 *cost)
{
    if (func_8007DEF4(pos)) {
        s32 result;

        D_800DE914 = -1;
        result = D_800E090C.power->handler(POWER_CHECK, pos);
        if (D_800DE914 != 0) {
            if (cost != NULL) {
                *cost = D_800E090C.cost->cost;
                if (pos != NULL && D_800E090C.cost->costPerStep != 0) {
                    *cost += D_800E090C.cost->costPerStep *
                             func_8003D9F4(pos, (CellRef *)&D_800E090C.pos);
                }
                if (*cost > D_8011C1C8.teams[D_800E090C.side].unk04) {
                    return 0;
                }
            }
            return result;
        }
    }
    return 0;
}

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
