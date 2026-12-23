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
#include "u_8005242C.h"
#include "u_800386AC.h"
#include "u_8002B57C.h"
#include "u_8002F398.h"
#include "u_80034748.h"
#include "u_80083BBC.h"
#include "strategy.h"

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

/* Changes how a warrior moves for a while. Returns the frames that it takes: 0 if somebody holds
 * the warrior, or if a change of the kind 5 or 7 ends one that was there. */
static __inline__ s32 AddChange(Object *object, Object *source, s32 kind, s32 frames,
                                Attack *attack)
{
    MoverData *data;
    MoverChange *change;
    s32 i;

    if (kind == 7 || kind == 5) {
        if (object->unk4C != NULL) {
            return 0;
        }
        data = object->data;
        for (i = 0, change = data->changes; i < 20; i++, change++) {
            if (change->frames != 0 && change->kind == kind) {
                change->frames = 0;
                if (change->source != NULL) {
                    change->source->timer = 0;
                }
                frames = 0;
            }
        }
    }
    data = object->data;
    for (i = 0, change = data->changes; i < 20; i++, change++) {
        if (change->frames == 0) {
            change->kind = kind;
            change->frames = frames;
            change->amount = attack->changeAmount;
            change->source = source;
            if (source != NULL && frames == 0) {
                source->timer = 0;
            }
            break;
        }
    }
    return frames;
}

Object *func_80045404(Weapon *weapon, Object *projectile, Object *target)
{
    Attack *attack = PROJECTILE_ATTACK((ProjectileData *)projectile->data);
    Object *effect;

    if (attack->unk00_1 && target == NULL) {
        return NULL;
    }
    if (attack->damage < 0) {
        ProjectileData *data = projectile->data;

        if (data->unk21 != 0) {
            if (attack->changeFrames != 0 && target->unk93 <= 0) {
                AddChange(target, projectile, attack->kind, attack->changeFrames, attack);
            }
            return NULL;
        }
        data->unk21 = attack->unk32;
    }
    PlayWeaponSound(projectile, weapon, 1);
    if (weapon->unk46 != 0) {
        func_80032844(weapon->unk46);
    }
    effect = func_80044830(weapon, projectile, ((ProjectileData *)projectile->data)->owner, 1);
    if (target != NULL) {
        s32 frames = attack->changeFrames;

        if (frames != 0 && target->unk93 <= 0) {
            frames = AddChange(target, effect != NULL ? effect : projectile, attack->kind, frames,
                               attack) +
                     1;
        }
        if (effect != NULL && attack->unk00_1) {
            if (frames != 0) {
                effect->timer = frames;
                effect->flags &= ~0x800000;
            }
            func_80051EFC(effect, target, attack->unk00_28 ? target : NULL, !attack->unk00_25);
        }
    }
    if (effect != NULL) {
        if (weapon->unk02 == 0) {
            func_800451F4(projectile, weapon, 1);
        } else {
            /* Guess: sets key and unk06 as one word; both of them only name what fired. */
            *(s32 *)&((ProjectileData *)effect->data)->slot.key = weapon->unk02;
        }
        if (projectile->velocity.x != 0 || projectile->velocity.y != 0 ||
            projectile->velocity.z != 0) {
            effect->heading = func_8005BD64(projectile->velocity.z, projectile->velocity.x);
        } else {
            effect->heading = (projectile->heading + 0x800) & 0xFFF;
        }
        func_8009ED08(&effect->rotation, -effect->unkB8, effect->heading + 0x800);
    }
    return effect;
}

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

s32 func_80046A54(Object *object)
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

    if ((s8)func_8005C32C(data->sound, data->voice)) {
        func_8009D450(data->voice);
    }
    data->sound = NULL;
    data->voice = -1;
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

