#include "common.h"
#include "u_800451F4.h"
#include "u_8005BAE0.h"
#include "gte.h"
#include "u_80040340.h"
#include "u_8004D55C.h"
#include "u_8005C068.h"
#include "u_8009D0BC.h"
#include "u_800539F8.h"
#include "u_8005A098.h"
#include "u_8005CCB0.h"
#include "u_8009CAB8.h"
#include "u_8009CC78.h"
#include "u_8009D838.h"

void func_800451F4(Object *object, Weapon *weapon, s32 part)
{
    if ((weapon->unk00 >> part) & 1) {
        func_80048040(object, weapon->parts[part]);
        PlayWeaponSound(func_80044830(weapon, object, ((ProjectileData *)object->data)->owner, 1), weapon, 1);
    } else if (weapon->unk00 & (8 << part)) {
        WeaponSlot slot;

        slot.key = 0;
        slot.weapon = weapon->parts[part];
        slot.unk08 = 0;
        slot.target = NULL;
        if (weapon->side != -1 && WEAPON_ATTACK(slot.weapon)->unk0C == 0 && !WEAPON_ATTACK(slot.weapon)->unk00_3) {
            if (WEAPON_ATTACK(slot.weapon)->unk06 & 1) {
                slot.target = func_800572CC(weapon->side);
            } else {
                slot.target = func_800572CC(1 - weapon->side);
            }
        }
        slot.unk10 = slot.unk14 = 0;
        func_800449C8(object, ((ProjectileData *)object->data)->owner, &slot);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045404);

void func_80045930(void)
{
}

void func_80045938(Object *object, Object *projectile, Vec3 *position)
{
    if (!(*(s32 *)PROJECTILE_ATTACK((ProjectileData *)projectile->data) & 0x114)) {
        ProjectileData *data;

        projectile->position = *position;
        data = projectile->data;
        data->slot.unk06 = 0;
        func_800438DC(&data->slot, 1, -1);
        data->unk22 |= 0x14;
        if (data->owner->unk50 == 0) {
            data->slot.target = data->owner;
        } else {
            data->slot.target = NULL;
            data->unk22 &= ~4;
        }
        data->slot.unk08 = 0;
        data->owner = ((ProjectileData *)object->data)->owner;
        projectile->heading = (projectile->heading + 0x800) & 0xFFF;
        func_800444A0(projectile, ((ProjectileData *)projectile->data)->slot.weapon);
        ((ProjectileData *)projectile->data)->unk100 <<= 2;
        ((ProjectileData *)projectile->data)->unkFE <<= 2;
        PlayWeaponSound(object, ((ProjectileData *)object->data)->slot.weapon, 1);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80045B54);

void func_80046A1C(void)
{
    D_8011DCBC = func_80042B1C;
    D_8011D660 = func_80040C5C;
    D_801246F0 = func_80045B54;
}

s16 func_80046A54(Object *object)
{
    SummonData *data = object->data;

    return data->kind->damage;
}

s32 func_80046A70(void)
{
    return 0x01990199;
}

Object *func_80046A7C(Object *object)
{
    SummonData *data = object->data;
    s32 side = data->kind->side;

    if (side != -1) {
        return func_800572CC(side);
    }
    return NULL;
}

s32 func_80046ABC(Summon *summon)
{
    return summon->maxCount != 0 && summon->count >= summon->maxCount;
}

s32 func_80046AE4(Object *object)
{
    SummonData *data = object->data;

    return data->unk3CC;
}

__inline__ void func_80046AF8(Object *object)
{
    SummonData *data = object->data;

    if ((s8)func_8005C32C((SfxSample *)data->unk3C8, data->unk3C4)) {
        func_8009D450(data->unk3C4);
    }
    data->unk3C8 = 0;
    data->unk3C4 = -1;
}

s32 func_80046B54(Object *object, Object *other, s32 amount)
{
    SummonData *data = object->data;

    if (amount > 0) {
        s8 type = other->unk92;
        Summon *kind = data->kind;
        Object *target = other;

        amount >>= 5;
        if (type == OBJECT_WARRIOR) {
            if (kind->side != -1 && (other == func_800572CC(kind->side) || func_80057278(1 - kind->side))) {
                return 0;
            }
            if (target->unk93 != 0) {
                return 0;
            }
            func_80043ABC(&data->slot, 1, object, target);
            if (data->unk3D4 == NULL || amount < data->unk3D8) {
                data->unk3D4 = target;
                data->unk3D8 = amount;
                return -1;
            }
            return 0;
        } else if (type == OBJECT_SUMMONED) {
            return 0;
        } else if (type == OBJECT_PROJECTILE) {
            if (func_80040A04(other, object)) {
                func_80043ABC(&data->slot, 1, object, other);
                return -1;
            }
            return 0;
        }
        return 0;
    } else {
        s32 found = func_80044278(&data->slot, 1, -amount, (Object **)other);

        if (found == 0) {
            object = data->unk3D4;
            if (object == NULL || (object->nodeFlags & 0x21)) {
                object = NULL;
            }
            *(Object **)other = object;
        }
        return found;
    }
}

static __inline__ Object *SummonOwner(Summon *summon)
{
    if (summon->side == -1) {
        return NULL;
    }
    return func_800572CC(summon->side);
}

s32 func_80046CF0(Object *object, Object *other, s32 distance)
{
    SummonData *data = object->data;

    if (distance == -2) {
        Object *target = other;

        if (other->unk92 == OBJECT_PROJECTILE) {
            if (func_80040A04(other, object)) {
                return 300 << 12;
            }
        } else if (data->mover.unk08 == 0) {
            if (other->flags & 0x10) {
                if (SummonOwner(data->kind) != target) {
                    return data->kind->unk10 << 5;
                }
            } else if (other->unk92 == OBJECT_SUMMONED) {
                return 0x3000;
            }
        }
        return -2;
    }
    if (distance == -1) {
        if (other->unk50 == 3) {
            return func_8004E0F0(object, other);
        }
        return 0;
    }
    if (other->unk50 == 3) {
        return func_8004E540(object, (SoundEmitter *)other, distance);
    }
    if (other->unk50 == 0) {
        if (other->unk92 == OBJECT_PROJECTILE) {
            if (object->flags & 0x4000000) {
                return -1;
            }
            if (func_8004349C(other, NULL) > 0) {
                func_8004DF28(data->mover.contacts, other, func_80043504(other),
                              (distance << 16) | func_80043518(other));
            }
            return 0;
        }
        if (other->unk92 == OBJECT_WARRIOR) {
            if (object->flags & 0x4000000) {
                return -1;
            }
            if ((((WarriorData *)other->data)->flags & 0x40000)
                && func_8004DF28(data->mover.contacts, other, 0, (distance << 16) | 30)) {
                return -1;
            }
            return 0;
        }
    }
    return 0;
}

/* The way to the nearest object that data has found. */
static __inline__ s32 StepToTarget(Object *object, SummonData *data, Vec3 *step)
{
    Object *target = data->unk3D4;
    s8 found = 0;

    if (target != NULL) {
        data->unk3C0 = 0;
        step->x = target->position.x - object->position.x;
        step->y = target->position.y - object->position.y;
        step->z = target->position.z - object->position.z;
        found = 1;
    }
    return found;
}

void func_80046F0C(Object *object)
{
    SummonData *data = object->data;
    Vec3 step;

    func_8004E66C(data, 1);
    step.x = step.y = step.z = 0;
    if (data->mover.totals[5] != 0 && !(object->flags & 0x4000000)) {
        object->timer = 30;
        func_80046AF8(object);
        *(s32 *)&object->red = data->mover.totals[5];
        object->flags |= 0x4000000;
    }
    if (!(object->flags & 0x4000000)) {
        func_8004E7C8(object, data);
        if (!StepToTarget(object, data, &step)) {
            if (data->unk3C0 == 0 || --data->unk3C0 == 0) {
                u32 random = func_8005BAE0();
                s16 angle = random & 0xFFF;

                data->unk3C0 = func_8005BAE0() % 150 + 60;
                if (!(random & 0x15)) {
                    step.x = step.y = step.z = 0;
                } else {
                    step.x = func_8005BC24(angle) >> 2;
                    step.y = 0;
                    step.z = func_8005BC24(0x400 - angle) >> 2;
                }
            } else {
                step = object->velocity;
                VEC_NORMALIZE(&step);
            }
        } else {
            step.y = 0;
            VEC_NORMALIZE(&step);
        }
    }
    func_8004F680(object, &step, 0);
    func_80098F48((u8 *)&data->unk3D4, 0, 4);
    func_800438DC(&data->slot, 1, -1);
}

static __inline__ Summon *FindSummon(s32 kind)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (kind == D_800DE904->unk84[i].kind) {
            return D_800DE904->unk84[i].summon;
        }
    }
    return NULL;
}

