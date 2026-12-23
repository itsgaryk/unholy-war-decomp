#include "common.h"
#include "u_8005BAE0.h"
#include "u_80040340.h"
#include "u_800451F4.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_8005C068.h"
#include "u_8009CAB8.h"
#include "u_8009CC78.h"
#include "gte.h"

void func_80040340(void)
{
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80040348);
#else
/* What is left: registers. */
void func_80040348(Sprite *sprite)
{
    s32 unused[8];
    s32 flags = sprite->flags;
    u32 uv0;
    u32 uv1;
    s32 width;
    s32 height;
    u32 uv2, uv3;

    if (!(flags & 0x1F400)) {
        uv0 = sprite->uv0;
        uv1 = uv0 >> 16;
        if (flags & 8) {
            u32 uv3, uv2;

            uv3 = uv1 & 0xFF;
            uv2 = uv0 & 0xFF;
            uv0 = (uv0 & ~0xFF) | uv3;
            uv1 = (uv1 & ~0xFF) | uv2;
            uv2 = uv3 - uv2;
            width = uv2 + 1;
        } else {
            width = (uv1 & 0xFF) - (uv0 & 0xFF) + 1;
        }
        if (flags & 0x10) {
            u32 uv3, uv2;

            uv3 = uv1 & 0xFF00;
            uv2 = uv0 & 0xFF00;
            uv0 = (uv0 & ~0xFF00) | uv3;
            uv1 = (uv1 & ~0xFF00) | uv2;
            uv2 = uv3 - uv2;
            height = uv2 + 0x100;
        } else {
            height = (uv1 & 0xFF00) - (uv0 & 0xFF00) + 0x100;
        }
        uv2 = (uv0 & 0xFF00) | (uv1 & 0xFF);
        uv3 = (uv1 & 0xFF00) | (uv0 & 0xFF);
        uv2 |= (flags & 0x60) << 16;
        flags = sprite->uv1;
        sprite->uv2 = uv1 | (width << 16);
        sprite->uv3 = uv3 | (height << 8);
        uv0 = (uv0 & 0xFFFF) | (flags & 0xFFFF0000);
        sprite->uv0 = uv0;
        sprite->uv1 = uv2 | (flags << 16);
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004045C);

s32 func_800407A4(Object *owner, Attack *attack, Object *target)
{
    s32 other;

    switch (target->unk92) {
    case OBJECT_WARRIOR: {
        WarriorData *data = target->data;

        if (data->mover.unk10 == 0 && data->mover.totals[10] == 0 && data->unk3F8 != 2 && data->unk3F8 != 3) {
            other = owner != target;
            if (!((attack->unk04 >> other) & 1) || (other == 1 && (data->flags & 0x40000))) {
                return ((attack->unk06 >> other) & 1) ? 1 : -1;
            }
        }
        return 0;
    }
    case OBJECT_PROJECTILE: {
        ProjectileData *data = target->data;
        Attack *shot = PROJECTILE_ATTACK(data);

        other = 0;
        if (owner->unk50 != data->owner->unk50
            || (owner != data->owner && (owner->unk50 != 1 || *(s32 *)&owner->unkB8 != *(s32 *)&data->owner->unkB8))) {
            other = 1;
        }
        if (attack->unk04 & (4 << other)) {
            return 0;
        }
        if (other != 1 && (attack->unk04 & 0x10) && attack == shot) {
            return 0;
        }
        if ((attack->unk06 & (4 << other)) && !shot->unk00_20) {
            return 1;
        }
        return -1;
    }
    case OBJECT_SUMMONED: {
        
        s32 result;

        target = func_80046A7C(target);
        if (target == NULL) {
            other = 2;
        } else {
            other = owner != target;
        }
        if (attack->unk04 & (0x20 << other)) {
            return 0;
        }
        result = -1;
        if (attack->unk06 & (0x20 << other)) {
            result = 1;
        }
        return result;
    }
    case 5:
        if (attack->unk04 & 0x100) {
            return 0;
        }
        return (attack->unk06 & 0x100) ? 1 : -1;
    }
    return 0;
}

s32 func_80040A04(Object *projectile, Object *target)
{
    ProjectileData *data = projectile->data;

    return func_800407A4(data->owner, PROJECTILE_ATTACK(data), target);
}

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

s32 func_80040AC4(Object *projectile, Object *target)
{
    s32 hit;
    ProjectileData *data;
    ProjectileData *first;

    if (target->unk92 == OBJECT_PROJECTILE && ((ProjectileData *)projectile->data)->owner == ((ProjectileData *)target->data)->owner) {
        return -2;
    }
    first = projectile->data;
    hit = func_800407A4(first->owner, PROJECTILE_ATTACK(first), target);
    if (hit != 0) {
        data = projectile->data;
        if (hit > 0 && (data->unk22 & 2)) {
            if (PROJECTILE_ATTACK(data)->unk0C != 0 || PROJECTILE_ATTACK(data)->unk00_3) {
                func_80043ABC(&data->slot, 1, projectile, target);
                if (data->slot.target != NULL) {
                    data->unk22 |= 4;
                }
            }
        }
        if (data->unk20 != 0) {
            return 0;
        }
        if (target->unk92 == OBJECT_WARRIOR || target->unk92 == OBJECT_SUMMONED) {
            if (func_8004349C(projectile, NULL) <= 0) {
                return -1;
            }
            if (!(s8)func_8004DEB4(((MoverData *)target->data)->contacts, projectile, ((ProjectileData *)projectile->data)->unk24)) {
                return 0;
            }
        }
        return -1;
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80040C5C);

void func_80041238(Object *projectile, Object *target, SVECTOR *direction)
{
    struct {
        s32 pad[4];
        RotMatrix saved;
    } s;

    gte_ReadRotMatrix(&s.saved);
    gte_SetRotMatrix(&target->rotation);
    gte_ldv0(direction);
    gte_rtv0();
    gte_stsv(((ProjectileData *)projectile->data)->unkF6);
    gte_SetRotMatrix(&s.saved);
    ((ProjectileData *)projectile->data)->unkFC = 1;
}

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

/* Sends a projectile off the way it is turned, and turns its model. */
void func_80041A2C(Object *object, Attack *attack)
{
    ProjectileData *data = object->data;
    s32 speed = !(data->unk22 & 8) ? attack->unk14 : attack->unk18;

    if (object->heading == 0x1000) {
        object->velocity.x = object->velocity.z = 0;
        object->velocity.y = FixedMul(speed, func_8005BC24(object->unkB8) >> 2, 12);
        func_8009EAA4(&object->rotation, !attack->unk00_18 ? -object->unkB8 : 0);
    } else if (!attack->unk00_5 && !(data->unk22 & 0x10)) {
        object->velocity.x = -FixedMul(speed, func_8005BC24(object->heading) >> 2, 12);
        object->velocity.z = -FixedMul(speed, func_8005BC24(0x400 - object->heading) >> 2, 12);
        func_8009ED08(&object->rotation, !attack->unk00_18 ? -object->unkB8 : 0,
                      object->heading + 0x800);
    } else {
        object->velocity.x = FixedMul(-FixedMul(speed, func_8005BC24(object->heading) >> 2, 12),
                                      func_8005BC24(0x400 - object->unkB8) >> 2, 12);
        object->velocity.y = FixedMul(speed, func_8005BC24(object->unkB8) >> 2, 12);
        object->velocity.z = FixedMul(-FixedMul(speed,
                                               func_8005BC24(0x400 - object->heading) >> 2, 12),
                                      func_8005BC24(0x400 - object->unkB8) >> 2, 12);
        func_8009ED08(&object->rotation, !attack->unk00_18 ? -object->unkB8 : 0,
                      object->heading + 0x800);
    }
}

void func_80041D00(Object *object, Attack *attack, s16 maxTurn)
{
    ProjectileData *data = object->data;
    Vec3 distance;
    s16 angle;

    if (data->unk22 & 4) {
        Object *target = data->slot.target;

        VEC_SUB(&distance, &object->position, &target->lastPosition);
        angle = func_8005BD64(distance.z, distance.x);
        if (angle != 0x1000) {
            object->heading = func_800524D0(angle, object->heading, maxTurn);
        }
        if (*(s32 *)attack & 0x28) {
            angle = func_8005BE40(-distance.y, VEC_LENGTH(&distance));
            if (angle != 0x1000) {
                object->unkB8 = func_800524D0(angle, object->unkB8, maxTurn);
            }
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80041EF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800423F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80042B1C);

Weapon *func_800430F4(s32 side, s32 kind)
{
    Weapon *weapon;
    Object *object;
    s32 i;

    if (func_8009CEB8(D_800DE91C) <= 0) {
        D_800DE91C += 2;
        return NULL;
    }
    weapon = (Weapon *)(D_800DE944 + func_8009CED0(D_800DE91C));
    if (func_8009CEB8(D_800DE91C + 1) > 0) {
        weapon->sounds = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C + 1)));
    } else {
        weapon->sounds = NULL;
    }
    weapon->unk05 = kind;
    weapon->side = side;
    D_800DE91C += 2;
    for (i = 0; i < 4; i++) {
        if (weapon->models[i] != NULL) {
            object = func_8009CBC0();
            if (object != NULL) {
                if (object->unkC8 != NULL) {
                    object->unkC8->unk5C = weapon->unk10;
                    object->unkC8->unk5E = weapon->unk12;
                    object->unkC8->unk54.word = D_8011D62C[weapon->sheet].id;
                }
                ((ProjectileData *)object->data)->slot.weapon = weapon;
                if (i == 3) {
                    object->flags |= 0x2000000;
                }
            }
            weapon->models[i] = object;
        }
    }
    for (i = 0; i < 3; i++) {
        if ((weapon->unk00 >> i) & 1) {
            weapon->parts[i] = func_80048090(side, (s32)weapon->parts[i]);
        } else if (weapon->unk00 & (8 << i)) {
            weapon->parts[i] = func_800430F4(side, (s32)weapon->parts[i]);
        }
    }
    return weapon;
}

void func_8004330C(Weapon *weapon)
{
    s32 i;

    if (weapon == NULL) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (weapon->parts[i] != NULL) {
            if ((weapon->unk00 >> i) & 1) {
                func_8004822C(weapon->parts[i]);
            } else {
                func_8004330C(weapon->parts[i]);
            }
        }
    }
    func_8009D514(weapon->sounds);
}