/* Plays a sound for a creature in place of the one it makes now. */
static __inline__ void PlaySummonSound(Object *object, SfxSample *wanted, s32 arg3)
{
    SfxSample *sample = wanted;
    SummonData *data = object->data;
    u32 frequency;
    s32 volume;

    if (sample != data->sound && data->sound != NULL) {
        func_80046AF8(object);
    }
    volume = 0x1000;
    if (data->voice >= 0) {
        frequency = data->frequency;
    } else {
        frequency = sample->frequency;
        frequency += func_8005BAE0() % (frequency >> 2) - (frequency >> 3);
        data->frequency = frequency;
    }
    data->sound = sample;
    data->voice = func_8005C72C(sample, volume + 0x1000, 0, frequency, &object->lastPosition,
                                data->kind->soundRange << 5, data->voice, arg3, 0);
}

/* A creature is gone: one less of its kind. */
static __inline__ void EndSummon(SummonData *data, Summon *kind)
{
    if (data->unk3D0 != 0) {
        D_8011DCC4[D_800DE8C4++] = (data->unk3D0 & 0xFFF) | 0x4000;
    }
    kind->count--;
}

void func_800473A4(Object *object)
{
    SummonData *data;
    Summon *kind;
    s32 frames;
    s32 state;
    s32 track;
    s32 last;

    if (object->unk50 == 1) {
        func_800471A0((SummonPlace *)object);
        return;
    }
    if (object->flags & 0x1000000) {
        if ((s8)func_800522EC(object, 0)) {
            ((SummonData *)object->data)->kind->count--;
        }
        return;
    }
    data = object->data;
    kind = data->kind;
    if ((g_flags & 0x80) && (func_80057278(kind->side) || func_80038850())) {
        func_80046AF8(object);
        func_800522EC(object, 10);
        return;
    }
    state = func_80050DAC(object, data, &frames);
    if (state == 1) {
        data->mover.move = kind->move;
        data->mover.unk12 = kind->unk14;
    } else if (state == -1) {
        func_800522EC(object, 10);
        return;
    }
    object->timer += frames;
    if (object->flags & 0x4000000) {
        if (object->unkA2 < 0x1000 || --object->timer == 0) {
            Object *remains;

            func_800443A4(object, func_80043604(*(Object **)&object->red));
            remains = func_800518CC(object);
            if (remains != NULL) {
                remains->lastPosition = remains->position;
                remains->unk74 = remains->unk76 = remains->unk78 = remains->unk7A = 0x500;
                remains->flags |= 0xC100504;
                *(s32 *)&remains->red = 0x808080;
                if (remains->unkC8 != NULL) {
                    remains->unkC8->flags |= NODE_VISIBLE;
                }
                remains->timer = 30;
                remains->unk91 = 11;
                remains->unk90 = 0;
                remains->unk92 = 0;
                remains->unk7C = NULL;
                remains->unkA4.value = 1;
            }
            object->nodeFlags |= NODE_DELETE;
            EndSummon(data, kind);
            return;
        }
    } else if (data->mover.unk08 >= 7) {
        func_80046AF8(object);
        if (object->timer <= 0) {
            object->timer = 15;
            if (kind->sound != NULL) {
                SfxBank *bank = kind->sound;
                SfxSample *sample = bank->count > 1 ? &bank->samples[1] : &bank->samples[0];

                PlaySummonSound(object, sample, 0);
            }
            func_8002F398(2);
            object->unk90 = 0;
            object->unk91 = 0;
            object->unk92 = 0;
            object->unk93 = 3;
            object->velocity.x = object->velocity.y = object->velocity.z = 0;
            object->flags |= 0x400000;
            EndSummon(data, kind);
            return;
        }
    }
    track = func_8002F134(object);
    last = track;
    if (track == 3 && func_8002F164(object) >= 0x1000) {
        last = -1;
    }
    if ((object->flags & 0x4020) == 0x20) {
        if (data->mover.unk04 > 0 && data->mover.unk05 == 0) {
            track = 3;
            last = -1;
        }
    } else {
        track = 1;
    }
    if (track != last) {
        func_8002F398(track);
    }
    if (kind->sound != NULL) {
        SfxSample *sample = NULL;
        SfxBank *bank;
        s32 always = kind->unk62 == 0;

        if (track != last && always) {
            func_80046AF8(object);
        }
        if (track == 1 && (data->voice >= 0 || always || func_8005BAE0() % kind->unk62 == 0)) {
            bank = kind->sound;
            sample = bank == NULL ? NULL : &bank->samples[0];
        }
        if (sample != NULL) {
            PlaySummonSound(object, sample, always);
        }
    }
}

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
    data->voice = -1;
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
            data->slot.unk08 =
                (ObjectNode *)((s32)summon->model + (s32)data->slot.unk08);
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

