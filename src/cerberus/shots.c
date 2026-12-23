#include "common.h"
#include "shots.h"
#include "random_trig.h"
#include "gte.h"
#include "weapons.h"
#include "object_update.h"
#include "sfx_queue.h"
#include "sound_memory.h"
#include "u_800539F8.h"
#include "game_turn.h"
#include "u_8005CCB0.h"
#include "object_load.h"
#include "package_file.h"
#include "u_8009D838.h"
#include "fighters.h"
#include "u_800386AC.h"
#include "computer_fighter.h"
#include "animation.h"
#include "u_80034748.h"
#include "u_80083BBC.h"
#include "strategy.h"
#include "map_powers.h"

void FireWeaponPart(Object *object, Weapon *weapon, s32 part)
{
    if ((weapon->unk00 >> part) & 1) {
        CreateSummon(object, weapon->parts[part]);
        PlayWeaponSound(CreateShot(weapon, object, ((ProjectileData *)object->data)->owner, 1), weapon, 1);
    } else if (weapon->unk00 & (8 << part)) {
        WeaponSlot slot;

        slot.key = 0;
        slot.weapon = weapon->parts[part];
        slot.unk08 = 0;
        slot.target = NULL;
        if (weapon->side != -1 && WEAPON_ATTACK(slot.weapon)->unk0C == 0 && !WEAPON_ATTACK(slot.weapon)->unk00_3) {
            if (WEAPON_ATTACK(slot.weapon)->unk06 & 1) {
                slot.target = GetSideObject(weapon->side);
            } else {
                slot.target = GetSideObject(1 - weapon->side);
            }
        }
        slot.unk10 = slot.unk14 = 0;
        FireWeaponShots(object, ((ProjectileData *)object->data)->owner, &slot);
    }
}

Object *SpawnHitEffect(Weapon *weapon, Object *projectile, Object *target)
{
    Attack *attack = PROJECTILE_ATTACK((ProjectileData *)projectile->data);
    Object *effect;

    if (attack->unk00_1 && target == NULL) {
        return NULL;
    }
    if (attack->damage < 0) {
        ProjectileData *data = projectile->data;

        if (data->unk21 != 0) {
            if (attack->changeFrames != 0 && target->overrideIndex <= 0) {
                AddChange(target, projectile, attack->kind, attack->changeFrames, attack);
            }
            return NULL;
        }
        data->unk21 = attack->unk32;
    }
    PlayWeaponSound(projectile, weapon, 1);
    if (weapon->unk46 != 0) {
        ShakeCamera(weapon->unk46);
    }
    effect = CreateShot(weapon, projectile, ((ProjectileData *)projectile->data)->owner, 1);
    if (target != NULL) {
        s32 frames = attack->changeFrames;

        if (frames != 0 && target->overrideIndex <= 0) {
            frames = AddChange(target, effect != NULL ? effect : projectile, attack->kind, frames,
                               attack) +
                     1;
        }
        if (effect != NULL && attack->unk00_1) {
            if (frames != 0) {
                effect->timer = frames;
                effect->flags &= ~0x800000;
            }
            AttachObject(effect, target, attack->unk00_28 ? target : NULL, !attack->unk00_25);
        }
    }
    if (effect != NULL) {
        if (weapon->unk02 == 0) {
            FireWeaponPart(projectile, weapon, 1);
        } else {
            /* Guess: sets key and unk06 as one word; both of them only name what fired. */
            *(s32 *)&((ProjectileData *)effect->data)->slot.key = weapon->unk02;
        }
        if (projectile->velocity.x != 0 || projectile->velocity.y != 0 ||
            projectile->velocity.z != 0) {
            effect->heading = VectorAngle(projectile->velocity.z, projectile->velocity.x);
        } else {
            effect->heading = (projectile->heading + 0x800) & 0xFFF;
        }
        MakeRotationYX(&effect->rotation, -effect->unkB8, effect->heading + 0x800);
    }
    return effect;
}

void func_80045930(void)
{
}

/* Name guessed. */
void DeflectShot(Object *object, Object *projectile, Vec3 *position)
{
    if (!(*(s32 *)PROJECTILE_ATTACK((ProjectileData *)projectile->data) & 0x114)) {
        ProjectileData *data;

        projectile->position = *position;
        data = projectile->data;
        data->slot.unk06 = 0;
        UpdateWeaponSlots(&data->slot, 1, -1);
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
        InitShot(projectile, ((ProjectileData *)projectile->data)->slot.weapon);
        ((ProjectileData *)projectile->data)->unk100 <<= 2;
        ((ProjectileData *)projectile->data)->unkFE <<= 2;
        PlayWeaponSound(object, ((ProjectileData *)object->data)->slot.weapon, 1);
    }
}

/* A place in the scene that a weapon fires from. It starts like an ObjectNode. */
typedef struct {
    u8 unk00[0xB4];
    WeaponSlot *slot;
    s32 kind; /* one of SceneData.unk64 */
} WeaponPlace;

/* The data of a flash or a blast, model 1 of a weapon. */
typedef struct {
    Object *owner;
    Weapon *weapon;
    s32 timer; /* frames until the second part of the weapon */
} BlastData;

static __inline__ Weapon *SceneWeapon(s32 kind)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (kind == g_sceneData->unk64[i].kind) {
            return g_sceneData->unk64[i].weapon;
        }
    }
    return NULL;
}

/* Has the holder of an attack let go of it? */
static __inline__ s32 IsDone(Object *object)
{
    WarriorData *data = object->data;

    if (data->unk3F8 == 3 ||
        (data->unk3F8 == 2 && (data->side->character == 2 || data->side->character == 11))) {
        return 1;
    }
    return 0;
}

static __inline__ void StopShotSound(Object *projectile)
{
    ProjectileData *data = projectile->data;

    if (data->voice != -1) {
        StopSfx(data->slot.weapon->sounds, 0, data->voice);
        data->voice = -1;
    }
}

/* The same as CanFireWeapon. */
static __inline__ s8 IsHighEnough(Object *object, Weapon *weapon)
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

#define IS_WARRIOR(object) ((object)->unk50 == 0 && ((object)->flags & 0x10))