void func_800471A0(SummonPlace *place)
{
    Summon *summon;

    if ((s8)func_8005A444(&place->event, 1)) {
        switch (((place->event >> 12) & 0xF) - 1) {
        case 2:
            place->nodeFlags |= NODE_VISIBLE;
            break;
        case 3:
            place->nodeFlags &= ~5;
            break;
        }
    }
    if (!(place->nodeFlags & NODE_VISIBLE)) {
        if (g_flags & 0x7EE0) {
            return;
        }
        if (place->flags >= 0) {
            summon = FindSummon(place->what.kind);
            if (summon == NULL) {
                return;
            }
            place->what.summon = summon;
            place->flags |= 0x80000000;
        } else {
            summon = place->what.summon;
        }
        if (place->object == NULL) {
            if (place->timer == 0 || (place->timer > 0 && --place->timer == 0)) {
                place->object = func_80048040((Object *)place, summon);
            }
        } else if (place->object->nodeFlags & NODE_DELETE) {
            place->object = NULL;
            if (summon->spread == 0) {
                place->timer = -1;
            } else {
                place->timer = summon->delay + func_8005BAE0() % summon->spread;
            }
        }
    } else if (place->object != NULL) {
        place->object->nodeFlags |= NODE_DELETE;
        place->object = NULL;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_800473A4);

s32 func_80047AC8(Object *object, Vec3 *position, s32 event)
{
    if (event == 0) {
        Vec3 offset;
        RotMatrix saved;

        offset.x = func_8005BAE0() % (object->unk74 * 2) - object->unk74;
        offset.y = func_8005BAE0() % (object->unk76 * 2) - object->unk76;
        offset.z = func_8005BAE0() % (object->unk78 * 2) - object->unk78;
        offset.x <<= 5;
        offset.y <<= 5;
        offset.z <<= 5;
        do {
            gte_ReadRotMatrix(&saved);
        } while (0);
        gte_SetRotMatrix(&object->rotation);
        ApplyRotMatrixLV((VECTOR *)&offset, (VECTOR *)position);
        gte_SetRotMatrix(&saved);
        VEC_ADD(position, position, &object->position);
    }
    return 1;
}

s32 func_80047C80(void *source, Vec3 *position, s32 event)
{
    if (event == 0) {
        Vec3 offset;
        RotMatrix saved;
        Object *object = source;

        offset.y = 0;
        do {
            offset.x = (func_8005BAE0() & 1) ? -object->unk74 : (func_8005BAE0() & 2) ? object->unk74 : 0;
            offset.z = (func_8005BAE0() & 1) ? -object->unk78 : (func_8005BAE0() & 2) ? object->unk78 : 0;
        } while (offset.x == 0 && offset.z == 0);
        offset.x <<= 5;
        offset.z <<= 5;
        do {
            gte_ReadRotMatrix(&saved);
        } while (0);
        gte_SetRotMatrix(&object->rotation);
        ApplyRotMatrixLV((VECTOR *)&offset, (VECTOR *)position);
        gte_SetRotMatrix(&saved);
        position->x += object->position.x;
        position->y += object->position.y;
        position->z += object->position.z;
    }
    return 1;
}

void func_80047E24(Object *object, Object *source)
{
    SummonData *data = object->data;
    Summon *kind;

    data->unk3CC = g_time;
    func_80098F48((u8 *)&data->unk3D4, 0, 4);
    kind = data->kind;
    data->unk3C4 = -1;
    object->unk7C = kind->unk4C;
    func_8002F238(object, 0, 0);
    object->unk90 = 4;
    object->unk92 = OBJECT_SUMMONED;
    object->unk91 = 10;
    object->unk93 = 0;
    object->timer = kind->unk04;
    object->heading = object->targetHeading = func_8005BAE0() & 0xFFF;
    if (object->unkC8 != NULL) {
        object->unkC8->flags &= ~NODE_VISIBLE;
    }
    func_80098F48((u8 *)&data->mover, 0, sizeof(MoverData));
    data->mover.move = kind->move;
    data->mover.unk12 = kind->unk14;
    data->mover.unk4C = 0x1000;
    object->flags &= ~0x400000;
    if (source != NULL) {
        if (source->unk50 == 1) {
            data->unk3D0 = ((SummonPlace *)source)->event;
            func_80036D84(object, source, func_80047AC8);
        } else {
            object->position = source->position;
            object->ground = source->ground;
            object->groundIndex = source->groundIndex;
            object->flags |= source->flags & 0x8000;
            object->flags |= 0x20;
            data->mover.unk05 = 0;
            data->mover.unk04 = 0;
        }
    } else {
        func_80036D84(object, NULL, NULL);
    }
    object->spheres = NULL;
    object->lastPosition = object->position;
    object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x180;
    kind->count++;
}

Object *func_80048040(Object *source, Summon *summon)
{
    Object *object = func_800518CC(summon->model);

    if (object != NULL) {
        func_80047E24(object, source);
    }
    return object;
}

Summon *func_80048090(s32 side, s32 kind)
{
    Summon *summon = (Summon *)(D_800DE944 + func_8009CED0(D_800DE91C));
    ImageBank *bank;

    summon->side = side;
    if (func_8009CEB8(D_800DE91C + 1) > 0) {
        summon->sound = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C + 1)));
    } else {
        summon->sound = NULL;
    }
    bank = D_800DE920;
    summon->model = (Object *)(D_800DE944 + func_8009CED0(D_800DE91C + 2));
    func_8009CAF4(summon->model, bank);
    if (summon->model->data != NULL) {
        SummonData *data = summon->model->data;

        data->kind = summon;
        if (data->slot.unk08 != 0) {
            data->slot.unk08 = (s32)summon->model + data->slot.unk08;
        }
    }
    if (summon->model->unkC8 != NULL) {
        summon->model->unkC8->unk5C = summon->unk08;
        summon->model->unkC8->unk5E = summon->unk0A;
        summon->model->unkC8->unk54.word = D_8011D62C[summon->sheet].id;
    }
    func_8009CB14((s32 *)(D_800DE944 + func_8009CED0(D_800DE91C + 3)), (Model **)summon->unk4C, 4);
    D_800DE91C += 4;
    return summon;
}