/* When a point that moves by delta along one axis is between low and high, as parts of the way:
 * they become the first and the last time. */
#define CROSS_AXIS(low, high, delta)                        \
    {                                                       \
        s32 old = low;                                      \
                                                            \
        if (high < 0) {                                     \
            low = -high;                                    \
            high = -old;                                    \
        } else if (low <= 0) {                              \
            if (delta < 0) {                                \
                high = -low;                                \
            }                                               \
            low = 0;                                        \
        }                                                   \
        if (delta < 0) {                                    \
            delta = -delta;                                 \
        }                                                   \
        if (delta < high) {                                 \
            high = delta;                                   \
        }                                                   \
        delta = 0x1000000 / delta;                          \
        low = FixedMul(low, delta, 12);                     \
        high = FixedMul(high, delta, 12);                   \
    }

/* The direction in which one side of a box faces: the sides are -x, x, -y, y, -z, z. */
#define SIDE_NORMAL(box, side, normal)                      \
    do {                                                    \
        if ((side) & 1) {                                   \
            (normal)->x = (box)->m[(side) >> 1][0];         \
            (normal)->y = (box)->m[(side) >> 1][1];         \
            (normal)->z = (box)->m[(side) >> 1][2];         \
        } else {                                            \
            (normal)->x = -(box)->m[(side) >> 1][0];        \
            (normal)->y = -(box)->m[(side) >> 1][1];        \
            (normal)->z = -(box)->m[(side) >> 1][2];        \
        }                                                   \
    } while (0)

#define IS_FLAT(value) ((u32)((value) + 0x80) <= 0x100)

/* Whether a sphere that has moved by step has met another one, or the box of a sound emitter. Gives
 * the part of the way at which it did. Returns 1, or for some boxes 1 + the side that it met. */