/* A step of a shot or of what belongs to one, and of the places in the scene that fire. */
void StepShot(Object *object)
{
    Object *other;
    Weapon *weapon;
    s32 kind;

    if (object->unk50 == 1) {
        WeaponSlot *slot;

        if (func_8005D2F0(object, 1) && (slot = ((WeaponPlace *)object)->slot) != NULL) {
            if (slot->weapon == NULL) {
                slot->weapon = SceneWeapon(((WeaponPlace *)object)->kind);
                if (slot->weapon == NULL) {
                    return;
                }
            }
            if (!(object->nodeFlags & NODE_HIDDEN)) {
                s32 i;

                slot->unk06 = 0;
                UpdateWeaponSlots(slot, 1, -1);
                for (i = 0; i < 2; i++) {
                    Object *target = GetSideObject(i);

                    if (target != NULL && !(target->nodeFlags & (NODE_HIDDEN | NODE_DELETE))) {
                        AimWeapons(slot, 1, object, target);
                    }
                }
                FireWeaponShots(object, object, slot);
            }
        }
        return;
    }
    kind = object->unkC2;
    if (object->flags & 0x1000000) {
        if ((s8)FadeAwayObject(object, 0) && kind == 2) {
            StopShotSound(object);
            weapon = ((ProjectileData *)object->data)->slot.weapon;
            weapon->unk09--;
        }
        return;
    }
    if (g_flags & 0x80) {
        other = ((ProjectileData *)object->data)->owner;
        if (other != NULL && IS_WARRIOR(other) && IsDone(other)) {
            FadeAwayObject(object, 14);
            return;
        }
        other = object->holder;
        if (other != NULL && IS_WARRIOR(other) && IsDone(other)) {
            FadeAwayObject(object, 14);
            return;
        }
        if (HasStageList()) {
            FadeAwayObject(object, 7);
            return;
        }
    } else if (g_flags & 0x100000) {
        other = object->holder;
        if (other != NULL && IS_WARRIOR(other) && IsDone(other)) {
            FadeAwayObject(object, 14);
            return;
        }
    }
    if (kind == 2) {
        ProjectileData *data;
        Attack *attack;

        weapon = ((ProjectileData *)object->data)->slot.weapon;
        attack = PROJECTILE_ATTACK((ProjectileData *)object->data);
        data = object->data;
        if (data->unk20 != 0) {
            data->unk20--;
        }
        if (data->unk21 != 0) {
            data->unk21--;
        }
        if (attack->kind >= 8U && attack->unk00_30 && IS_WARRIOR(data->owner)) {
            AddChange(data->owner, NULL, attack->kind, attack->changeFrames, attack);
        }
        data->unk22 &= ~2;
        if ((data->unk22 & 4) && (data->slot.target->nodeFlags & NODE_DELETE)) {
            data->unk22 &= ~4;
        }
        if (object->nodeFlags & NODE_HIDDEN) {
            if (--object->timer == 0) {
                object->nodeFlags &= ~(NODE_HIDDEN | 4);
                object->flags |= 4;
                InitShot(object, weapon);
                object->flags |= 0x20;
            }
            return;
        }
        other = NULL;
        if (object->kind != 0) {
            s32 shots[6];
            s32 i = data->hitCount;
            s32 count = 0;
            s32 found = -1;

            while (i-- != 0) {
                if (data->hitTimes[i] <= object->hitTime) {
                    Object *hit = data->hits[i];
                    s32 damage;

                    switch (hit->kind) {
                    case OBJECT_WARRIOR:
                        found = i;
                        damage = 0;
                        break;
                    case OBJECT_SUMMONED:
                        found = i;
                        damage = 0;
                        break;
                    case OBJECT_PROJECTILE:
                        shots[count++] = i;
                        if (!attack->unk00_20) {
                            damage = ((ProjectileData *)hit->data)->unkFE;
                        } else {
                            damage = 0;
                        }
                        break;
                    case 5:
                        damage = 0;
                        if (hit->holder == NULL && hit->timer != 0) {
                            CollectPickup(hit, 0x1E, object);
                            if (IS_WARRIOR(data->owner)) {
                                g_characterHandlers[((WarriorData *)data->owner->data)->side->character](
                                    data->owner, 12, (s32)hit);
                            }
                        }
                        break;
                    default:
                        damage = 0;
                        break;
                    }
                    if (damage != 0) {
                        ProjectileData *worn = object->data;

                        damage = worn->unk100 - damage;
                        if (damage < 0) {
                            damage = 0;
                        }
                        worn->unk100 = damage;
                    }
                }
            }
            if (attack->unk00_23) {
                while (count-- != 0) {
                    DeflectShot(object, data->hits[shots[count]], &data->pushes[shots[count]]);
                }
            }
            if (found >= 0) {
                other = SpawnHitEffect(weapon, object, data->hits[found]);
                if (other == NULL) {
                    other = (Object *)1;
                } else if (data->hitTimes[found] < object->hitTime && !attack->unk00_1) {
                    other->position = data->pushes[found];
                }
            }
            if ((((ProjectileData *)object->data)->unk100 <= 0 && attack->unk3A > 0) ||
                (object->hitTime < 0x1000 && data->unkFC == 0)) {
                if (other == NULL) {
                    SpawnHitEffect(weapon, object, NULL);
                    other = (Object *)1;
                }
                object->timer = 1;
            } else if (g_flags & 0x80) {
                if (!attack->unk00_8) {
                    FadeAwayObject(object, 10);
                    return;
                }
            } else if (attack->unk00_30) {
                struct {
                    s32 unk00;
                    Object *projectile;
                    s32 cost;
                } use;

                use.unk00 = 0;
                use.projectile = object;
                use.cost = attack->cost;
                if (g_characterHandlers[((WarriorData *)data->owner->data)->side->character](
                        data->owner, 13, (s32)&use) == -1 ||
                    !IsHighEnough(data->owner, weapon)) {
                    object->timer = 1;
                }
            }
        }
        if ((object->timer != 0 && --object->timer == 0) ||
            (weapon->unk0A < 0 && -weapon->unk0A < weapon->unk09)) {
            object->nodeFlags |= NODE_DELETE;
            weapon->unk09--;
            StopShotSound(object);
            if (other == NULL && IsSideDefeated(weapon->side) == 0) {
                FireWeaponPart(object, weapon, 0);
            }
        } else {
            s8 interval;

            if (!(g_flags & 0x80) && weapon->unk0C != 0 && data->unk1E != 0 && --data->unk1E == 0) {
                data->unk1E = weapon->unk0C;
                FireWeaponPart(object, weapon, 2);
            }
            interval = attack->trail;
            if (interval == 0 || (weapon->unk40 - object->timer) % interval == 0) {
                Object *trail = CreateShot(weapon, object, data->owner, 3);

                if (trail != NULL) {
                    trail->updateIndex = 0;
                    trail->unkB8 = object->unkB8;
                    MakeRotationYX(&trail->rotation, -trail->unkB8, trail->heading + 0x800);
                }
            }
        }
        return;
    }
    weapon = ((ProjectileData *)object->data)->slot.weapon;
    if (object->nodeFlags & NODE_HIDDEN) {
        if (--object->timer == 0) {
            object->nodeFlags &= ~(NODE_HIDDEN | 4);
            object->flags |= 4;
            PlayWeaponSound(object, weapon, kind);
        }
    } else if (kind == 1) {
        if (object->holder != NULL && !(object->flags & 0x800000) &&
            (object->timer == 0 || --object->timer == 0)) {
            if (IsSideDefeated(weapon->side) == 0 && weapon->unk40 == 0) {
                FireWeaponPart(object, weapon, 0);
            }
            object->nodeFlags |= NODE_DELETE;
        }
        if (weapon->unk02 != 0) {
            BlastData *data = object->data;

            if (data->timer != 0 && ((object->nodeFlags & NODE_DELETE) || --data->timer == 0)) {
                data->timer = 0;
                FireWeaponPart(object, weapon, 1);
            }
        }
        if (g_flags & 2) {
            g_powerAnim.time = GetAnimProgress(object);
            if (object->animSpeed < 0 && g_powerAnim.time <= 0) {
                object->nodeFlags |= NODE_DELETE;
            }
        }
    }
}