void func_8004822C(Summon *summon)
{
    func_8009D514(summon->sound);
}

void func_80048250(void)
{
    D_8011D664 = func_80046CF0;
    D_8011B798 = func_80046B54;
    D_8011DCC0 = func_80046F0C;
    D_80124700 = func_800473A4;
    D_8011B780 = func_80048330;
}

void func_800482A8(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (D_800DE904->unk84[i].kind != 0) {
            D_800DE904->unk84[i].summon = func_80048090(-1, --D_800DE904->unk84[i].kind);
        }
    }
}

void func_80048330(Object *object)
{
    if (object->flags & 0x200000) {
        func_800522EC(object, 10);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80048364);

__inline__ s8 func_80048E4C(Object *object, Vec3 *position, Vec3 *step, s32 radius)
{
    Vec3 delta;
    u32 square;
    u32 before;
    u32 after;
    u32 length;
    u32 quarter;
    s32 along;

    radius += object->unk7A;
    delta.x = position->x - object->lastPosition.x;
    delta.y = position->y - object->lastPosition.y;
    delta.z = position->z - object->lastPosition.z;
    square = radius * radius;
    radius = square >> 2;
    before = VEC_DOT(&delta, &delta);
    if (before <= radius) {
        return 1;
    }
    length = VEC_DOT(step, step);
    if (length == 0) {
        return 0;
    }
    delta.x -= step->x;
    delta.y -= step->y;
    delta.z -= step->z;
    after = VEC_DOT(&delta, &delta);
    quarter = length >> 2;
    if (after <= radius) {
        return 1;
    }
    radius = square >> 4;
    before >>= 2;
    along = before - quarter;
    quarter <<= 2;
    after >>= 2;
    along -= after;
    return FixedMul(after, quarter, 12) - FixedMul(along, along, 12)
           <= FixedMul(radius, quarter, 12);
}

/* What func_80049510 found last: the object, the sphere that was hit and the one that hit it. */
Object *D_800DE764;
HitSphere *D_800DE768;
HitSphere *D_800DE76C;

void func_800490B0(Object *object, s32 when, Vec3 *push, Vec3 *place)
{
    HitSphere *hit;
    HitSphere *other;
    Vec3 way;
    s32 part;
    s32 radius;

    if (D_800DE764 == object) {
        hit = D_800DE768;
        other = D_800DE76C;
    } else {
        hit = D_800DE76C;
        other = D_800DE768;
    }
    *place = other->step;
    way.x = hit->step.x - other->step.x;
    way.y = hit->step.y - other->step.y;
    way.z = hit->step.z - other->step.z;
    VEC_SCALE(&way, &way, when, 12);
    VEC_ADD(&way, &way, &hit->position);
    way.x -= hit->step.x;
    way.y -= hit->step.y;
    way.z -= hit->step.z;
    VEC_SUB(&way, &way, &other->position);
    VEC_ADD(&way, &way, &other->step);
    radius = other->radius;
    part = FixedMul(radius, 0x40000000 / (radius + hit->radius), 18);
    way.x = FixedMul(way.x, part, 12);
    way.y = FixedMul(way.y, part, 12);
    way.z = FixedMul(way.z, part, 12);
    if (place->x != 0 || place->y != 0 || place->z != 0) {
        push->x = FixedMul(place->x, when >> 1, 12);
        push->y = FixedMul(place->y, when >> 1, 12);
        push->z = FixedMul(place->z, when >> 1, 12);
    } else {
        push->x = push->y = push->z = 0;
        func_8009D838(way.x, way.y, way.z);
        place->x = FixedMul(SCRATCHPAD->normal.vx, 0xAAA, 12);
        place->y = FixedMul(SCRATCHPAD->normal.vy, 0xAAA, 12);
        place->z = FixedMul(SCRATCHPAD->normal.vz, 0xAAA, 12);
        *place = way;
    }
    way.y = 0;
    VEC_ADD(&way, &way, &other->position);
    way.x -= other->step.x;
    way.y -= other->step.y;
    way.z -= other->step.z;
    push->x += way.x;
    push->y += way.y;
    push->z += way.z;
}

/* How far along step one of the spheres of an object first touches one of another object: a part of
 * 0x1000, or 0x1001 if they do not touch. */
s32 func_80049510(Object *object, Object *other, Vec3 *step)
{
    HitSphere *sphere = object->spheres;
    HitSphere *otherSphere;
    HitSphere *hit;
    HitSphere *otherHit;
    s32 first = 0x1001;

    if (sphere != NULL && other->spheres != NULL
        && func_80048E4C(object, &other->lastPosition, step, other->unk7A)) {
        hit = NULL;
        do {
            otherSphere = other->spheres;
            do {
                Vec3 delta;
                s32 when;

                delta.x = sphere->step.x - otherSphere->step.x;
                delta.y = sphere->step.y - otherSphere->step.y;
                delta.z = sphere->step.z - otherSphere->step.z;
                if (func_80048364(sphere, other, &delta, &when, otherSphere) && when < first) {
                    first = when;
                    hit = sphere;
                    otherHit = otherSphere;
                }
                otherSphere = otherSphere->next;
            } while (otherSphere != NULL);
            sphere = sphere->next;
        } while (sphere != NULL);
        if (hit != NULL) {
            D_800DE764 = other;
            D_800DE768 = hit;
            D_800DE76C = otherHit;
        }
    }
    return first;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80049888);
#else
/* What is left: only $s2 and $s3 are swapped (object and emitter). The two equal branches
 * on solid stand for code that has to use solid and then merge into one. */
void func_80049888(Object *object, SoundEmitter *emitter)
{
    Vec3 delta;

    delta.x = object->velocity.x - ((HitSphere *)emitter)->step.x;
    delta.y = object->velocity.y - ((HitSphere *)emitter)->step.y;
    delta.z = object->velocity.z - ((HitSphere *)emitter)->step.z;
    if (func_80048E4C(object, &emitter->position, &delta, emitter->unk5A)) {
        s32 when;
        s32 solid = 0;
        s32 hit;
        HitSphere *sphere;
        s32 first;

        if (emitter->unk53 == 0x12
            || ((u32)emitter->unk53 < 12 && ((emitter->unk52 >> 2) & 0xF) == 3)) {
            solid = 1;
        }
        if (solid) {
            first = object->unkA2 + 1;
            hit = -1;
            sphere = object->spheres;
        } else {
            first = object->unkA2 + 1;
            hit = -1;
            sphere = object->spheres;
        }
        do {
            s32 found = func_80048364(sphere, emitter, &delta, &when, NULL);

            if (found && when < first) {
                first = when;
                hit = found;
            }
            sphere = sphere->next;
        } while (sphere != NULL);
        when = first;
        if (object->unkA2 >= first
            && (&D_8011D658)[object->unk92](object, emitter, (first << 3) | hit)) {
            object->unkA2 = when;
        }
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_80049C44);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_8004B644);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_8004BAA8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_8004C084);