s32 func_80048364(HitSphere *sphere, Object *other, Vec3 *step, s32 *when, HitSphere *otherSphere)
{
    Vec3 to;
    Vec3 from;
    Vec3 size;
    RotMatrix box;
    s32 lowX;
    s32 highX;
    s32 lowY;
    s32 highY;
    s32 lowZ;
    s32 highZ;
    s32 deltaX;
    s32 deltaY;
    s32 deltaZ;
    s32 radius;
    s32 side;

    if (other->unk50 != 0) {
        if (other->unk50 == 3) {
            SoundEmitter *emitter = (SoundEmitter *)other;
            Vec3 offset;
            RotMatrix saved;

            size.x = emitter->unk54 << 5;
            size.y = emitter->unk56 << 5;
            size.z = emitter->unk58 << 5;
            offset.x = sphere->position.x - emitter->position.x;
            offset.y = sphere->position.y - emitter->position.y;
            offset.z = sphere->position.z - emitter->position.z;
            gte_ReadRotMatrix(&saved);
            TRANSPOSE_MATRIX(&emitter->rotation, &box);
            gte_SetRotMatrix(&box);
            ApplyRotMatrixLV((VECTOR *)&offset, (VECTOR *)&from);
            VEC_SUB(&offset, &offset, step);
            ApplyRotMatrixLV((VECTOR *)&offset, (VECTOR *)&to);
            gte_SetRotMatrix(&saved);
        } else {
            return 0;
        }
    } else {
        from.x = sphere->position.x - otherSphere->position.x;
        from.y = sphere->position.y - otherSphere->position.y;
        from.z = sphere->position.z - otherSphere->position.z;
        size.x = size.y = size.z = otherSphere->radius;
        to.x = from.x - step->x;
        to.y = from.y - step->y;
        to.z = from.z - step->z;
    }
    radius = sphere->radius;
    deltaX = -size.x - (to.x - radius);
    lowX = deltaX - radius * 2;
    highX = deltaX + size.x * 2;
    deltaX = from.x - to.x;
    if (!((lowX <= 0 && highX >= 0) || (lowX > 0 && deltaX >= lowX) ||
          (highX < 0 && deltaX <= highX))) {
        return 0;
    }
    deltaY = -size.y - (to.y - radius);
    lowY = deltaY - radius * 2;
    highY = deltaY + size.y * 2;
    deltaY = from.y - to.y;
    if (!((lowY <= 0 && highY >= 0) || (lowY > 0 && deltaY >= lowY) ||
          (highY < 0 && deltaY <= highY))) {
        return 0;
    }
    deltaZ = -size.z - (to.z - radius);
    lowZ = deltaZ - radius * 2;
    highZ = deltaZ + size.z * 2;
    deltaZ = from.z - to.z;
    if (!((lowZ <= 0 && highZ >= 0) || (lowZ > 0 && deltaZ >= lowZ) ||
          (highZ < 0 && deltaZ <= highZ))) {
        return 0;
    }
    if ((u32)(deltaX + 0x100) <= 0x200) {
        lowX = 0;
        highX = 0x1000;
    } else {
        CROSS_AXIS(lowX, highX, deltaX);
    }
    if ((u32)(deltaY + 0x100) <= 0x200) {
        lowY = 0;
    } else {
        CROSS_AXIS(lowY, highY, deltaY);
        if (lowY > lowX) {
            lowX = lowY;
        }
        if (highY < highX) {
            highX = highY;
        }
    }
    if ((u32)(deltaZ + 0x100) <= 0x200) {
        lowZ = 0;
    } else {
        CROSS_AXIS(lowZ, highZ, deltaZ);
        if (lowZ > lowX) {
            lowX = lowZ;
        }
        if (highZ < highX) {
            highX = highZ;
        }
    }
    if (lowX > highX) {
        return 0;
    }
    if (other->unk50 == 3 &&
        (((SoundEmitter *)other)->unk53 == 0x14 || ((SoundEmitter *)other)->unk53 == 0x12)) {
        if (lowX != 0) {
            if (lowX == lowY) {
                side = to.y < 0 ? 2 : 3;
            } else if (lowX == lowZ) {
                side = to.z < 0 ? 4 : 5;
            } else {
                side = to.x >= 0;
            }
        } else {
            from.x = to.x < 0 ? to.x + size.x : to.x - size.x;
            if (from.x < 0) {
                from.x = -from.x;
            }
            from.y = to.y < 0 ? to.y + size.y : to.y - size.y;
            if (from.y < 0) {
                from.y = -from.y;
            }
            from.z = to.z < 0 ? to.z + size.z : to.z - size.z;
            if (from.z < 0) {
                from.z = -from.z;
            }
            if (from.y <= from.x && from.y <= from.z) {
                side = to.y < 0 ? 2 : 3;
            } else if (from.z <= from.x && from.z <= from.y) {
                side = to.z < 0 ? 4 : 5;
            } else {
                side = to.x >= 0;
            }
            if (step->x != 0 || step->y != 0 || step->z != 0) {
                Vec3 normal;
                s32 i;

                for (i = 0; i < 6; i++) {
                    /* From here lowY is the way along the normal, and lowZ the best side. */
                    SIDE_NORMAL(&box, i, &normal);
                    lowY = VEC_DOT(step, &normal);
                    if (lowY < lowX) {
                        lowX = lowY;
                        lowZ = i;
                    }
                }
                if (lowZ != side) {
                    SIDE_NORMAL(&box, lowZ, &normal);
                    if (!IS_FLAT(normal.y)) {
                        SIDE_NORMAL(&box, side, &normal);
                        if (IS_FLAT(normal.y)) {
                            lowZ = side;
                        }
                    }
                }
                side = lowZ;
                lowX = 0;
            }
        }
        side++;
    } else {
        side = 1;
    }
    *when = lowX;
    return side;
}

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

/* Turns a corner of a face with the ground it is part of, and puts back the matrix that was in use.
 * Built like ROTATE_VECTOR in gte.h, inner loops included: without them the pointers to the two
 * matrices change places. */
