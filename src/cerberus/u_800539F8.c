#include "common.h"
#include "u_8005242C.h"
#include "u_8005CCB0.h"
#include "u_800539F8.h"
#include "u_8002F7F4.h"
#include "u_8009CC78.h"
#include "u_800386AC.h"

s32 D_800DE93C;
u8 *D_800DE774;
u8 *D_800DE778;
u8 *D_800DE8EC;

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800539F8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800541D4);

void func_800545F8(s32 value)
{
    D_800DE93C = value;
}

/* Lowers D_800DE93C by the given amount and keeps it between 0 and 0x1000 (1.0). */
void func_80054604(s32 amount)
{
    D_800DE93C -= amount;
    if (D_800DE93C <= 0) {
        D_800DE93C = 0;
    } else if (D_800DE93C > 0x1000) {
        D_800DE93C = 0x1000;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005463C);

void func_80054B58(Object *object)
{
    WarriorData *data = object->data;
    s32 i;

    ReleaseObject(&data->unk4A8);
    ReleaseObject(&data->unk4A4);
    for (i = 19; i >= 0; i--) {
        data->mover.unkC4[i * 8 + 1] = 0;
    }
    if (data->side->character == 13) {
        func_80089398(object);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054C14);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80054F5C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800550D8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800552C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055474);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055C3C);
#else
/* What is left: 7 words: the original loads g_scratch.flags before setting up the stack frame. */
__inline__ void func_80055C3C(Object *object, WarriorData *data)
{
    Object *other;
    s32 i;

    if (g_scratch.flags & 0xC06002 || D_800DE9BD != 0) {
        return;
    }
    other = func_800572CC(1 - data->side->side);
    if (other != NULL && other->unk4C == object) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (!(data->mover.input & D_800DE6BC[i])) {
            data->flags &= ~(0x10 << i);
        } else if (!(data->flags & (0x10 << i))) {
            data->flags |= 2 << i;
            if ((s16)data->side->flags & (0x100 << i)) {
                data->flags |= 0x10 << i;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055D54);
#else
/* What is left: 3 words, from the inlined func_80055C3C: g_scratch.flags is loaded one instruction later. */
void func_80055D54(Object *object)
{
    func_80055474(object, object->data);
    func_80055C3C(object, object->data);
    func_800552C4(object, object->data);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80055E88);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056108);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056734);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056C10);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80056DDC);

void func_80056FC8(Object *object)
{
    func_80056108(object, object->data);
    func_80056DDC(object, object->data);
    func_80056C10(object, object->data);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057010);

s32 func_80057278(s32 side)
{
    Object *object;
    WarriorData *data;

    if (side != -1) {
        object = func_800572CC(side);
        if (object != NULL) {
            data = object->data;
            if ((u32)(data->unk3F8 - 2) < 2) {
                return 1;
            }
        }
    }
    return 0;
}

Object *func_800572CC(s32 side)
{
    return D_800E0224[side].object;
}

void func_800572F0(s32 side, s8 character)
{
    D_800E03E4 = side;
    D_800E03E9[side] = character;
    D_800E03EB[side] = 1;
    D_800E03ED[side] = 1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057334);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005754C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057A3C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80057E64);

__inline__ void func_800580D0(s32 side)
{
    Side *fighter = &D_800E0224[side];
    s32 i;

    func_8009D514(fighter->sounds);
    for (i = 0; i < 3; i++) {
        if (fighter->weapons[i] != NULL) {
            func_8004330C(fighter->weapons[i]);
        }
    }
    if (fighter->unkAC != NULL) {
        func_8004330C(fighter->unkAC);
    }
    for (i = 0; i < 1; i++) {
        if ((&fighter->unkB0)[i] != NULL) {
            func_8004330C((&fighter->unkB0)[i]);
        }
    }
    fighter->object = NULL;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058194);

void func_800582C0(Object **slots, s32 index)
{
    if (slots[index] != NULL) {
        slots[index] = NULL;
    }
}