void func_800433AC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (D_800DE904->unk64[i].kind != 0) {
            D_800DE904->unk64[i].weapon = func_800430F4(-1, --D_800DE904->unk64[i].kind);
        }
    }
}

u8 func_80043434(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->slot.weapon->unk05;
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

s32 func_8004349C(Object *projectile, s32 *kind)
{
    ProjectileData *data = projectile->data;
    Attack *attack = PROJECTILE_ATTACK(data);

    if (kind != NULL) {
        *kind = attack->kind;
    }
    return attack->damage;
}

s32 func_800434E8(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->slot.weapon->unk0E;
}

s32 func_80043504(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->unk24;
}

u16 func_80043518(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk32;
}

__inline__ s32 func_80043548(Weapon *weapon)
{
    s32 i;

    if (weapon->unk0A > 0 && weapon->unk09 >= weapon->unk0A) {
        return 0x1400;
    }
    for (i = 0; i < 3; i++) {
        if (((weapon->unk00 >> i) & 1) && func_80046ABC((Summon *)weapon->parts[i])) {
            return 0x1400;
        }
    }
    return weapon->attacks[weapon->level].cost;
}

Weapon *func_80043604(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->slot.weapon;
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

__inline__ s32 func_8004370C(Weapon *weapon)
{
    Attack *attack = &weapon->attacks[weapon->level];

    if (weapon->unk40 == 0 && attack->unk14 != 0) {
        return 1000 << 12;
    }
    return attack->unk14 * weapon->unk40;
}

s32 func_80043764(Weapon *weapon)
{
    return weapon->attacks[weapon->level].unk14;
}

s32 func_80043788(Object *projectile)
{
    Attack *attack = PROJECTILE_ATTACK((ProjectileData *)projectile->data);

    return (attack->unk22 << 16) | (u16)attack->unk20;
}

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

void func_800438DC(WeaponSlot *slots, s32 count, u32 energy)
{
    do {
        if (slots->unk06 != 0) {
            slots->unk06--;
        }
        slots->target = NULL;
        if (slots->weapon == NULL
            || (slots->key == 0 && (slots->unk06 != 0 || energy < func_80043548(slots->weapon)))) {
            slots->unk10 = slots->unk14 = -1;
        } else {
            slots->unk14 = func_8004370C(slots->weapon);
            if (slots->unk14 == 0) {
                slots->unk14 = 0x19000;
            } else {
                slots->unk14 += 0xA000;
            }
            slots->unk10 = slots->unk14;
        }
        slots++;
    } while (--count != 0);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80043ABC);

s32 func_80044278(WeaponSlot *slot, s32 count, s32 key, Object **target)
{
    if (key != 0) {
        do {
            if (slot->key == key) {
                Object *found = slot->target;

                *target = found;
                if (found == NULL || found->nodeFlags & 0x21) {
                    *target = NULL;
                }
                break;
            }
            slot++;
            if (--count == 0) {
                key = 0;
                break;
            }
        } while (1);
    }
    return key;
}

static __inline__ SfxSample *FirstSample(SfxBank *bank)
{
    if (bank == NULL) {
        return NULL;
    }
    return &bank->samples[0];
}

void func_800442D8(Object *object, Weapon *weapon)
{
    s32 level;
    s32 pan;

    if (object != NULL && weapon->sounds != NULL) {
        func_8005C384(&object->lastPosition, weapon->soundRange, &level, &pan);
        if (level < 0x555) {
            if (level == 0) {
                pan = 5;
            }
            level = 0x555;
        }
        level = (level * D_800C9FB0) >> 12;
        if (level != 0) {
            func_8005C068(FirstSample(weapon->sounds), NULL, 0, level, pan, 2);
        }
    }
}

void func_800443A4(Object *object, Weapon *weapon)
{
    PlayWeaponSound(object, weapon, 2);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_800444A0);

Object *func_80044830(Weapon *weapon, Object *from, Object *owner, s32 index)
{
    Object *object = func_800518CC(weapon->models[index]);

    if (object != NULL) {
        object->unkC2 = index;
        ((ProjectileData *)object->data)->owner = owner;
        object->timer = 0;
        object->unk90 = 0;
        object->unk92 = 0;
        object->unk91 = 6;
        if (owner->unk50 == 0) {
            object->flags |= owner->flags & 0x8000;
        }
        object->flags |= 0x20;
        if (index != 2) {
            object->flags |= 0x800500;
        } else {
            ((ProjectileData *)object->data)->unk22 = 0;
            if (object->unkC8 != NULL) {
                object->unkC8->flags &= ~NODE_VISIBLE;
            }
        }
        if (from != NULL) {
            object->position = from->position;
            object->unkB8 = 0;
            if (from->unk50 == 1) {
                Vec3 direction;

                object->ground = NULL;
                object->groundIndex = -1;
                do {
                    direction.x = from->rotation.m[0][1];
                    direction.y = from->rotation.m[1][1];
                    direction.z = from->rotation.m[2][1];
                } while (0);
                object->heading = func_8005BC74(-direction.z, -direction.x);
            } else {
                object->ground = from->ground;
                object->groundIndex = from->groundIndex;
                object->heading = from->heading;
            }
        }
    }
    return object;
}