#define ROTATE_CORNER(matrix, from, to, saved)                                                     \
    do {                                                                                           \
        do {                                                                                       \
            gte_ReadRotMatrix(saved);                                                              \
        } while (0);                                                                               \
        do {                                                                                       \
            gte_SetRotMatrix(matrix);                                                              \
        } while (0);                                                                               \
        gte_ldv0(from);                                                                            \
        gte_rtv0();                                                                                \
        gte_stsv(to);                                                                              \
        gte_SetRotMatrix(saved);                                                                   \
    } while (0)

/* Makes a wall over one edge of a face, as high as the object reaches, for func_80049C44. */
s8 func_8004B644(Object *object, Ground *ground, GroundFace *face, s32 edge, GroundFace *wall,
                 GroundVertex *vertices, s32 first)
{
    SVECTOR step;
    SVECTOR rotatedFrom;
    SVECTOR rotatedTo;
    RotMatrix saved;
    GroundVertex *from;
    GroundVertex *to;
    s32 a = face->vertices[edge];
    s32 b = face->vertices[(edge + 1) & 3];
    s16 fall;
    s16 height;
    s16 low;

    if (a == b) {
        return 0;
    }
    from = &ground->vertices[a];
    to = &ground->vertices[b];
    if (ground->flags & 0x12) {
        ROTATE_CORNER(&ground->rotation, from, &rotatedFrom, &saved);
        from = (GroundVertex *)&rotatedFrom;
        ROTATE_CORNER(&ground->rotation, to, &rotatedTo, &saved);
        to = (GroundVertex *)&rotatedTo;
    }
    step.vx = to->x - from->x;
    step.vy = to->y - from->y;
    step.vz = to->z - from->z;
    do {
        wall->normalX = step.vz;
        wall->normalY = 0;
        wall->normalZ = -step.vx;
    } while (0);
    func_8009D838(wall->normalX, wall->normalY, wall->normalZ);
    wall->normalX = SCRATCHPAD->normal.vx;
    wall->normalY = SCRATCHPAD->normal.vy;
    wall->normalZ = SCRATCHPAD->normal.vz;
    step.vx = 0;
    step.vy = (ground->position.y - object->position.y) >> 5;
    step.vz = 0;
    SV_ADD((SVECTOR *)&vertices[first], (SVECTOR *)to, &step);
    *(SVECTOR *)&vertices[first + 3] = *(SVECTOR *)&vertices[first];
    wall->vertices[0] = first;
    first++;
    fall = object->velocity.y >> 5;
    if (fall < 0) {
        fall = -fall;
    }
    height = fall + object->unk7A;
    SV_ADD((SVECTOR *)&vertices[first], (SVECTOR *)from, &step);
    *(SVECTOR *)&vertices[first + 1] = *(SVECTOR *)&vertices[first];
    low = ((object->lastPosition.y - object->velocity.y - object->position.y) >> 5) - height;
    vertices[first].y = vertices[first - 1].y = low;
    wall->vertices[1] = first;
    first++;
    vertices[first].y = vertices[first + 1].y = vertices[first - 1].y + (height << 1);
    wall->vertices[2] = first;
    first++;
    wall->vertices[3] = first;
    wall->distance = -((vertices[wall->vertices[0]].x * wall->normalX +
                        vertices[wall->vertices[0]].y * wall->normalY +
                        vertices[wall->vertices[0]].z * wall->normalZ) >>
                       3) &
                     ~1;
    wall->flags = FACE_ALWAYS_WALKABLE;
    return 1;
}

/* How much a face points upwards, with its ground as it stands. */
#define FACE_UP(ground, face)                                       \
    (FixedMul((face)->normalX, (ground)->rotation.m[1][0], 12)      \
     + FixedMul((face)->normalY, (ground)->rotation.m[1][1], 12)    \
     + FixedMul((face)->normalZ, (ground)->rotation.m[1][2], 12))

#define ADD_WALL(object, ground, face, edge)                                             \
    if (func_8004B644(object, ground, face, edge, wall, vertices, vertexCount)) {        \
        vertexCount += 4;                                                                \
        wall++;                                                                          \
    }

