#include "common.h"
#include "u_80040340.h"
#include "u_800451F4.h"
#include "u_800539F8.h"

void func_80040340(void)
{
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80040348);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004045C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800407A4);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80040A04);
#else
/* What is left: the owner is loaded one instruction early. */
void func_80040A04(Object *projectile, Object *target)
{
    ProjectileData *data = projectile->data;

    func_800407A4(data->owner, PROJECTILE_ATTACK(data), target);
}
#endif

s32 func_80040A50(Object *projectile, Object *target)
{
    ProjectileData *data = projectile->data;
    s32 i = data->hitCount;

    while (i--) {
        if (projectile->unkA2 >= data->hitTimes[i] && data->hits[i] == target) {
            return 1;
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80040AC4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80040C5C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80041238);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004130C);

void func_800419E4(Weapon *weapon, s8 level)
{
    weapon->level = level;
}

void func_800419EC(Weapon *weapon, s16 damage)
{
    weapon->attacks[weapon->level].damage = damage;
}

void func_80041A0C(Weapon *weapon, s16 cost)
{
    weapon->attacks[weapon->level].cost = cost;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80041A2C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80041D00);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80041EF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800423F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80042B1C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800430F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004330C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800433AC);

u8 func_80043434(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->weapon->unk05;
}

s16 func_80043450(Weapon *weapon)
{
    return weapon->unk40;
}

s32 func_8004345C(Weapon *weapon)
{
    return WEAPON_ATTACK(weapon)->kind;
}

Object *func_80043488(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->owner;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004349C);
#else
/* What is left: the weapon is loaded late. func_80043788 has the same problem. */
s32 func_8004349C(Object *projectile, s32 *kind)
{
    ProjectileData *data = projectile->data;
    Attack *attack = PROJECTILE_ATTACK(data);

    if (kind != NULL) {
        *kind = attack->kind;
    }
    return attack->damage;
}
#endif

s32 func_800434E8(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->weapon->unk0E;
}

s32 func_80043504(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->unk24;
}

u8 func_80043518(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk32;
}

s32 func_80043548(Weapon *weapon)
{
    s32 i;

    if (weapon->unk0A > 0 && weapon->unk09 >= weapon->unk0A) {
        return 0x1400;
    }
    for (i = 0; i < 3; i++) {
        if ((((u16)weapon->unk00 >> i) & 1) && func_80046ABC((Summon *)weapon->limits[i])) {
            return 0x1400;
        }
    }
    return weapon->attacks[weapon->level].cost;
}

Weapon *func_80043604(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->weapon;
}

s32 func_80043618(Object *object, Weapon *weapon)
{
    Attack *attack = WEAPON_ATTACK(weapon);

    if (attack->unk00_7) {
        return !(object->flags & 0x20);
    }
    if (attack->unk2E != 0) {
        return (object->flags & 0x20)
               && object->position.y - object->unkC8->position.y >= attack->unk2E << 12;
    }
    return 1;
}

s32 func_800436B0(Weapon *weapon)
{
    return WEAPON_ATTACK(weapon)->unk00_3;
}

s32 func_800436DC(Weapon *weapon)
{
    return WEAPON_ATTACK(weapon)->unk00_3 || WEAPON_ATTACK(weapon)->unk00_30;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004370C);
#else
/* What is left: one swapped pair, the shift and the load of unk40. */
s32 func_8004370C(Weapon *weapon)
{
    Attack *attack = &weapon->attacks[weapon->level];

    if (weapon->unk40 == 0 && attack->unk14 != 0) {
        return 1000 << 12;
    }
    return attack->unk14 * weapon->unk40;
}
#endif

s32 func_80043764(Weapon *weapon)
{
    return weapon->attacks[weapon->level].unk14;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80043788);
#else
/* What is left: projectile->data is kept in $v0 instead of $a0. An inline
 * function for the attack gives the same code. */
s32 func_80043788(Object *projectile)
{
    ProjectileData *data = projectile->data;
    Weapon *weapon = data->weapon;
    Attack *attack = &weapon->attacks[data->unk1C & 0xF];

    return (attack->unk22 << 16) | (u16)attack->unk20;
}
#endif

s32 func_800437C4(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk00_6;
}

s32 func_800437FC(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk00_21;
}

s32 func_80043834(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk00_22;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004386C);
#else
/* What is left: the weapon is loaded late, as in func_8004349C. An inline function taking the
 * weapon and the level leaves 3 words different, but changes include/object.h. */
s32 func_8004386C(Object *object)
{
    if (object->unk92 == OBJECT_PROJECTILE) {
        ProjectileData *data = object->data;
        Attack *attack = PROJECTILE_ATTACK(data);

        if (attack->unk00_7 && attack->unk14 == 0) {
            return attack->kind;
        }
    }
    return -1;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800438DC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80043ABC);

s32 func_80044278(ObjectLink *link, s32 count, s32 key, Object **other)
{
    if (key != 0) {
        do {
            if (link->key == key) {
                Object *found = link->other;

                *other = found;
                if (found == NULL || found->nodeFlags & 0x21) {
                    *other = NULL;
                }
                break;
            }
            link++;
            if (--count == 0) {
                key = 0;
                break;
            }
        } while (1);
    }
    return key;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800442D8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800443A4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800444A0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80044830);