void func_8004C7E8(Object *object, Vec3 *step)
{
    HitSphere *sphere = object->spheres;
    Vec3 size;
    Vec3 offset;
    s8 flat;

    if (sphere == NULL) {
        object->lastPosition = object->position;
        return;
    }
    if (!(sphere->flags & 0x40)) {
        do {
            sphere->step = *step;
            VEC_ADD(&sphere->position, &sphere->position, &sphere->step);
            sphere = sphere->next;
        } while (sphere != NULL);
        VEC_ADD(&object->lastPosition, &object->lastPosition, step);
        return;
    }
    flat = 1;
    sphere->flags &= ~0x40;
    size.x = size.y = size.z = 0;
    do {
        VEC_ADD(&sphere->step, &sphere->step, step);
        VEC_ADD(&sphere->position, &sphere->position, step);
        offset.x = sphere->position.x - object->position.x;
        offset.y = sphere->position.y - object->position.y;
        offset.z = sphere->position.z - object->position.z;
        if (offset.x < 0) {
            offset.x = -offset.x;
        }
        offset.x += sphere->radius;
        if (offset.x > size.x) {
            size.x = offset.x;
        }
        if (offset.y != 0) {
            flat = 0;
            if (offset.y < 0) {
                offset.y = -offset.y;
            }
        }
        offset.y += sphere->radius;
        if (offset.y > size.y) {
            size.y = offset.y;
        }
        if (offset.z < 0) {
            offset.z = -offset.z;
        }
        offset.z += sphere->radius;
        if (offset.z > size.z) {
            size.z = offset.z;
        }
        sphere = sphere->next;
    } while (sphere != NULL);
    object->lastPosition = object->position;
    object->unk74 = size.x >> 5;
    if (!flat) {
        size.y >>= 1;
        object->lastPosition.y += size.y;
    }
    object->unk76 = size.y >> 5;
    object->unk78 = size.z >> 5;
    object->unk7A = func_8003524C(size.x, size.y, size.z) >> 5;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800451F4", func_8004CAE8);