void func_8004BAA8(Object *object)
{
    s16 index;
    s32 tries;
    Ground *ground = func_8003642C(object, &index);

    if (ground == NULL) {
        return;
    }
    tries = 0;
    /* Again while it moves the object onto another face of the same ground. */
again:
    {
        GroundFace walls[16];
        GroundVertex vertices[64];
        s32 edge;
        s32 link;
        s32 other;
        GroundFace *wall;
        GroundFace *face;
        GroundFace *last;
        GroundFace *next;
        s32 vertexCount;

        face = &ground->faces[index];
        if (!(g_flags & 2) && (*face->unk00 & 1)) {
            return;
        }
        vertexCount = 0;
        wall = walls;
        edge = 3;
        last = func_800362A8(ground, face, &edge);
        for (edge = 0; edge < 4; edge++) {
            link = edge;
            next = func_800362A8(ground, face, &link);
            if (next == NULL) {
                ADD_WALL(object, ground, face, edge);
                if (last != NULL && FACE_UP(ground, last) >= 0x48) {
                    other = (edge - 1) & 3;
                    func_800362A8(ground, face, &other);
                    link = other = (other - 1) & 3;
                    if (func_800362A8(ground, last, &link) == NULL) {
                        ADD_WALL(object, ground, last, other);
                    }
                }
            } else {
                if (last == NULL && FACE_UP(ground, next) >= 0x48) {
                    link = other = (link + 1) & 3;
                    if (func_800362A8(ground, next, &link) == NULL) {
                        ADD_WALL(object, ground, next, other);
                    }
                }
                if ((g_flags & 2) && (object->flags & 0x10)) {
                    s32 way = func_8003D828(object, face, next);

                    if (way < 0 &&
                        func_8004B644(object, ground, face, edge, wall, vertices, vertexCount)) {
                        vertexCount += 4;
                        wall++;
                    } else if (way > 0) {
                        for (other = 0; other < 4; other++) {
                            GroundFace *beyond;

                            link = other;
                            beyond = func_800362A8(ground, next, &link);
                            if (beyond == NULL || func_8003D828(object, next, beyond) < 0) {
                                ADD_WALL(object, ground, next, other);
                            }
                        }
                    }
                }
            }
            last = next;
        }
        edge = wall - walls;
        if (edge == 0) {
            return;
        }
        {
            SVECTOR unk98;
            MATRIX place;
            s32 count = ground->unk56;
            GroundVertex *corners = ground->vertices;
            s32 flags;
            s8 hit;

            place = *(MATRIX *)&ground->rotation;
            ground->unk56 = vertexCount;
            ground->vertices = vertices;
            SET_IDENTITY(&ground->rotation);
            ground->position.y = object->position.y;
            unk98 = object->unk98;
            flags = ground->flags;
            ground->flags = (flags | 0x80) & ~0x12;
            hit = func_80049C44(object, ground, walls, edge);
            ground->flags = flags;
            object->unk98 = unk98;
            ground->unk56 = count;
            ground->vertices = corners;
            *(MATRIX *)&ground->rotation = place;
            if (!hit) {
                return;
            }
        }
        if (++tries < 5 && func_8003642C(object, &index) == ground) {
            goto again;
        }
    }
}

/* Whether two places are closer to each other than reach along every axis. */
#define IS_WITHIN(a, b, reach)                              \
    ((u32)((a)->x - (b)->x + (reach)) <= (reach) * 2        \
     && (u32)((a)->y - (b)->y + (reach)) <= (reach) * 2     \
     && (u32)((a)->z - (b)->z + (reach)) <= (reach) * 2)