void InitShotHandlers(void)
{
    D_8011DCBC = UpdateShot;
    D_8011D660 = ShotReactToNearby;
    D_801246F0 = StepShot;
}

s32 GetSummonDamage(Object *object)
{
    SummonData *data = object->data;

    return data->kind->damage;
}

s32 func_80046A70(void)
{
    return 0x01990199;
}

Object *GetSummonOwner(Object *object)
{
    SummonData *data = object->data;
    s32 side = data->kind->side;

    if (side != -1) {
        return GetSideObject(side);
    }
    return NULL;
}

s32 IsSummonAtLimit(Summon *summon)
{
    return summon->maxCount != 0 && summon->count >= summon->maxCount;
}

s32 func_80046AE4(Object *object)
{
    SummonData *data = object->data;

    return data->unk3CC;
}

__inline__ void StopSummonSound(Object *object)
{
    SummonData *data = object->data;

    if ((s8)IsSamplePlaying(data->sound, data->voice)) {
        KeyOffVoice(data->voice);
    }
    data->sound = NULL;
    data->voice = -1;
}

s32 CollideSummon(Object *object, Object *other, s32 amount)
{
    SummonData *data = object->data;

    if (amount > 0) {
        s8 type = other->kind;
        Summon *kind = data->kind;
        Object *target = other;

        amount >>= 5;
        if (type == OBJECT_WARRIOR) {
            if (kind->side != -1 && (other == GetSideObject(kind->side) || IsSideDefeated(1 - kind->side))) {
                return 0;
            }
            if (target->overrideIndex != 0) {
                return 0;
            }
            AimWeapons(&data->slot, 1, object, target);
            if (data->unk3D4 == NULL || amount < data->unk3D8) {
                data->unk3D4 = target;
                data->unk3D8 = amount;
                return -1;
            }
            return 0;
        } else if (type == OBJECT_SUMMONED) {
            return 0;
        } else if (type == OBJECT_PROJECTILE) {
            if (TestShotOnTarget(other, object)) {
                AimWeapons(&data->slot, 1, object, other);
                return -1;
            }
            return 0;
        }
        return 0;
    } else {
        s32 found = GetSlotTarget(&data->slot, 1, -amount, (Object **)other);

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
    return GetSideObject(summon->side);
}

s32 SummonReactToNearby(Object *object, Object *other, s32 distance)
{
    SummonData *data = object->data;

    if (distance == -2) {
        Object *target = other;

        if (other->kind == OBJECT_PROJECTILE) {
            if (TestShotOnTarget(other, object)) {
                return 300 << 12;
            }
        } else if (data->mover.unk08 == 0) {
            if (other->flags & 0x10) {
                if (SummonOwner(data->kind) != target) {
                    return data->kind->unk10 << 5;
                }
            } else if (other->kind == OBJECT_SUMMONED) {
                return 0x3000;
            }
        }
        return -2;
    }
    if (distance == -1) {
        if (other->unk50 == 3) {
            return CanUsePart(object, other);
        }
        return 0;
    }
    if (other->unk50 == 3) {
        return UsePart(object, (SoundEmitter *)other, distance);
    }
    if (other->unk50 == 0) {
        if (other->kind == OBJECT_PROJECTILE) {
            if (object->flags & 0x4000000) {
                return -1;
            }
            if (GetShotDamage(other, NULL) > 0) {
                RecordContact(data->mover.contacts, other, GetShotFiredTime(other),
                              (distance << 16) | func_80043518(other));
            }
            return 0;
        }
        if (other->kind == OBJECT_WARRIOR) {
            if (object->flags & 0x4000000) {
                return -1;
            }
            if ((((WarriorData *)other->data)->flags & 0x40000)
                && RecordContact(data->mover.contacts, other, 0, (distance << 16) | 30)) {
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

void SteerSummon(Object *object)
{
    SummonData *data = object->data;
    Vec3 step;

    SumStatChanges(data, 1);
    step.x = step.y = step.z = 0;
    if (data->mover.totals[5] != 0 && !(object->flags & 0x4000000)) {
        object->timer = 30;
        StopSummonSound(object);
        *(s32 *)&object->red = data->mover.totals[5];
        object->flags |= 0x4000000;
    }
    if (!(object->flags & 0x4000000)) {
        BounceOffPushPart(object, data);
        if (!StepToTarget(object, data, &step)) {
            if (data->unk3C0 == 0 || --data->unk3C0 == 0) {
                u32 random = NextRandom();
                s16 angle = random & 0xFFF;

                data->unk3C0 = NextRandom() % 150 + 60;
                if (!(random & 0x15)) {
                    step.x = step.y = step.z = 0;
                } else {
                    step.x = Sine(angle) >> 2;
                    step.y = 0;
                    step.z = Sine(0x400 - angle) >> 2;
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
    UpdateVelocity(object, &step, 0);
    FillData((u8 *)&data->unk3D4, 0, 4);
    UpdateWeaponSlots(&data->slot, 1, -1);
}

static __inline__ Summon *FindSummon(s32 kind)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (kind == g_sceneData->unk84[i].kind) {
            return g_sceneData->unk84[i].summon;
        }
    }
    return NULL;
}

void UpdateSummonPlace(SummonPlace *place)
{
    Summon *summon;

    if ((s8)MatchEvents(&place->event, 1)) {
        switch (((place->event >> 12) & 0xF) - 1) {
        case 2:
            place->nodeFlags |= NODE_HIDDEN;
            break;
        case 3:
            place->nodeFlags &= ~5;
            break;
        }
    }
    if (!(place->nodeFlags & NODE_HIDDEN)) {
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
                place->object = CreateSummon((Object *)place, summon);
            }
        } else if (place->object->nodeFlags & NODE_DELETE) {
            place->object = NULL;
            if (summon->spread == 0) {
                place->timer = -1;
            } else {
                place->timer = summon->delay + NextRandom() % summon->spread;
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
        StopSummonSound(object);
    }
    volume = 0x1000;
    if (data->voice >= 0) {
        frequency = data->frequency;
    } else {
        frequency = sample->frequency;
        frequency += NextRandom() % (frequency >> 2) - (frequency >> 3);
        data->frequency = frequency;
    }
    data->sound = sample;
    data->voice = PlaySfxAt(sample, volume + 0x1000, 0, frequency, &object->lastPosition,
                                data->kind->soundRange << 5, data->voice, arg3, 0);
}

/* A creature is gone: one less of its kind. */
static __inline__ void EndSummon(SummonData *data, Summon *kind)
{
    if (data->unk3D0 != 0) {
        g_pendingEvents[g_pendingEventCount++] = (data->unk3D0 & 0xFFF) | 0x4000;
    }
    kind->count--;
}

void StepSummon(Object *object)
{
    SummonData *data;
    Summon *kind;
    s32 frames;
    s32 state;
    s32 track;
    s32 last;

    if (object->unk50 == 1) {
        UpdateSummonPlace((SummonPlace *)object);
        return;
    }
    if (object->flags & 0x1000000) {
        if ((s8)FadeAwayObject(object, 0)) {
            ((SummonData *)object->data)->kind->count--;
        }
        return;
    }
    data = object->data;
    kind = data->kind;
    if ((g_flags & 0x80) && (IsSideDefeated(kind->side) || HasStageList())) {
        StopSummonSound(object);
        FadeAwayObject(object, 10);
        return;
    }
    state = UpdateMover(object, data, &frames);
    if (state == 1) {
        data->mover.move = kind->move;
        data->mover.unk12 = kind->unk14;
    } else if (state == -1) {
        FadeAwayObject(object, 10);
        return;
    }
    object->timer += frames;
    if (object->flags & 0x4000000) {
        if (object->hitTime < 0x1000 || --object->timer == 0) {
            Object *remains;

            func_800443A4(object, GetShotWeapon(*(Object **)&object->red));
            remains = CloneObject(object);
            if (remains != NULL) {
                remains->lastPosition = remains->position;
                remains->unk74 = remains->unk76 = remains->unk78 = remains->unk7A = 0x500;
                remains->flags |= 0xC100504;
                *(s32 *)&remains->red = 0x808080;
                if (remains->unkC8 != NULL) {
                    remains->unkC8->flags |= NODE_HIDDEN;
                }
                remains->timer = 30;
                remains->updateIndex = 11;
                remains->controlIndex = 0;
                remains->kind = 0;
                remains->animData = NULL;
                remains->unkA4.value = 1;
            }
            object->nodeFlags |= NODE_DELETE;
            EndSummon(data, kind);
            return;
        }
    } else if (data->mover.unk08 >= 7) {
        StopSummonSound(object);
        if (object->timer <= 0) {
            object->timer = 15;
            if (kind->sound != NULL) {
                SfxBank *bank = kind->sound;
                SfxSample *sample = bank->count > 1 ? &bank->samples[1] : &bank->samples[0];

                PlaySummonSound(object, sample, 0);
            }
            QueueAnimEvent(2);
            object->controlIndex = 0;
            object->updateIndex = 0;
            object->kind = 0;
            object->overrideIndex = 3;
            object->velocity.x = object->velocity.y = object->velocity.z = 0;
            object->flags |= 0x400000;
            EndSummon(data, kind);
            return;
        }
    }
    track = GetAnimIndex(object);
    last = track;
    if (track == 3 && GetAnimProgress(object) >= 0x1000) {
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
        QueueAnimEvent(track);
    }
    if (kind->sound != NULL) {
        SfxSample *sample = NULL;
        SfxBank *bank;
        s32 always = kind->unk62 == 0;

        if (track != last && always) {
            StopSummonSound(object);
        }
        if (track == 1 && (data->voice >= 0 || always || NextRandom() % kind->unk62 == 0)) {
            bank = kind->sound;
            sample = bank == NULL ? NULL : &bank->samples[0];
        }
        if (sample != NULL) {
            PlaySummonSound(object, sample, always);
        }
    }
}

s32 PickPointInObject(Object *object, Vec3 *position, s32 event)
{
    if (event == 0) {
        Vec3 offset;
        RotMatrix saved;

        offset.x = NextRandom() % (object->unk74 * 2) - object->unk74;
        offset.y = NextRandom() % (object->unk76 * 2) - object->unk76;
        offset.z = NextRandom() % (object->unk78 * 2) - object->unk78;
        offset.x <<= 5;
        offset.y <<= 5;
        offset.z <<= 5;
        /* The match needs this loop: perhaps a macro. */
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

s32 PickPointAroundObject(void *source, Vec3 *position, s32 event)
{
    if (event == 0) {
        Vec3 offset;
        RotMatrix saved;
        Object *object = source;

        offset.y = 0;
        do {
            offset.x = (NextRandom() & 1) ? -object->unk74 : (NextRandom() & 2) ? object->unk74 : 0;
            offset.z = (NextRandom() & 1) ? -object->unk78 : (NextRandom() & 2) ? object->unk78 : 0;
        } while (offset.x == 0 && offset.z == 0);
        offset.x <<= 5;
        offset.z <<= 5;
        /* The match needs this loop: perhaps a macro. */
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

void InitSummon(Object *object, Object *source)
{
    SummonData *data = object->data;
    Summon *kind;

    data->unk3CC = g_time;
    FillData((u8 *)&data->unk3D4, 0, 4);
    kind = data->kind;
    data->voice = -1;
    object->animData = kind->unk4C;
    SetAnimFrame(object, 0, 0);
    object->controlIndex = 4;
    object->kind = OBJECT_SUMMONED;
    object->updateIndex = 10;
    object->overrideIndex = 0;
    object->timer = kind->unk04;
    object->heading = object->targetHeading = NextRandom() & 0xFFF;
    if (object->unkC8 != NULL) {
        object->unkC8->flags &= ~NODE_HIDDEN;
    }
    FillData((u8 *)&data->mover, 0, sizeof(MoverData));
    data->mover.move = kind->move;
    data->mover.unk12 = kind->unk14;
    data->mover.unk4C = 0x1000;
    object->flags &= ~0x400000;
    if (source != NULL) {
        if (source->unk50 == 1) {
            data->unk3D0 = ((SummonPlace *)source)->event;
            PlaceOnGround(object, source, PickPointInObject);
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
        PlaceOnGround(object, NULL, NULL);
    }
    object->spheres = NULL;
    object->lastPosition = object->position;
    object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x180;
    kind->count++;
}

Object *CreateSummon(Object *source, Summon *summon)
{
    Object *object = CloneObject(summon->model);

    if (object != NULL) {
        InitSummon(object, source);
    }
    return object;
}

Summon *LoadSummon(s32 side, s32 kind)
{
    Summon *summon = (Summon *)(g_fileData + GetFileOffset(g_nextFile));
    ImageBank *bank;

    summon->side = side;
    if (GetFileSize(g_nextFile + 1) > 0) {
        summon->sound = RelocateSfxBank((SfxBank *)(g_fileData + GetFileOffset(g_nextFile + 1)));
    } else {
        summon->sound = NULL;
    }
    bank = g_imageBank;
    summon->model = (Object *)(g_fileData + GetFileOffset(g_nextFile + 2));
    RelocateObjectFile(summon->model, bank);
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
        summon->model->unkC8->unk54.word = g_gameSheets[summon->sheet].id;
    }
    RelocateModels((s32 *)(g_fileData + GetFileOffset(g_nextFile + 3)), (Model **)summon->unk4C, 4);
    g_nextFile += 4;
    return summon;
}

void FreeSummon(Summon *summon)
{
    StopBankSfx(summon->sound);
}

void InitSummonHandlers(void)
{
    D_8011D664 = SummonReactToNearby;
    D_8011B798 = CollideSummon;
    D_8011DCC0 = SteerSummon;
    D_80124700 = StepSummon;
    D_8011B780 = FadeAwayAfterAnim;
}

void LoadSceneSummons(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (g_sceneData->unk84[i].kind != 0) {
            g_sceneData->unk84[i].summon = LoadSummon(-1, --g_sceneData->unk84[i].kind);
        }
    }
}

/* Name guessed. */
void FadeAwayAfterAnim(Object *object)
{
    if (object->flags & 0x200000) {
        FadeAwayObject(object, 10);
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
s32 SweepSphere(HitSphere *sphere, Object *other, Vec3 *step, s32 *when, HitSphere *otherSphere)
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

__inline__ s8 IsWithinSweep(Object *object, Vec3 *position, Vec3 *step, s32 radius)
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

/* What SweepSpheres found last: the object, the sphere that was hit and the one that hit it. */
Object *D_800DE764;
HitSphere *D_800DE768;
HitSphere *D_800DE76C;

void GetContactPush(Object *object, s32 when, Vec3 *push, Vec3 *place)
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
        NormalizeToScratch(way.x, way.y, way.z);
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
s32 SweepSpheres(Object *object, Object *other, Vec3 *step)
{
    HitSphere *sphere = object->spheres;
    HitSphere *otherSphere;
    HitSphere *hit;
    HitSphere *otherHit;
    s32 first = 0x1001;

    if (sphere != NULL && other->spheres != NULL
        && IsWithinSweep(object, &other->lastPosition, step, other->unk7A)) {
        hit = NULL;
        do {
            otherSphere = other->spheres;
            do {
                Vec3 delta;
                s32 when;

                delta.x = sphere->step.x - otherSphere->step.x;
                delta.y = sphere->step.y - otherSphere->step.y;
                delta.z = sphere->step.z - otherSphere->step.z;
                if (SweepSphere(sphere, other, &delta, &when, otherSphere) && when < first) {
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

/* Whether an emitter is of kind 0x12, or of the first twelve with 3 in bits 2 to 5 of unk52. */
#define TEST_SOLID(emitter, solid)                                                      \
    do {                                                                                \
        solid = 0;                                                                      \
        if ((emitter)->unk53 == 0x12                                                    \
            || ((u32)(emitter)->unk53 < 12 && (((emitter)->unk52 >> 2) & 0xF) == 3)) {  \
            solid = 1;                                                                  \
        }                                                                               \
    } while (0)

void CollideWithEmitter(Object *object, SoundEmitter *emitter)
{
    Vec3 delta;

    delta.x = object->velocity.x - ((HitSphere *)emitter)->step.x;
    delta.y = object->velocity.y - ((HitSphere *)emitter)->step.y;
    delta.z = object->velocity.z - ((HitSphere *)emitter)->step.z;
    if (IsWithinSweep(object, &emitter->position, &delta, emitter->unk5A)) {
        s32 when;
        s32 solid;
        s32 hit;
        HitSphere *sphere;
        s32 first;

        /* The second do-while is needed to match: probably one macro was used in another. */
        do {
            TEST_SOLID(emitter, solid);
        } while (0);
        /* The original works out solid and then does the same either way: the compiler merged the
         * two branches, but only after it had given solid a register. */
        if (solid) {
            first = object->hitTime + 1;
            hit = -1;
            sphere = object->spheres;
        } else {
            first = object->hitTime + 1;
            hit = -1;
            sphere = object->spheres;
        }
        do {
            s32 found = SweepSphere(sphere, emitter, &delta, &when, NULL);

            if (found && when < first) {
                first = when;
                hit = found;
            }
            sphere = sphere->next;
        } while (sphere != NULL);
        when = first;
        if (object->hitTime >= first
            && g_hitHandlers[object->kind](object, emitter, (first << 3) | hit)) {
            object->hitTime = when;
        }
    }
}

/* A corner of the part of a face that is still in question. */
typedef struct FaceCorner {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
    struct FaceCorner *next;
} FaceCorner;

#define IS_TOUCH_ONLY(object, ground)                                         \
    ((object)->kind == 0 || ((g_flags & 2) && !((ground)->flags & 0x80)) ||  \
     ((object)->flags & 0x500))

#define SV_SET(to, a, b, c)                                                   \
    do {                                                                      \
        (to)->vx = (a);                                                       \
        (to)->vy = (b);                                                       \
        (to)->vz = (c);                                                       \
    } while (0)

#define SV_FILL(to, value)                                                    \
    do {                                                                      \
        (to)->vx = (to)->vy = (to)->vz = (value);                             \
    } while (0)

#define DOT_AT(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)

#define CROSS(to, ax, ay, az, bx, by, bz)                                     \
    do {                                                                      \
        s32 bx_ = (bx);                                                       \
        s32 by_ = (by);                                                       \
        s32 bz_ = (bz);                                                       \
        s32 x_ = ((ay) * bz_ - by_ * (az)) >> 12;                             \
        s32 y_ = ((az) * bx_ - bz_ * (ax)) >> 12;                             \
        s32 z_ = ((ax) * by_ - bx_ * (ay)) >> 12;                             \
                                                                              \
        (to)->x = x_;                                                         \
        (to)->y = y_;                                                         \
        (to)->z = z_;                                                         \
    } while (0)

#define ADD_NORMAL(to, face)                                                  \
    do {                                                                      \
        (to)->vx += (face)->normalX;                                          \
        (to)->vy += (face)->normalY;                                          \
        (to)->vz += (face)->normalZ;                                          \
    } while (0)

#define CUT_EDGE(to, from, part)                                              \
    do {                                                                      \
        (to)->x = FixedMul((to)->x, part, 12);                                \
        (to)->y = FixedMul((to)->y, part, 12);                                \
        (to)->z = FixedMul((to)->z, part, 12);                                \
    } while (0);                                                              \
    do {                                                                      \
        (to)->x += (from)->x;                                                 \
        (to)->y += (from)->y;                                                 \
        (to)->z += (from)->z;                                                 \
    } while (0)

/* Turns a point with the rotation that is set in the GTE. */
#define TURN_POINT(from, to)                                                  \
    do {                                                                      \
        gte_ldv0(from);                                                       \
        gte_rtv0();                                                           \
        gte_stsv(to);                                                         \
    } while (0)

/*
 * Moves an object against the faces of a piece of ground. A face that the object's box hits pushes
 * the move back. 1 if the object was pushed: its velocity and last position are changed then.
 */
s8 CollideWithGround(Object *object, Ground *ground, GroundFace *faces, s32 count)
{
    Vec3 move;
    Vec3 step;
    SVECTOR position;
    SVECTOR sum;
    SVECTOR tip;
    SVECTOR corners[8];
    RotMatrix inverse;
    Plane side;
    GroundFace flipped;
    Vec3 way;
    Plane planes[6];
    FaceCorner nodes[12];
    GroundFace *face;
    s32 radius;
    s32 reach;
    s32 result;
    s32 height;
    s32 up;
    s32 i;
    s32 j;
    s32 a;
    s32 b;
    s32 facing;
    s32 moveX;
    s32 moveY;
    s32 moveZ;
    s32 speed;
    GroundVertex *vertex;
    GroundVertex *last;
    FaceCorner *first;
    FaceCorner *start;
    FaceCorner *node;
    FaceCorner *next;
    FaceCorner *spare;

    result = 0;
    radius = object->unk7A << 5;
    if ((g_flags & 2) && radius > 0x4000) {
        radius = 0x4000;
    }
    reach = FixedMul(radius, radius, 12);
    radius <<= 4;
    TRANSPOSE_MATRIX(&ground->rotation, &inverse);
    gte_SetRotMatrix(&inverse);
    VEC_SUB(&step, &object->velocity, &ground->movement);
    ApplyRotMatrixLV((VECTOR *)&step, (VECTOR *)&move);
    step.x = object->lastPosition.x - step.x;
    step.y = object->lastPosition.y - step.y;
    step.z = object->lastPosition.z - step.z;
    step.x -= ground->position.x;
    step.y -= ground->position.y;
    step.z -= ground->position.z;
    tip.vx = step.x >> 5;
    tip.vy = step.y >> 5;
    tip.vz = step.z >> 5;
    TURN_POINT(&tip, &position);
    do {
        if (!(ground->flags & 0x12)) {
            up = faces->normalY;
            face = faces;
        } else {
            if (!(faces->flags & 1)) {
                goto next_face;
            }
            up = FixedMul(faces->normalX, ground->rotation.m[1][0], 12) +
                 FixedMul(faces->normalY, ground->rotation.m[1][1], 12) +
                 FixedMul(faces->normalZ, ground->rotation.m[1][2], 12);
            face = faces;
        }
    again:
        if (up > 0xB50) {
        turn:
            if (!(face->distance & 1) || face != faces || (g_flags & 2) || !(*faces->material & 1)) {
                goto next_face;
            }
            for (i = 0; i < 4; i++) {
                flipped.vertices[i] = face->vertices[3 - i];
            }
            flipped.normalX = -face->normalX;
            flipped.normalY = -face->normalY;
            flipped.normalZ = -face->normalZ;
            flipped.distance = -face->distance;
            up = -up;
            face = &flipped;
            goto again;
        }
        height = -((move.x * face->normalX + move.y * face->normalY + move.z * face->normalZ) >> 8);
        a = height + radius;
        if (a <= 0 ||
            (u32)a < (u32)(((position.vx * face->normalX + position.vy * face->normalY +
                             position.vz * face->normalZ) >>
                            3) +
                           face->distance + 0x110)) {
            goto turn;
        }
        moveX = move.x >> 5;
        vertex = &ground->vertices[face->vertices[3]];
        i = 0;
        moveY = move.y >> 5;
        moveZ = move.z >> 5;
        for (; i < 4; i++) {
            last = vertex;
            vertex = &ground->vertices[face->vertices[i]];
            SV_SET(&tip, vertex->x - last->x, vertex->y - last->y, vertex->z - last->z);
            CROSS(&side, face->normalX, face->normalY, face->normalZ, tip.vx, tip.vy, tip.vz);
            tip.vx = position.vx - last->x;
            tip.vy = position.vy - last->y;
            tip.vz = position.vz - last->z;
            a = (tip.vx * side.x + tip.vy * side.y + tip.vz * side.z) >> 7;
            if (a < 0) {
                b = FixedMul(reach, SV_DOT(&side.x, &side.x), 12);
                if ((u32)b < (u32)FixedMul(a, a, 12)) {
                    tip.vx += moveX;
                    tip.vy += moveY;
                    tip.vz += moveZ;
                    a = (tip.vx * side.x + tip.vy * side.y + tip.vz * side.z) >> 7;
                    if (a < 0 && (u32)b < (u32)FixedMul(a, a, 12)) {
                        goto next_face;
                    }
                }
            }
        }
        if (result != 0) {
            if (IS_TOUCH_ONLY(object, ground)) {
                ADD_NORMAL(&sum, face);
                goto next_face;
            }
        } else {
            SVECTOR low;
            SVECTOR high;
            SVECTOR corner;
            s32 k;

            result = -1;
            if (IS_TOUCH_ONLY(object, ground)) {
                sum = *(SVECTOR *)&face->normalX;
                faces++;
                continue;
            }
            sum.vx = sum.vy = sum.vz = 0;
            a = radius >> 10;
            low.vx = low.vy = low.vz = -a;
            if (object->kind != 2) {
                low.vy =
                    (object->position.y + object->velocity.y - object->lastPosition.y + 0x155) >> 5;
            }
            SV_FILL(&high, a);
            for (k = 0; k < 8; k++) {
                switch (k) {
                case 0:
                    corner.vx = low.vx;
                    corner.vy = low.vy;
                    corner.vz = low.vz;
                    break;
                case 1:
                    corner.vz = high.vz;
                    break;
                case 2:
                    corner.vy = high.vy;
                    break;
                case 3:
                    corner.vz = low.vz;
                    break;
                case 4:
                    corner.vx = high.vx;
                    break;
                case 5:
                    corner.vz = high.vz;
                    break;
                case 6:
                    corner.vy = low.vy;
                    break;
                case 7:
                    corner.vz = low.vz;
                    break;
                }
                TURN_POINT(&corner, &corners[k]);
                SV_ADD(corners + k, corners + k, &position);
            }
            for (i = 0; i < 6; i++) {
                if (i & 1) {
                    (planes + i)->x = -((SVECTOR *)&(planes + (i - 1))->x)->vx;
                    (planes + i)->y = -((SVECTOR *)&(planes + (i - 1))->x)->vy;
                    (planes + i)->z = -((SVECTOR *)&(planes + (i - 1))->x)->vz;
                } else {
                    switch (i) {
                    case 0:
                        tip.vx = tip.vz = 0;
                        tip.vy = 0x1000;
                        break;
                    case 2:
                        tip.vy = tip.vz = 0;
                        tip.vx = 0x1000;
                        break;
                    case 4:
                        tip.vx = tip.vy = 0;
                        tip.vz = 0x1000;
                        break;
                    }
                    TURN_POINT(&tip, &planes[i].x);
                }
                planes[i].distance = -(((planes + i)->x * (corners + g_sideCorners[i][0])->vx +
                                        (planes + i)->y * (corners + g_sideCorners[i][0])->vy +
                                        (planes + i)->z * (corners + g_sideCorners[i][0])->vz) >>
                                       3);
            }
        }
        /* The match needs this loop: perhaps a macro. */
        do {
            way.x = FixedMul(face->normalX, -0x155, 12);
            way.y = FixedMul(face->normalY, -0x155, 12);
            way.z = FixedMul(face->normalZ, -0x155, 12);
        } while (0);
        if (height >= -0x10F) {
            VEC_ADD(&way, &way, &move);
        }
        *(SVECTOR *)&nodes[0] = *(SVECTOR *)&ground->vertices[face->vertices[0]];
        *(SVECTOR *)&nodes[1] = *(SVECTOR *)&ground->vertices[face->vertices[1]];
        *(SVECTOR *)&nodes[2] = *(SVECTOR *)&ground->vertices[face->vertices[2]];
        *(SVECTOR *)&nodes[3] = *(SVECTOR *)&ground->vertices[face->vertices[3]];
        if (!(object->flags & 0x20) || (ground->flags & 0x80)) {
            i = 2;
        } else {
            i = 0;
        }
        for (; i < 6; i++) {
            if (i & 1) {
                speed = -speed;
            } else {
                speed = DOT_AT(&way, planes + i) >> 8;
            }
            if (speed <= 0x110) {
                continue;
            }
            facing = SV_DOT(&face->normalX, &planes[i].x);
            if (facing > 0) {
                continue;
            }
            nodes[0].next = &nodes[1];
            nodes[1].next = &nodes[2];
            nodes[2].next = &nodes[3];
            first = nodes[3].next = &nodes[0];
            spare = &nodes[4];
            for (j = 0; j < 4; j++) {
                if (j & 1) {
                    side.x = -side.x;
                    side.y = -side.y;
                    side.z = -side.z;
                } else {
                    s32 n = j >> 1;

                    tip.vx =
                        (corners + g_sideCorners[i][n + 1])->vx - (corners + g_sideCorners[i][n])->vx;
                    tip.vy =
                        (corners + g_sideCorners[i][n + 1])->vy - (corners + g_sideCorners[i][n])->vy;
                    tip.vz =
                        (corners + g_sideCorners[i][n + 1])->vz - (corners + g_sideCorners[i][n])->vz;
                    CROSS(&side, way.x, way.y, way.z, tip.vx, tip.vy, tip.vz);
                }
                side.distance = -((side.x * (corners + g_sideCorners[i][(j + 1) & ~5])->vx +
                                  side.y * (corners + g_sideCorners[i][(j + 1) & ~5])->vy +
                                  side.z * (corners + g_sideCorners[i][(j + 1) & ~5])->vz) >>
                                3);
                start = first;
                first = NULL;
                node = start;
                a = (DOT_AT(node, &side) >> 3) + side.distance;
                do {
                    next = node->next;
                    b = (DOT_AT(next, &side) >> 3) + side.distance;
                    if ((a ^ b) < 0) {
                        if (b < 0) {
                            spare->x = next->x - node->x;
                            spare->y = next->y - node->y;
                            spare->z = next->z - node->z;
                            a = FixedMul(a, 0x40000000 / (a - b), 18);
                            CUT_EDGE(spare, node, a);
                            node->next = spare;
                            if (first != NULL) {
                                spare->next = first;
                                break;
                            }
                        } else {
                            spare->x = node->x - next->x;
                            spare->y = node->y - next->y;
                            spare->z = node->z - next->z;
                            a = FixedMul(b, 0x40000000 / (b - a), 18);
                            CUT_EDGE(spare, next, a);
                            spare->next = next;
                            if (first != NULL) {
                                first->next = spare;
                                break;
                            }
                        }
                        first = spare;
                        spare = first + 1;
                    }
                    node = next;
                    a = b;
                } while (node != start);
                if (first != NULL) {
                    first = spare;
                    spare = first + 1;
                } else {
                    if (a < 0) {
                        goto next_side;
                    }
                    first = node;
                }
            }
            if (facing < -0x40) {
                ADD_NORMAL(&sum, face);
            }
            start = first;
            node = start;
            a = 0x7FFFF000;
            do {
                b = (DOT_AT(node, planes + i) >> 3) + (planes + i)->distance;
                if (b < a) {
                    a = b;
                    if (a < 0) {
                        b = 0;
                        if (height < -0x10F) {
                            way = move;
                        }
                        goto hit;
                    }
                }
                node = node->next;
            } while (node != start);
            if (facing >= -0x40) {
                continue;
            }
            if (speed < a || height < 0) {
                goto next_face;
            }
            b = FixedMul(a, 0x40000000 / speed, 18);
        hit:
            if (object->flags & 0x200) {
                if (b < object->hitTime) {
                    object->hitTime = b;
                    g_hitHandlers[object->kind](object, ground, &face->normalX);
                }
                goto next_face;
            }
            tip = *(SVECTOR *)&face->normalX;
            if (i == 1 || up > 0x800) {
                object->flags |= 0x4020;
                i = 0;
            }
            if (i >= 2 && up != 0) {
                /* The match needs this loop: perhaps a macro. */
                do {
                    tip.vx = tip.vz = 0;
                    tip.vy = up;
                } while (0);
                gte_ldv0(&tip);
                gte_rtv0();
                gte_stlvl(&step);
                SV_SET(&tip, face->normalX - step.x, face->normalY - step.y,
                       face->normalZ - step.z);
                NormalizeToScratch(tip.vx, tip.vy, tip.vz);
                tip.vx = SCRATCHPAD->normal.vx;
                tip.vy = SCRATCHPAD->normal.vy;
                tip.vz = SCRATCHPAD->normal.vz;
            }
            b -= 0x1000;
            VEC_SCALE(&step, &way, b, 12);
            a = a < 0 ? 0x800 : 0x155;
            a += VEC_DOT_SV(&step, &tip);
            step.x = FixedMul(tip.vx, a, 12);
            step.y = FixedMul(tip.vy, a, 12);
            step.z = FixedMul(tip.vz, a, 12);
            if (VEC_DOT(&step, &step) > 0x1B) {
                result = 1;
                VEC_ADD(&move, &move, &step);
            }
            goto next_face;
        next_side:;
        }
    next_face:
        faces++;
    } while (--count != 0);
    if (result != 0) {
        gte_SetRotMatrix(&ground->rotation);
        TURN_POINT(&sum, &tip);
        SV_ADD(&object->unk98, &object->unk98, &tip);
        object->unk98.vy = 0;
        NormalizeToScratch(object->unk98.vx, object->unk98.vy, object->unk98.vz);
        object->unk98.vx = SCRATCHPAD->normal.vx;
        object->unk98.vy = SCRATCHPAD->normal.vy;
        object->unk98.vz = SCRATCHPAD->normal.vz;
        if (result > 0) {
            VEC_SUB(&object->lastPosition, &object->lastPosition, &object->velocity);
            ApplyRotMatrixLV((VECTOR *)&move, (VECTOR *)&object->velocity);
            VEC_ADD(&object->velocity, &object->velocity, &ground->movement);
            VEC_ADD(&object->lastPosition, &object->lastPosition, &object->velocity);
            return 1;
        }
    }
    return 0;
}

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

/* Makes a wall over one edge of a face, as high as the object reaches, for CollideWithGround. */
s8 MakeEdgeWall(Object *object, Ground *ground, GroundFace *face, s32 edge, GroundFace *wall,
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
    /* The match needs this loop: perhaps a macro. */
    do {
        wall->normalX = step.vz;
        wall->normalY = 0;
        wall->normalZ = -step.vx;
    } while (0);
    NormalizeToScratch(wall->normalX, wall->normalY, wall->normalZ);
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
    if (MakeEdgeWall(object, ground, face, edge, wall, vertices, vertexCount)) {        \
        vertexCount += 4;                                                                \
        wall++;                                                                          \
    }

void FollowGround(Object *object)
{
    s16 index;
    s32 tries;
    Ground *ground = MoveOverGround(object, &index);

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
        if (!(g_flags & 2) && (*face->material & 1)) {
            return;
        }
        vertexCount = 0;
        wall = walls;
        edge = 3;
        last = StepToNeighbourFace(ground, face, &edge);
        for (edge = 0; edge < 4; edge++) {
            link = edge;
            next = StepToNeighbourFace(ground, face, &link);
            if (next == NULL) {
                ADD_WALL(object, ground, face, edge);
                if (last != NULL && FACE_UP(ground, last) >= 0x48) {
                    other = (edge - 1) & 3;
                    StepToNeighbourFace(ground, face, &other);
                    link = other = (other - 1) & 3;
                    if (StepToNeighbourFace(ground, last, &link) == NULL) {
                        ADD_WALL(object, ground, last, other);
                    }
                }
            } else {
                if (last == NULL && FACE_UP(ground, next) >= 0x48) {
                    link = other = (link + 1) & 3;
                    if (StepToNeighbourFace(ground, next, &link) == NULL) {
                        ADD_WALL(object, ground, next, other);
                    }
                }
                if ((g_flags & 2) && (object->flags & 0x10)) {
                    s32 way = func_8003D828(object, face, next);

                    if (way < 0 &&
                        MakeEdgeWall(object, ground, face, edge, wall, vertices, vertexCount)) {
                        vertexCount += 4;
                        wall++;
                    } else if (way > 0) {
                        for (other = 0; other < 4; other++) {
                            GroundFace *beyond;

                            link = other;
                            beyond = StepToNeighbourFace(ground, next, &link);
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
            s32 count = ground->vertexCount;
            GroundVertex *corners = ground->vertices;
            s32 flags;
            s8 hit;

            place = *(MATRIX *)&ground->rotation;
            ground->vertexCount = vertexCount;
            ground->vertices = vertices;
            SET_IDENTITY(&ground->rotation);
            ground->position.y = object->position.y;
            unk98 = object->unk98;
            flags = ground->flags;
            ground->flags = (flags | 0x80) & ~0x12;
            hit = CollideWithGround(object, ground, walls, edge);
            ground->flags = flags;
            object->unk98 = unk98;
            ground->vertexCount = count;
            ground->vertices = corners;
            *(MATRIX *)&ground->rotation = place;
            if (!hit) {
                return;
            }
        }
        if (++tries < 5 && MoveOverGround(object, &index) == ground) {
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
void CollideWithScenery(Object *object)
{
    s32 speed;
    s32 mask;
    Prop *prop;
    Ground *ground;

    object->unk98.vx = object->unk98.vy = object->unk98.vz = 0;
    speed = EstimateLength(object->velocity.x, object->velocity.y, object->velocity.z);
    mask = 0x20;
    if (!(object->flags & 4) && !(object->nodeFlags & 4)) {
        mask = 0x21;
    }
    mask |= 0x600;
    for (prop = g_world->props; prop != NULL; prop = prop->next) {
        if ((prop->flags & mask) == 0x20 && !(prop->nodeFlags & 0x81)) {
            u32 reach = (prop->radius << 5) + speed;

            if (IS_WITHIN(&object->lastPosition, &prop->position, reach) &&
                IsWithinSweep(object, &prop->position, &object->velocity, prop->radius)) {
                CollideWithGround(object, prop->vertexCount > 0 ? (Ground *)prop : (Ground *)prop->vertices,
                              prop->faces, prop->faceCount);
            }
        }
    }
    mask &= ~0x600;
    for (ground = g_world->grounds; ground != NULL; ground = ground->nextInList) {
        if ((ground->flags & mask) == 0x20 && !(ground->nodeFlags & 0x81)) {
            u32 reach = (ground->radius << 5) + speed +
                        EstimateLength(ground->movement.x, ground->movement.y, ground->movement.z);

            if (IS_WITHIN(&object->lastPosition, &ground->center, reach)) {
                Vec3 step;

                step.x = object->velocity.x - ground->movement.x;
                step.y = object->velocity.y - ground->movement.y;
                step.z = object->velocity.z - ground->movement.z;
                if (IsWithinSweep(object, &ground->center, &step, ground->radius)) {
                    CollideWithGround(object, ground, ground->faces, ground->faceCount);
                }
            }
        }
    }
    if (!(object->flags & 0xC00) && object->kind != 0) {
        FollowGround(object);
    }
}

void MoveSpheres(Object *object, Vec3 *step)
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
    object->unk7A = EstimateLength(size.x, size.y, size.z) >> 5;
}

/* The first part of an object's frame: its control handler, then the move and what it runs into. */
void StartObjectMove(Object *object)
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
    object->hitTime = 0x1000;
    grounded = object->flags & 0x20;
    if (object->controlIndex > 0) {
        (&g_controlHandlers)[object->controlIndex](object);
    }
    holder = object->holder;
    if (holder != NULL) {
        if (holder->unk50 == 0) {
            VEC_ADD(&object->velocity, &object->lastStep, &holder->velocity);
        } else {
            VEC_SUB(&object->position, &object->position, &object->lastStep);
            object->velocity = object->lastStep;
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
            object->lastStep.x = object->lastStep.y = object->lastStep.z = 0;
        } else {
            RotMatrix saved;

            ROTATE_VECTOR(&ground->rotation, &object->offset, &object->lastStep, &saved);
            VEC_ADD(&object->lastStep, &object->lastStep, &ground->position);
            VEC_SUB(&object->lastStep, &object->lastStep, &object->position);
            VEC_ADD(&object->velocity, &object->velocity, &object->lastStep);
        }
    }
    {
        s32 flags = object->flags;

        object->flags = flags & ~0x4000;
        if ((flags & 5) != 1 && (flags & 0x110) != 0x110) {
            VEC_ADD(&object->lastPosition, &object->lastPosition, &object->velocity);
            if (SCRATCHPAD->scratchStack != NULL) {
                s32 saved;

                USE_SCRATCH_STACK(saved);
                CollideWithScenery(object);
                LEAVE_SCRATCH_STACK(saved);
            } else {
                CollideWithScenery(object);
            }
            object->lastPosition.x -= object->velocity.x;
            object->lastPosition.y -= object->velocity.y;
            object->lastPosition.z -= object->velocity.z;
            if (object->kind == OBJECT_PROJECTILE && func_800437C4(object)) {
                if (object->hitTime >= 0x1000) {
                    object->lastStep.x = object->lastStep.y = object->lastStep.z = 0;
                } else {
                    BounceShot(object, 0);
                    VEC_ADD(&object->velocity, &object->velocity, &object->lastStep);
                }
            }
        }
    }
    VEC_ADD(&object->position, &object->position, &object->velocity);
    MoveSpheres(object, &object->velocity);
    object->flags |= 0x2000;
}