s32 func_800582E4(Object **fighters, s32 arg)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fighters[i] = D_800E0224[i].object;
    }
    for (i = 0; i < 2; i++) {
        if (fighters[i] != NULL) {
            break;
        }
    }
    if (i == 2) {
        return -1;
    }
    for (i = 0; i < 2; i++) {
        if (fighters[i] == NULL
            || D_800C9170[((WarriorData *)fighters[i]->data)->side->character](fighters[i], 14,
                                                                             arg) == 0) {
            return 1;
        }
    }
    return 0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800583FC);
#else
/* What is left: register allocation of side and object, and what the original does to velocity.y (it multiplies position.y by zero). */
void func_800583FC(s32 side, s16 event)
{
    Object *object = D_800E0224[side].object;
    Vec3 from;

    object->flags &= ~0x100;
    func_8003E488(object, event);
    D_800E03E7[side] = 7;
    D_800E03EB[side] = 1;
    from = object->position;
    func_80058DD8(side, 2);
    object->velocity.x = object->position.x - from.x;
    object->velocity.y = 0;
    object->velocity.z = object->position.z - from.z;
    object->position = from;
    func_80031210(0);
    object->ground = NULL;
    object->flags = (object->flags | 0x9100) & ~4;
}
#endif

s32 func_80058524(void)
{
    s32 other;

    if (D_800E03E5[0] != -1) {
        if (D_800E03EB[D_800E03E5[0]] == 0) {
            D_800E03E7[D_800E03E5[0]] = 7;
        }
        if (func_80058DD8(D_800E03E5[0], 1)) {
            other = 1 - D_800E03E5[0];
            func_80058DD8(D_800E03E5[0], 2);
            if (D_800DDD30 == 1 || D_800E03E7[other] == 8) {
                return 1;
            }
            if (g_scratch.flags & (0x400 << other)) {
                return 0;
            }
            D_800E03E5[0] = other;
        }
        return 0;
    }
    return 1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_8005861C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_800587BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80058DD8);

void func_8005904C(s32 side)
{
    if ((u8)(D_800E03E7[side] - 2) < 3) {
        while (!(s8)func_8009CDA0()) {
        }
    }
    if (D_800E0224[side].object != NULL) {
        Side *fighter = &D_800E0224[side];

        if (fighter->flags & 8) {
            fighter->flags &= ~8;
            func_8005242C(fighter->object);
        }
        func_800580D0(side);
    }
    D_800E03E7[side] = 0;
    if (D_800E03E5[0] == side) {
        D_800E03E5[0] = -1;
    }
}

void func_800591BC(Object *object)
{
    WarriorData *data = object->data;

    data->side->flags &= ~8;
    func_8005904C(data->side->side);
}

void func_80059208(void)
{
    s32 side;

    for (side = 0; side < 2; side++) {
        Side *fighter = &D_800E0224[side];
        Object *object = fighter->object;

        if (object != NULL) {
            WarriorData *data = object->data;

            if (g_scratch.flags & 0x40000) {
                func_8003A538(side, &data->health);
            }
            data->mover.unk10 = 0;
            if (func_80038850() && data->health > 0) {
                fighter->object->ground = NULL;
                if (fighter->flags & 8) {
                    fighter->flags &= ~8;
                    func_8005242C(fighter->object);
                }
            } else if (!(g_scratch.flags & 0x40000) || data->health <= 0) {
                func_8005904C(side);
            } else {
                fighter->object->ground = NULL;
            }
        }
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800539F8", func_80059338);
#else
/* What is left: the original reads and writes g_scratch.flags directly; ours keeps its address in a register. */
void func_80059338(void)
{
    D_800E03E5[0] = -1;
    D_801246E4 = func_80055E88;
    D_8011B778 = func_800541D4;
    D_8011D65C = func_80053710;
    D_8011B790 = func_800530AC;
    g_scratch.flags |= 0x80000;
    D_800DE774 = &D_800DE944[func_8009CED0(++D_800DE91C)];
    D_800DE778 = &D_800DE944[func_8009CED0(++D_800DE91C)];
    D_800DE8EC = &D_800DE944[func_8009CED0(++D_800DE91C)];
    D_800DE91C += 16;
}
#endif