/* Lets an object run into the props and the grounds that are near enough. */
void func_8004C084(Object *object)
{
    s32 speed;
    s32 mask;
    Prop *prop;
    Ground *ground;

    object->unk98.vx = object->unk98.vy = object->unk98.vz = 0;
    speed = func_8003524C(object->velocity.x, object->velocity.y, object->velocity.z);
    mask = 0x20;
    if (!(object->flags & 4) && !(object->nodeFlags & 4)) {
        mask = 0x21;
    }
    mask |= 0x600;
    for (prop = D_800DE988->props; prop != NULL; prop = prop->next) {
        if ((prop->flags & mask) == 0x20 && !(prop->nodeFlags & 0x81)) {
            u32 reach = (prop->radius << 5) + speed;

            if (IS_WITHIN(&object->lastPosition, &prop->position, reach) &&
                func_80048E4C(object, &prop->position, &object->velocity, prop->radius)) {
                func_80049C44(object, prop->unk56 > 0 ? (Ground *)prop : (Ground *)prop->vertices,
                              prop->faces, prop->faceCount);
            }
        }
    }
    mask &= ~0x600;
    for (ground = D_800DE988->grounds; ground != NULL; ground = ground->unk00) {
        if ((ground->flags & mask) == 0x20 && !(ground->nodeFlags & 0x81)) {
            u32 reach = (ground->radius << 5) + speed +
                        func_8003524C(ground->unk40.x, ground->unk40.y, ground->unk40.z);

            if (IS_WITHIN(&object->lastPosition, &ground->center, reach)) {
                Vec3 step;

                step.x = object->velocity.x - ground->unk40.x;
                step.y = object->velocity.y - ground->unk40.y;
                step.z = object->velocity.z - ground->unk40.z;
                if (func_80048E4C(object, &ground->center, &step, ground->radius)) {
                    func_80049C44(object, ground, ground->faces, ground->faceCount);
                }
            }
        }
    }
    if (!(object->flags & 0xC00) && object->unk92 != 0) {
        func_8004BAA8(object);
    }
}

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

void func_8004CAE8(Object *object)
{
    s32 grounded;
    Object *holder;

    if (!(object->nodeFlags & 0x21) && !(object->flags & 4)) {
        object->flags &= ~1;
    } else {
        object->flags |= 1;
        if (object->nodeFlags & NODE_DELETE) {
            return;
        }
    }
    object->unkA2 = 0x1000;
    grounded = object->flags & 0x20;
    if (object->unk90 > 0) {
        (&D_8011DCB0)[object->unk90](object);
    }
    holder = object->unk4C;
    if (holder != NULL) {
        if (holder->unk50 == 0) {
            VEC_ADD(&object->velocity, &object->unk40, &holder->velocity);
        } else {
            VEC_SUB(&object->position, &object->position, &object->unk40);
            object->velocity = object->unk40;
        }
        if (object->flags & 4) {
            object->velocity.x = object->velocity.y = object->velocity.z = 0;
        } else if (holder->flags & 1) {
            object->flags |= 1;
        }
        object->offset = object->position;
    }
    if (!grounded && !(object->flags & 0x100)) {
        Ground *ground = object->ground;

        if (ground == NULL || ground->kind == 2) {
            object->unk40.x = object->unk40.y = object->unk40.z = 0;
        } else {
            RotMatrix saved;

            ROTATE_VECTOR(&ground->rotation, &object->offset, &object->unk40, &saved);
            VEC_ADD(&object->unk40, &object->unk40, &ground->position);
            VEC_SUB(&object->unk40, &object->unk40, &object->position);
            VEC_ADD(&object->velocity, &object->velocity, &object->unk40);
        }
    }
    {
        s32 flags = object->flags;

        object->flags = flags & ~0x4000;
        if ((flags & 5) != 1 && (flags & 0x110) != 0x110) {
            VEC_ADD(&object->lastPosition, &object->lastPosition, &object->velocity);
            if (SCRATCHPAD->unkC8 != NULL) {
                s32 saved;

                USE_SCRATCH_STACK(saved);
                func_8004C084(object);
                LEAVE_SCRATCH_STACK(saved);
            } else {
                func_8004C084(object);
            }
            object->lastPosition.x -= object->velocity.x;
            object->lastPosition.y -= object->velocity.y;
            object->lastPosition.z -= object->velocity.z;
            if (object->unk92 == OBJECT_PROJECTILE && func_800437C4(object)) {
                if (object->unkA2 >= 0x1000) {
                    object->unk40.x = object->unk40.y = object->unk40.z = 0;
                } else {
                    func_8004130C(object, 0);
                    VEC_ADD(&object->velocity, &object->velocity, &object->unk40);
                }
            }
        }
    }
    VEC_ADD(&object->position, &object->position, &object->velocity);
    func_8004C7E8(object, &object->velocity);
    object->flags |= 0x2000;
}
