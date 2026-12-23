#include "common.h"
#include "object_update.h"
#include "object_list.h"
#include "fighters.h"
#include "weapons.h"
#include "pickups.h"
#include "u_800634F0.h"
#include "draw_2d.h"
#include "gte.h"
#include "u_8005CCB0.h"
#include "u_800539F8.h"
#include "character_select.h"
#include "settings.h"
#include "camera.h"
#include "object_load.h"
#include "u_8009B4E0.h"
#include "package_file.h"
#include "u_800386AC.h"
#include "lighting.h"
#include "music_and_relocate.h"
#include "map_board.h"
#include "scene.h"
#include "animation.h"

/* Name guessed. */
s32 g_darkness;
u8 *D_800DE774;
u8 *D_800DE778;
Side *g_characters;
Tint *D_800DE8DC;

/* An effect at a place, not moving yet. */
static __inline__ void PlaceEffect(s32 index, Vec3 *position)
{
    Object *effect = CreateSelectModel(index);

    if (effect != NULL) {
        effect->flags |= 0x2000000;
        effect->position = *position;
        effect->lastPosition = effect->position;
        effect->unk74 = effect->unk76 = effect->unk78 = effect->unk7A = 0x180;
    }
}

void UnlinkObject(Object *object)
{
    MoveObjectToList(object, &g_objectList, NULL);
}

void MoveObjectToList(Object *object, Object **from, Object **to)
{
    Object *previous = NULL;
    Object *other;

    for (other = *from; object != other; other = other->next) {
        previous = other;
        if (previous->next == NULL) {
            break;
        }
    }
    if (previous != NULL) {
        previous->next = object->next;
    } else if (object == *from) {
        *from = object->next;
    }
    if (to != NULL) {
        object->next = *to;
        *to = object;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/fighters", StepAngle);
#else
/* What is left: register use and the order of the tests. TurnObjectTowards is probably StepAngle
 * inlined; no signature tried gives either. */
s32 StepAngle(s16 target, s16 current, s16 range)
{
    s32 step;
    s32 half;
    s32 diff;

    if (current == 0x1000) { return target; }
    step = range >> 1;
    half = step;
    if (half < 0x800) {
        diff = (step + (target - current)) & 0xFFF;
        if (diff > range) {
            if (((diff - half) & 0xFFF) > 0x800) {
                return (current - step) & 0xFFF;
            }
            return (current + step) & 0xFFF;
        }
    }
    return target;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/fighters", TurnObjectTowards);
#else
/* What is left: register use and the order of the tests. TurnObjectTowards is probably StepAngle
 * inlined; no signature tried gives either. */
void TurnObjectTowards(Object *object, s16 target, s32 step)
{
    s16 heading = object->heading;
    s32 limit;
    s32 distance;

    object->targetHeading = target;
    if (heading != 0x1000) {
        limit = (s16)step >> 1;
        if (limit < 0x800) {
            distance = (limit + (target - heading)) & 0xFFF;
            if ((s16)(step * 2) < distance) {
                if (((distance - limit) & 0xFFF) > 0x800) {
                    object->heading = (heading - limit) & 0xFFF;
                } else {
                    object->heading = (heading + limit) & 0xFFF;
                }
                return;
            }
        }
    }
    object->heading = target;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/fighters", FaceVelocity);
#else
/* What is left: registers around the calls of TurnTowards' arguments. */
void FaceVelocity(Object *object, Vec3 *velocity, s32 maxTurn)
{
    s16 current;
    s16 target;
    s16 heading;

    if ((u32)(velocity->x + 0x20) > 0x40 || (u32)(velocity->z + 0x20) > 0x40) {
        heading = VectorAngle(-velocity->z, -velocity->x);
    } else {
        heading = object->targetHeading;
    }
    current = object->heading;
    if (heading != current) {
        target = heading & 0xFFF;
        object->targetHeading = target;
        if (current != 0x1000) {
            object->heading = TurnTowards(current, target, maxTurn * 2);
        } else {
            object->heading = target;
        }
    }
    MakeRotationY(&object->rotation, (s16)(object->heading + 0x800));
}
#endif

void DismissEffect(Object **slot)
{
    if (*slot != NULL) {
        FadeAwayObject(*slot, 15);
        (*slot)->updateIndex = 11;
        *slot = NULL;
    }
}

static __inline__ Object *AttachEffect(Object *object, s32 index)
{
    Object *effect = CreateSelectModel(index);

    if (effect != NULL) {
        effect->flags &= ~0x800000;
        effect->position = object->position;
        AttachObject(effect, object, object, 0);
        effect->lastPosition = effect->position;
        effect->unk74 = effect->unk76 = effect->unk78 = effect->unk7A = 0x180;
    }
    return effect;
}

void ApplyPickup(Object *object, Object *pickup, MoverData *change)
{
    WarriorData *data = object->data;

    switch (GetPickupSlot(pickup)) {
    case 1:
        data->health += 160;
        break;
    case 2:
    default:
        change->unk0A += 300;
        object->flags |= 0x8;
        break;
    case 3:
        if (change->unk10 >= 0) {
            change->unk10 += 180;
        } else if (change->unk10 >= -9999) {
            change->unk10 -= 180;
        } else {
            return;
        }
        if (data->unk4A8 == NULL) {
            data->unk4A8 = AttachEffect(object, 6);
        }
        break;
    case 4:
        data->fullEnergyFrames += 300;
        if (data->unk4A4 == NULL) {
            data->unk4A4 = AttachEffect(object, 5);
        }
        break;
    case 5:
        change->unk0C += 300;
        break;
    }
    CollectPickup(pickup, 0, object);
}

static __inline__ s32 Sq(s32 x)
{
    return x * x;
}

s32 PickStartPoint(StartPlace *start, Vec3 *position, s32 pass)
{
    VECTOR offset;
    RotMatrix saved;

    if (pass == 0) {
        ScenePlace *place = start->place;

        if (place == NULL) {
            return 0;
        }
        offset.vx = NextRandom() % (place->sizeX * 2) - place->sizeX;
        offset.vy = NextRandom() % (place->sizeY * 2) - place->sizeY;
        offset.vz = NextRandom() % (place->sizeZ * 2) - place->sizeZ;
        offset.vx <<= 5;
        offset.vy <<= 5;
        offset.vz <<= 5;
        /* The match needs this loop: perhaps a macro. */
        do {
            gte_ReadRotMatrix(&saved);
        } while (0);
        gte_SetRotMatrix(&place->rotation);
        ApplyRotMatrixLV(&offset, (VECTOR *)position);
        gte_SetRotMatrix(&saved);
        position->x += place->position.x;
        position->y += place->position.y;
        position->z += place->position.z;
    } else if (pass == 1) {
        if (start->place == NULL && start->near != NULL) {
            offset.vx = position->x - start->near->position.x;
            offset.vy = position->y - start->near->position.y;
            offset.vz = position->z - start->near->position.z;
            offset.vx >>= 12;
            offset.vz >>= 12;
            offset.vx = Sq(offset.vx) + Sq(offset.vz);
            if (offset.vx < 40 * 40) {
                return 0;
            }
            if (offset.vx > 50 * 50) {
                return 0;
            }
        }
    }
    return 1;
}

void PlaceAtStart(Object *object, Object *near, s32 kind)
{
    ScenePlace *places[32];
    StartPlace start;
    struct {
        ScenePlace *place;
        s32 distance;
    } sorted[32];
    VECTOR delta;
    ScenePlace *place;
    s32 distance;
    s32 count = 0;
    s32 i;
    s32 j;
    s32 k;

    for (place = g_world->places[5]; place != NULL; place = place->next) {
        if (place->unk53 == PLACE_START && place->unk5C == kind) {
            places[count++] = place;
        }
    }
    if (count != 0) {
        if (near != NULL) {
            FillData((u8 *)sorted, 0, sizeof(sorted));
            for (i = 0; i < count; i++) {
                delta.vx = places[i]->position.x - near->position.x;
                delta.vy = places[i]->position.y - near->position.y;
                delta.vz = places[i]->position.z - near->position.z;
                delta.vx >>= 12;
                delta.vz >>= 12;
                distance = delta.vx * delta.vx + delta.vz * delta.vz;
                for (j = 0; j < i; j++) {
                    if (distance < sorted[j].distance) {
                        for (k = i; k > j; k--) {
                            sorted[k] = sorted[k - 1];
                        }
                        break;
                    }
                }
                {
                    ScenePlace *found = places[i];

                    sorted[j].distance = distance;
                    sorted[j].place = found;
                }
            }
            for (i = 0; i < count; i++) {
                if (sorted[i].distance >= 80 * 80) {
                    start.place = sorted[i].place;
                    break;
                }
            }
            if (i == count) {
                start.place = sorted[count - 1].place;
            }
        } else {
            start.place = places[NextRandom() % count];
        }
    } else {
        start.place = NULL;
        start.near = near;
    }
    PlaceOnGround(object, (Object *)&start, PickStartPoint);
}

void WarpWarrior(Object *object, Vec3 *to, s32 frames)
{
    Object search;
    WarriorData *data = object->data;

    if (to != NULL) {
        data->entry.position = *to;
    } else {
        search.ground = NULL;
        search.flags = 0;
        search.kind = OBJECT_WARRIOR;
        PlaceAtStart(&search, NULL, data->side->side);
        data->entry.position = search.position;
    }
    data->entry.delay = frames;
    if ((s16)frames < 0) {
        frames = -frames;
        PlaceEffect(2, &object->position);
    }
    data->entry.velocity = object->velocity;
    VEC_SUB(&object->velocity, &data->entry.position, &object->position);
    VEC_SCALE(&object->velocity, &object->velocity, 0x1000000 / (frames << 12), 12);
    object->flags |= 0x100;
    object->controlIndex = 0;
    object->updateIndex = 3;
    object->kind = 0;
    object->nodeFlags |= NODE_HIDDEN;
    data->threat = NULL;
    data->other = NULL;
    data->opponent = NULL;
    UpdateWeaponSlots(data->weapons, 3, data->energy);
}

/* Name guessed. */
s32 SenseNearby(Object *object, Object *other, s32 distance)
{
    WarriorData *data = object->data;
    s32 kind;
    s32 result;

    if (distance > 0) {
        Object *source = other;

        if (other->kind == 5) {
            distance = EstimateLength(other->position.x - object->position.x, 0,
                                     other->position.z - object->position.z);
            if (g_settings.unk00 != 0 && (data->other == NULL || distance < data->otherDistance)
                && CanReachObject(object, other, -1) > 0) {
                data->other = other;
                data->otherDistance = distance;
            }
            distance = -1;
        } else if (other->kind == OBJECT_WARRIOR) {
            distance = EstimateLength(other->position.x - object->position.x, 0,
                                     other->position.z - object->position.z);
            if (((WarriorData *)other->data)->unk3F8 == 0
                && (data->opponent == NULL || distance < data->opponentDistance)) {
                data->opponent = other;
                data->opponentDistance = distance;
            }
            if (((WarriorData *)source->data)->mover.unk10 != 0
                || ((WarriorData *)source->data)->unk3F8 != 0) {
                return -1;
            }
            distance = -1;
        } else {
            if ((other->kind != OBJECT_PROJECTILE || GetShotDamage(other, &kind) > 0
                    || (u32)(kind - 1) < 7)
                && (data->threat == NULL || distance < data->threatDistance)) {
                data->threat = source;
                data->threatDistance = distance;
            }
            distance = -1;
            if (func_8004386C(source) >= 0 && GetShotOwner(source) != object) {
                distance = -(TestShotOnTarget(source, object) != 0);
            }
        }
        g_characterHandlers[data->side->character](object, 0xC, (s32)source);
        return distance;
    }
    if (object->flags & 0x4000000) {
        *(Object **)other = NULL;
        return 0;
    }
    result = GetSlotTarget(data->weapons, 3, -distance, (Object **)other);
    if (result == 0 || *(Object **)other == NULL) {
        object = data->opponent;
        if (object == NULL || (object->nodeFlags & (NODE_HIDDEN | NODE_DELETE))) {
            object = NULL;
        }
        *(Object **)other = object;
        result = 0;
    }
    return result;
}

/* The direction that NormalizeToScratch has just left in the scratchpad. */
#define COPY_NORMAL(to)                         \
    do {                                        \
        SVECTOR *normal = &g_scratch.normal;    \
                                                \
        (to)->x = normal->vx;                   \
        (to)->y = normal->vy;                   \
        (to)->z = normal->vz;                   \
    } while (0)

s32 CollideWarriors(Object *object, Object *other, s32 distance, WarriorData *data)
{
    Vec3 offset;
    Vec3 step;
    s8 blocked;

    data->flags |= 0x20000;
    if (other->holder == object) {
        return 0;
    }
    if (((WarriorData *)other->data)->flags & 0x40000) {
        if (RecordContact(data->mover.contacts, other, 0, (distance << 16) | 30)) {
            return -1;
        }
    } else {
        if ((data->flags & 0x40000) || object->holder != NULL) {
            return 0;
        }
        step.x = object->velocity.x - other->velocity.x;
        step.y = object->velocity.y - other->velocity.y;
        step.z = object->velocity.z - other->velocity.z;
        step.y = 0;
        blocked = 1;
        offset.x = object->lastPosition.x - other->lastPosition.x;
        offset.y = object->lastPosition.y - other->lastPosition.y;
        offset.z = object->lastPosition.z - other->lastPosition.z;
        offset.y = 0;
        offset.x = offset.x - step.x;
        offset.y = offset.y - step.y;
        offset.z = offset.z - step.z;
        if (step.x == 0 && step.z == 0) {
            blocked = 0;
        } else {
            Vec3 a;
            Vec3 b;

            NormalizeToScratch(step.x, step.y, step.z);
            COPY_NORMAL(&a);
            NormalizeToScratch(offset.x, offset.y, offset.z);
            COPY_NORMAL(&b);
            if (VEC_DOT(&a, &b) >= -0xB50) {
                blocked = 0;
            } else {
                data->flags = (data->flags & 0x3E037F) | 0x20000;
            }
        }
        if (distance == 0 && !(object->flags & 0x4000000)) {
            if (!blocked) {
                VEC_ADD(&offset, &offset, &step);
            }
            NormalizeToScratch(offset.x, offset.y, offset.z);
            step.x = FixedMul(SCRATCHPAD->normal.vx, 0x200, 12);
            step.y = FixedMul(SCRATCHPAD->normal.vy, 0x200, 12);
            step.z = FixedMul(SCRATCHPAD->normal.vz, 0x200, 12);
            VEC_ADD(&data->mover.unk50, &data->mover.unk50, &step);
        }
        if (blocked) {
            return -1;
        }
    }
    return 0;
}

/* What a warrior does about something near it. The distance is -1 or -2 for the questions whether
 * it matters at all, answered with the distance up to which it does (-2: ignore it). */
s32 ReactToNearby(Object *object, Object *other, s32 distance)
{
    WarriorData *data = object->data;

    if (distance == -2) {
        if (data->unk3F8 != 0 || (g_flags & 0x21004C80)) {
            return 0;
        }
        if (other->kind == OBJECT_WARRIOR) {
            return 1000 << 12;
        }
        if (other->kind == OBJECT_SUMMONED) {
            if (data->mover.unk08 != 0 || GetSummonOwner(other) == object) {
ignore:
                return -2;
            }
        } else if (other->kind == OBJECT_PROJECTILE) {
            if (!TestShotOnTarget(other, object) &&
                (func_8004386C(other) < 0 || GetShotOwner(other) == object)) {
                goto ignore;
            }
        }
        return 200 << 12;
    }
    if (distance == -1) {
        if (data->unk3F8 != 0 || (g_flags & 0x21004C80)) {
            return 0;
        }
        if (other->unk50 != 3) {
            return 0;
        }
        return CanUsePart(object, other);
    }
    switch (other->unk50) {
    case 3:
        /* BUG: no value, so the caller gets what that call leaves in $v0 */
#ifdef PORT
        return UsePart(object, (SoundEmitter *)other, distance);
#else
        UsePart(object, (SoundEmitter *)other, distance);
        return;
#endif
    case 0:
        if (other->kind == 5) {
            data->mover.effects[6].unk00 = other;
            data->mover.effects[6].time = distance;
            return 0;
        }
        if (other->kind == OBJECT_WARRIOR) {
            return CollideWarriors(object, other, distance, data);
        }
        if (other->kind == OBJECT_PROJECTILE) {
            if (GetShotDamage(other, NULL) <= 0 && !(data->flags & 0x40000)) {
                return 0;
            }
            if (RecordContact(data->mover.contacts, other, GetShotFiredTime(other),
                              distance << 16 | func_80043518(other)) &&
                !(data->flags & 0x40000)) {
                return -1;
            }
        } else {
            if (data->flags & 0x40000) {
                return 0;
            }
            if (!GetSummonDamage(other)) {
                break;
            }
            if (other->flags & 0x4000000) {
                return 0;
            }
            RecordContact(data->mover.contacts, other, func_80046AE4(other), distance << 16 | 30);
            break;
        }
        break;
    case 1:
    case 2:
        break;
    default:
        return 0;
    }
    return 0;
}

/* How fast a mover turns when it is not in an attack. */
#define RESET_TURN_RATE(mover)                               \
    do {                                                     \
        if ((mover)->move.unk30 > 0) {                       \
            (mover)->unk12 = 0x800 / (mover)->move.unk30;    \
        } else {                                             \
            (mover)->unk12 = 0x1000;                         \
        }                                                    \
    } while (0)

/* What event 13 asks: steers a shot, or keeps one going for its energy. */
typedef struct {
    Object *steered; /* replaced by the direction, */
    Object *shot;    /* or this one if there is none */
    s32 cost;
} ShotSteer;

/* Shows what was hidden while the shots of the three weapons were on their way. */
static __inline__ void ShowLoaded(WarriorData *data)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (data->unk498[i] > g_time) {
            data->unk498[i] = 0;
            if (data->unk48C[i] != NULL) {
                data->unk48C[i]->nodeFlags |= 0x20;
            }
            data->unk480[i]->nodeFlags |= 0x20;
        }
    }
}

/* What a character does by default at an event. The meaning of the result depends on the event. */
s32 HandleDefaultEvent(Object *object, s32 event, s32 arg)
{
    WarriorData *data = object->data;
    s32 attack;
    s32 anim;
    s32 i;

    switch (event) {
    case 0:
        if (arg == 0) {
            D_8011DCB4[data->side->side] = SteerWarrior;
            g_updateHandlers[data->side->side + 1] = StepWarrior;
        }
        break;
    case 7:
    case 9:
        object->flags &= ~0x4000000;
        if (data->mover.unk08 != 0) {
            break;
        }
        if (event == 9) {
            data->unk3D2 = 60;
        }
        if (!(data->flags & 0x100)) {
            data->mover.move = *(MoveParams *)D_800DE774;
            RESET_TURN_RATE(&data->mover);
        }
        ShowLoaded(data);
        break;
    case 6:
        if (!(data->side->flags & 1) || !(object->flags & 0x20)) {
            break;
        }
        attack = -1;
        anim = -1;
        if (data->health <= 0) {
            anim = 13;
        } else if (data->flags & 0x100000) {
            if (data->side->unkB4 <= 0) {
                anim = 12;
            } else {
                attack = 12;
            }
        }
        if (anim == -1) {
            anim = 8;
            if ((data->mover.input & 0xF000) && data->unk3D6 == 0 && !(g_flags & 0x21004C80)) {
                anim = 3;
            }
        }
        return (attack << 16) | (anim & 0xFFFF);
    case 11:
        if ((g_flags & 0x21004C80) || data->unk3D6 != 0 || data->unk3C8 != 0 ||
            data->mover.totals[5] != 0 || (object->flags & 0x4000000) ||
            ((data->flags & 0x10) && func_800436B0(data->side->weapons[0])) ||
            ((data->flags & 0x20) && func_800436B0(data->side->weapons[1])) ||
            ((data->flags & 0x40) && func_800436B0(data->side->weapons[2])) || data->unk3F8 != 0) {
            return 0;
        }
        if (data->mover.totals[7] != 0) {
            return g_playerButtons[data->side->side] &
                   ~(g_actionButtons[0] | g_actionButtons[1] | g_actionButtons[2] | g_actionButtons[3]);
        }
        if (g_flags & 2) {
            SteerComputerWalk(object, data->side->side);
            return g_playerButtons[data->side->side];
        }
        if (!(g_playerButtons[data->side->side] & g_actionButtons[3])) {
            data->flags &= ~1;
        } else if (!(object->flags & 0x20)) {
            data->flags |= 1;
        }
        if (g_playerButtons[data->side->side] & 3) {
            g_playerButtons[data->side->side] |= g_actionButtons[3];
        }
        return g_playerButtons[data->side->side];
    case 12:
        if (((Object *)arg)->kind != 5) {
            AimWeapons(data->weapons, 3, object, (Object *)arg);
        }
        break;
    case 3:
        ReleaseObject(&data->unk4A8);
        ReleaseObject(&data->unk4A4);
        ShowLoaded(data);
        break;
    case 4: {
        WeaponSlot *slot = &data->unk45C;
        s32 frames;

        if (slot->weapon != NULL) {
            slot->target = GetSideObject(1 - data->side->side);
            slot->unk10 = slot->unk14 = 0;
            FireWeaponShots(object, object, slot);
            frames = func_80043450(data->unk45C.weapon) + 1;
            if (data->unk3FA < frames) {
                data->unk3FA = frames;
            }
        }
        break;
    }
    case 5:
        ShowLoaded(data);
        break;
    case 17:
        return 0;
    case 13: {
        ShotSteer *steer = (ShotSteer *)arg;
        Object *shot = steer->steered;
        s8 has = shot != NULL;
        s32 steered;
        u8 *bits;

        i = 0;
        if (!has) {
            shot = steer->shot;
        }
        /* The match needs the copy: has is an s8, steered an s32. */
        steered = has;
        for (bits = g_actionButtons; i < 3; bits++, i++) {
            if (shot == data->unk480[i]) {
                if (!(data->mover.input & *bits)) {
                    break;
                }
                if (steered) {
                    ButtonsToDirection((Vec3 *)steer, data->mover.input);
                    return 0;
                }
                if (data->energy < steer->cost) {
                    break;
                }
                data->energy -= steer->cost;
                return 0;
            }
        }
        break;
    }
    }
    return -1;
}

/* Steers a warrior that is dying, and ends the fight when it has faded out. */
void UpdateDyingWarrior(Object *object)
{
    WarriorData *data = object->data;
    WarriorData *enemy;
    Object *other;
    s32 frames;

    if (!(object->nodeFlags & NODE_HIDDEN) && data->unk3F8 == 1 && (object->flags & 0x4020) &&
        data->unk3FA != 0 && (u16)--data->unk3FA != 0) {
#ifdef PORT
        /* BUG: without its argument. On the console, the register still holds the object. */
        g_updateHandlers[object->updateIndex](object);
#else
        g_updateHandlers[object->updateIndex]();
#endif
        return;
    }
    object->controlIndex = 0;
    object->flags |= 0x100;
    if (data->unk3F8 == 1) {
        data->unk3F8 = 2;
        g_flags |= 0x100000;
        if (object->nodeFlags & NODE_HIDDEN) {
            data->unk3FA = 60;
        } else {
            Anim *anim = ((Anim **)object->animData)[1];

            if (anim != NULL && (frames = anim->frameCount) > 60) {
                data->unk3FA = frames;
            } else {
                data->unk3FA = 60;
            }
            g_characterHandlers[data->side->character](object, 4, 0);
            QueueBankSfx(data->side->sounds, 3);
            SetAnimFrame(object, -0x180, 1);
            object->flags |= 0x400000;
        }
    }
    object->velocity.x = object->velocity.y = object->velocity.z = 0;
    object->targetHeading = object->heading;
    enemy = NULL;
    other = GetSideObject(1 - data->side->side);
    if (other != NULL) {
        enemy = other->data;
    }
    UpdateMover(object, data, &frames);
    if (data->unk3D2 != 0) {
        data->unk3D2--;
    }
    if (data->unk3FA != 0 && (u16)--data->unk3FA != 0) {
        return;
    }
    g_sceneHasStarted = 0;
    g_flags |= 0x80;
    if (enemy != NULL && enemy->unk3F8 == 0) {
        SetBattleHealth(enemy->side->side, enemy->health);
        enemy->unk3F8 = 4;
    }
    if (data->unk3F8 != 3) {
        data->unk3F8 = 3;
        RemoveChosenCharacter(data->side->side);
        object->timer = 15;
        return;
    }
    if (object->timer > 0) {
        object->timer--;
        SetObjectFade(object, object->timer, 0);
        return;
    }
    if (enemy == NULL || enemy->unk3F8 == data->unk3F8 || enemy->unk3F8 == 8) {
        if (HasNoneLeft(data->side->side)) {
            g_flags |= 0x200;
        } else if (!HasNoneLeft(1 - data->side->side)) {
            FadeOutMusic();
            if (HasStageList()) {
                g_flags |= 0x200 | (0x400 << data->side->side);
                if (enemy->unk3F8 == 3) {
                    g_flags |= 0x400 << (1 - data->side->side);
                }
                return;
            }
            g_flags |= 0x400 << data->side->side;
        }
        object->nodeFlags |= NODE_DELETE;
    }
}

void SetDarkness(s32 value)
{
    g_darkness = value;
}

/* Lowers g_darkness by the given amount and keeps it between 0 and 0x1000 (1.0). */
void LowerDarkness(s32 amount)
{
    g_darkness -= amount;
    if (g_darkness <= 0) {
        g_darkness = 0;
    } else if (g_darkness > 0x1000) {
        g_darkness = 0x1000;
    }
}

/* Turns a short vector by the rotation that the GTE holds. */
#define ROTATE_SVECTOR(from, to) \
    do {                         \
        gte_ldv0(from);          \
        gte_rtv0();              \
        gte_stsv(to);            \
    } while (0)

/* Puts a part at its place in the animation, as a point of the map. */
#define PLACE_CAMERA_NODE(object, anim_, node)                                            \
    do {                                                                                  \
        if ((node)->anim.indices[0] >= 0) {                                               \
            GetTrackPosition(0, &(anim_)->tracks[0][(node)->anim.indices[0]], &(node)->offset); \
        }                                                                                 \
        ApplyRotMatrixLV((VECTOR *)&(node)->offset, (VECTOR *)&(node)->position);         \
        VEC_ADD(&(node)->position, &(node)->position, &(object)->position);               \
    } while (0)

#define READ_CAMERA_TRACK(anim, track, value)                                                      \
    do {                                                                                           \
        if ((s8)(track) >= 0) {                                                                    \
            GetTrackValue(0, &(anim)->tracks[5][(s8)(track)], &(value));                           \
        }                                                                                          \
    } while (0)

/* Points the camera at a warrior that has won: along the camera of its animation if it has one. */
s8 AimVictoryCamera(Object *object)
{
    WarriorData *data = object->data;
    ObjectNode *eye = data->unk4B0;
    Anim *anim;
    View view;
    s32 frames;

    if (eye != NULL && (anim = ((Anim **)object->animData)[9]) != NULL &&
        anim->tracks[2][eye->anim.indices[2]].length != 0) {
        ObjectNode *target;
        RotMatrix rotation;

        object->targetHeading = object->heading;
        if (data->unk3F8 != 5) {
            SVECTOR direction;

            direction = object->unk98;
            frames = 0;
            if (direction.vx == 0 && direction.vz == 0) {
                RotMatrix saved;
                Ground *ground = object->ground;
                GroundFace *face = &ground->faces[object->groundIndex];

                /* The blocks keep the compiler from moving code across these steps. */
                do {
                    gte_ReadRotMatrix(&saved);
                } while (0);
                /* The match needs this loop: perhaps a macro. */
                do {
                    gte_SetRotMatrix(&ground->rotation);
                } while (0);
                ROTATE_SVECTOR(&face->normalX, &direction);
                gte_SetRotMatrix(&saved);
                if (direction.vy < 0 || direction.vy > 0xEC8) {
                    direction.vx = direction.vy = direction.vz = 0;
                }
            }
            object->targetHeading = VectorAngle(-direction.vz, -direction.vx);
            if (object->targetHeading == 0x1000) {
                object->targetHeading = object->heading;
            } else {
                frames = (object->targetHeading - object->heading) & 0xFFF;
                if (frames > 0x800) {
                    frames = 0x1000 - frames;
                }
                frames = frames / data->mover.unk12 + 6;
            }
        }
        MakeRotationY(&rotation, object->targetHeading + 0x800);
        gte_SetRotMatrix(&rotation);
        PLACE_CAMERA_NODE(object, anim, eye);
        target = data->unk4B4;
        PLACE_CAMERA_NODE(object, anim, target);
        READ_CAMERA_TRACK(anim, eye->unk53, eye->unk54.half[1]);
        READ_CAMERA_TRACK(anim, eye->unk52, eye->unk54.half[0]);
        eye->flags &= ~4;
        target->flags &= ~4;
        if (data->unk3F8 == 5) {
            g_shownView.from = NULL;
            g_shownView.to = NULL;
            g_flags |= 0x10;
            return 1;
        }
        view.unk00 = view.heading = -1;
        view.unk04 = eye->unk54.half[0];
        view.screen = GetScreenDistanceForAngle(g_cameras, eye->unk54.half[1]);
        view.from = eye->position;
        view.to = target->position;
        MoveCameraTo(&view, -frames);
        return 1;
    }
    if (data->unk3F8 == 4) {
        view.unk04 = 0;
        view.screen = 0;
        view.to = object->position;
        view.unk00 = 0x155;
        view.to.y += 0x4000;
        view.heading = object->heading;
        view.from.x = 0x14000;
        MoveCameraTo(&view, 0);
    }
    return 0;
}

__inline__ void RemoveWarriorExtras(Object *object)
{
    WarriorData *data = object->data;
    s32 i;

    ReleaseObject(&data->unk4A8);
    ReleaseObject(&data->unk4A4);
    for (i = 19; i >= 0; i--) {
        data->mover.changes[i].frames = 0;
    }
    if (data->side->character == 13) {
        RemoveHeldObject(object);
    }
}

void UpdateVictory(Object *object, WarriorData *data)
{
    s32 i;

    if (data->unk3F8 == 8) {
        if (g_flags & 0x200) {
            RemoveWarriorExtras(object);
        }
        return;
    }
    if ((object->flags & 0x4020) || data->health <= 0 || object->updateIndex == 3) {
        return;
    }
    object->velocity.x = object->velocity.y = object->velocity.z = 0;
    if (data->unk3F8 == 4) {
        AimVictoryCamera(object);
        data->unk3F8 = 5;
    } else if (data->unk3F8 == 5) {
        if (GetCameraWait() != 0) {
            return;
        }
        if (!AimVictoryCamera(object)) {
            MoveCameraTo(NULL, 60);
        }
        g_characterHandlers[data->side->character](object, 5, 0);
        data->unk3F8 = 6;
        data->unk3FA = 0;
        object->flags |= 0x8000;
        if (HasStageList() || HasNoneLeft(1 - data->side->side)) {
            RemoveWarriorExtras(object);
        } else {
            for (i = 0; i < 20; i++) {
                if (data->mover.changes[i].kind < 8) {
                    data->mover.changes[i].frames = 0;
                }
            }
        }
        QueueBankSfx(data->side->sounds, 4);
        SetAnimFrame(object, -0x180, 9);
    }
    if (data->unk3F8 == 6 && GetCameraWait() == 0) {
        SetCameraWait(-1);
        data->unk3F8 = 8;
        g_flags = (g_flags | 0x2000) & ~0x10;
        RememberLastChoice(data->side->side);
    }
}

s16 ButtonsToDirection(Vec3 *direction, s32 buttons)
{
    s32 angle;
    s16 heading;

    if (buttons & 0xFFFF0000) {
        angle = FastVectorAngle(-((buttons >> 24) << 5), -(((buttons << 8) >> 24) << 5));
    } else {
        switch ((u32)(buttons & 0xF000)) {
        case 0x1000:
            angle = 0;
            break;
        case 0x9000:
            angle = 0x200;
            break;
        case 0x8000:
            angle = 0x400;
            break;
        case 0xC000:
            angle = 0x600;
            break;
        case 0x4000:
            angle = 0x800;
            break;
        case 0x6000:
            angle = 0xA00;
            break;
        case 0x2000:
            angle = 0xC00;
            break;
        case 0x3000:
            angle = 0xE00;
            break;
        default:
            direction->z = 0;
            direction->y = 0;
            direction->x = 0;
            return 0x1000;
        }
    }
    heading = angle + (g_cameras[0].view.heading - g_cameras[0].view.unk04);
    direction->x = Sine(heading) >> 2;
    direction->y = 0;
    direction->z = Sine(0x400 - heading) >> 2;
    return heading;
}

/* Name guessed. */
s32 CatchShot(Object *object, WarriorData *data, s8 held)
{
    Object *clone;

    if (data->mover.totals[5] != 0) {
        if (held) {
            object->flags |= 0x4000000;
            data->unk4B8 = (Object *)data->mover.totals[5];
            data->unk4BC = GetShotWeapon(data->unk4B8);
            object->velocity.x = object->velocity.y = object->velocity.z = 0;
            object->heading = object->targetHeading = (object->heading + 0x40) & 0xFFF;
            MakeRotationY(&object->rotation, object->heading + 0x800);
            return 1;
        }
        if (object->flags & 0x4000000) {
            return 0;
        }
        data->unk4B8->timer = 1;
    } else {
        if (held) {
            return 0;
        }
        if (!(object->flags & 0x4000000)) {
            return 0;
        }
        object->flags &= ~0x4000000;
    }
    func_800443A4(object, data->unk4BC);
    clone = data->side->objects[1];
    if (clone != NULL) {
        clone->nodeFlags &= ~NODE_FREE;
        clone = CloneObject(clone);
        if (clone != NULL) {
            *(MATRIX *)&clone->rotation = *(MATRIX *)&object->rotation;
            clone->lastPosition = clone->position;
            clone->flags = ((clone->flags | 0xC100500) & ~0xE0000) | 0x40000;
            clone->unk74 = clone->unk76 = clone->unk78 = clone->unk7A = 0x500;
            clone->timer = 30;
            clone->updateIndex = 11;
            clone->unkA4.value = 1;
            *(u32 *)&clone->red = 0x808080;
            clone->animData = NULL;
        }
    }
    return 0;
}

void ApplyInput(Object *object, WarriorData *data)
{
    s32 input = data->mover.input;
    Vec3 velocity;
    s32 i;

    if ((s8)CatchShot(object, data, 1)) {
        input |= 0xF000;
    }
    if (g_flags & 0xC00000) {
        velocity.x = velocity.y = velocity.z = 0;
        FaceVelocity(object, &velocity, data->mover.unk12);
        for (i = 6; i >= 0; i--) {
            data->mover.effects[i].unk00 = NULL;
        }
    } else if (input == -1) {
        for (i = 6; i >= 0; i--) {
            data->mover.effects[i].unk00 = NULL;
        }
    } else {
        if ((input & 0xA000) == 0xA000) {
            if (!(g_flags & 2)) {
                velocity = object->velocity;
                velocity.y = 0;
            } else {
                velocity = object->lastStep;
                input &= ~0xA000;
                velocity.y = 0;
            }
            NormalizeToScratch(velocity.x, 0, velocity.z);
            velocity.x = SCRATCHPAD->normal.vx;
            velocity.y = SCRATCHPAD->normal.vy;
            velocity.z = SCRATCHPAD->normal.vz;
        } else {
            ButtonsToDirection(&velocity, input);
        }
        UpdateVelocity(object, &velocity, input);
    }
    data->threat = 0;
    data->other = NULL;
    data->opponent = 0;
    data->flags &= 0x3C037F;
    UpdateWeaponSlots(data->weapons, 3, data->energy);
}

/* Who answers a change of a kind that reached a warrior: the enemy if it can, or the warrior. */
static __inline__ void AnswerChange(Object *object, WarriorData *data, s32 kind)
{
    if (data->mover.totals[kind] != 0) {
        Object *enemy = GetSideObject(1 - data->side->side);
        WarriorData *enemyData = enemy->data;
        Object *target = object;
        WarriorData *targetData = data;

        if (g_characterHandlers[enemyData->side->character](enemy, 17, 0)) {
            target = enemy;
            targetData = enemyData;
        }
        if (g_characterHandlers[targetData->side->character](target, 17, data->mover.totals[kind])) {
            data->mover.totals[kind] = 0;
        }
    }
}

static __inline__ void SetFlight(MoverData *mover, s32 mode, s32 speed)
{
    mover->unk05 = 0;
    mover->unk04 = mode;
    mover->unk48 = speed;
}

#define HEIGHT(object) ((object)->position.y - (object)->unkC8->position.y)
#define FLIGHT_BUTTON g_actionButtons[3]
#define RELEASE_FLIGHT_BUTTON(data)                 \
    do {                                            \
        (data)->mover.input &= ~FLIGHT_BUTTON;      \
    } while (0)

/* What a warrior does at each frame: the player's input, and the flight. */
void UpdateWarriorInput(Object *object, WarriorData *data)
{
    s8 attacking;
    s8 once;
    s32 height;

    if (data->unk3F8 == 0 && object->timer != 0) {
        object->timer--;
        SetObjectFade(object, object->timer, 1);
    }
    SumStatChanges(&data->mover, data->health > 0 && data->unk3F8 < 4);
    AnswerChange(object, data, 7);
    AnswerChange(object, data, 5);
    if (data->unk3D6 > 0) {
        data->unk3D6--;
    } else if (data->unk3D6 < 0) {
        data->unk3D6++;
    }
    attacking = data->flags & 1;
    data->mover.input = g_characterHandlers[data->side->character](object, 11, 0);
    BounceOffPushPart(object, data);
    if (g_flags & 0x400002) {
        if (data->side->flags & 1) {
            if (data->unk3D6 != 0 || (g_flags & 0xC00000)) {
                object->flags &= ~0x20;
                data->mover.unk48 = 0;
            } else if (!(object->flags & 0x20)) {
                func_8004F21C(object);
                data->mover.unk04 = 0;
                object->flags |= 0x20;
            } else {
                height = HEIGHT(object) - 0xA000;
                data->mover.unk04 = 0;
                if (height < 0) {
                    if (height < -0x1000) {
                        data->mover.unk48 = 0x1000;
                    } else {
                        data->mover.unk48 = -height;
                    }
                } else if (height > 0) {
                    if (height > 0x1000) {
                        data->mover.unk48 = -0x1000;
                    } else {
                        data->mover.unk48 = -height;
                    }
                } else {
                    data->mover.unk48 = 0;
                }
            }
        }
        return;
    }
    data->flags &= ~0x100000;
    once = 0;
    if (!(data->side->flags & 1) || data->side->unkB4 > 0) {
        once = 1;
    }
    if (data->unk3C8 != 0) {
        if (--data->unk3C8 == 0) {
            SetFlight(&data->mover, 1, data->unk3CC);
            object->flags |= 0x20;
        }
    } else if (!(data->mover.input & FLIGHT_BUTTON)) {
        if (!once && data->unk3D3 >= 0) {
            StopSfx(data->side->sounds, 0, data->unk3D3);
            data->unk3D3 = -1;
        }
        if (object->flags & 0x20) {
            data->flags &= ~0x80000;
            if (data->mover.unk04 == 1) {
                data->mover.unk05 = 0;
                data->mover.unk04 = 0;
            }
        }
    } else if (!(object->flags & 0x20) &&
               (!(data->side->flags & 2) || data->energy >= data->side->unkB4)) {
        if ((once && attacking) || !(s8)func_8004F21C(object)) {
            RELEASE_FLIGHT_BUTTON(data);
        } else {
            data->unk3C8 = data->side->unk3D;
            if (data->unk3C8 != 0) {
                data->unk3CC = data->mover.unk48;
                data->mover.unk48 = 0;
            } else {
                SetFlight(&data->mover, 1, data->mover.unk48);
                object->flags |= 0x20;
            }
            if (data->side->flags & 2) {
                data->energy -= data->side->unkB4;
            }
            if (once) {
                QueueBankSfx(data->side->sounds, 0);
            }
        }
    } else if ((data->side->flags & 1) && !(data->flags & 0x80000)) {
        s32 cost = data->side->unkB4;

        if (cost < 0) {
            cost = -cost;
        }
        if (data->energy >= cost) {
            data->energy -= cost;
            data->flags |= 0x100000;
            if (data->side->unkB4 > 0) {
                QueueBankSfx(data->side->sounds, 0);
            }
            height = HEIGHT(object) - data->mover.totals[2] * data->side->unkB6;
            if (height < 0) {
                data->mover.unk05 = 0;
                data->mover.unk04 = 2;
            } else if (-data->mover.unk48 >= height) {
                SetFlight(&data->mover, 0, -height);
            } else if (data->mover.unk04 != -1) {
                data->mover.unk04 = -1;
                data->mover.unk48 = 0;
            }
        }
        if (data->side->unkB4 > 0) {
            data->flags |= 0x80000;
        } else if (data->unk3D3 == -1) {
            data->unk3D3 = StartBankSfx(data->side->sounds, 0, -1, -1);
        }
    }
    if ((data->side->flags & 0x21) == 1 &&
        HEIGHT(object) - data->mover.totals[2] * data->side->unkB6 > 0) {
        RELEASE_FLIGHT_BUTTON(data);
        data->mover.unk04 = -1;
        if (data->mover.unk48 > 0) {
            data->mover.unk48 = 0;
        }
    }
}

__inline__ void ReadAttackButtons(Object *object, WarriorData *data)
{
    Object *other;
    s32 i;

    if (g_flags & 0xC06002 || g_fadeFrames != 0) {
        return;
    }
    other = GetSideObject(1 - data->side->side);
    if (other != NULL && other->holder == object) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (!(data->mover.input & g_actionButtons[i])) {
            data->flags &= ~(0x10 << i);
        } else if (!(data->flags & (0x10 << i))) {
            data->flags |= 2 << i;
            if ((s16)data->side->flags & (0x100 << i)) {
                data->flags |= 0x10 << i;
            }
        }
    }
}

void SteerWarrior(Object *object)
{
    UpdateWarriorInput(object, object->data);
    ReadAttackButtons(object, object->data);
    ApplyInput(object, object->data);
}

void SteerEnteringWarrior(Object *object)
{
    WarriorData *data = object->data;
    Object *holder;
    Entry *entry;
    s32 grounded;

    SumStatChanges(data, data->health > 0 && data->unk3F8 < 4);
    holder = object->holder;
    entry = &data->entry;
    if (holder != NULL) {
        if (holder->updateIndex == 3) {
            return;
        }
        data->entry.delay = 1;
    }
    if (data->entry.delay < 0) {
        data->entry.delay++;
        if (data->entry.delay == 0) {
            PlaceEffect(3, &data->entry.position);
        }
    } else {
        data->entry.delay--;
    }
    if (entry->delay == 0) {
        if (holder == NULL) {
            object->position = entry->position;
        }
        object->nodeFlags &= ~(NODE_HIDDEN | 0x04);
        object->controlIndex = data->side->side + 1;
        object->updateIndex = data->side->side + 1;
        object->kind = OBJECT_WARRIOR;
        object->velocity = entry->velocity;
        ResetTracks(object);
        grounded = (object->flags & 0x20) ^ 0x20;
        object->flags |= 0x20;
        object->position.y -= 0x800;
        do {
            object->ground = NULL;
            object->position.y += 0x800;
            SnapToGround(object);
        } while (object->ground == NULL && holder == NULL);
        object->flags = (object->flags & ~0x100) ^ grounded;
        if (!(object->flags & 0x20)) {
            data->mover.unk48 = 0;
            data->mover.unk05 = 0;
            data->mover.unk04 = 0;
            ProjectOntoFace(object->ground, object->groundIndex, &object->position,
                            &object->position);
        }
    }
    g_characterHandlers[data->side->character](object, 16, (s32)entry);
}

/* What a fighter does at each frame, before its animation is chosen. */
void UpdateWarriorState(Object *object, WarriorData *data)
{
    Object *enemy = GetSideObject(1 - data->side->side);
    MoverData *mover = &data->mover;
    s32 change;
    s32 shield;
    s32 state;

    if (mover->effects[2].unk00 == NULL && data->entry.unk00 != NULL) {
        data->mover.effects[1].unk00 = data->entry.unk00;
        data->entry.unk00 = NULL;
    }
    if (object->flags & 0x40) {
        if (data->side->unkBE != 0) {
            ShakeCamera(data->side->unkBE);
        }
        data->unk3D2 = 0;
        QueueBankSfx(data->side->sounds, 1);
    } else if (!(object->flags & 0x20) || object->holder != NULL) {
        data->unk3D2 = 0;
    } else if (data->unk3D2 != 0) {
        data->unk3D2--;
    }
    state = UpdateMover(object, mover, &change);
    if (state == 1) {
        if (!(data->flags & 0x100)) {
            mover->move = data->side->move;
            RESET_TURN_RATE(&data->mover);
        }
    } else if (state == -1) {
        PlaceAtStart(object, enemy, data->side->side);
    }
    if (enemy != NULL) {
        WarriorData *enemyData = enemy->data;

        /* The two blocks keep the compiler from mixing these steps with the tests. */
        do {
            change += enemyData->mover.totals[4];
        } while (0);
        if (enemy->holder == object) {
            /* The match needs this loop: perhaps a macro. */
            do {
                if (mover->unk10 == 0 && mover->totals[10] == 0) {
                    g_characterHandlers[enemyData->side->character](enemy, 8, (s32)&shield);
                    change -= shield;
                }
            } while (0);
            data->flags &= ~0xE;
        }
    }
    if (change < 0) {
        if (!(g_flags & 0x80000)) {
            change = 0;
        } else if (g_flags & (8 >> data->side->side)) {
            if (g_settings.unk00 == 0) {
                change >>= 1;
            } else if (g_settings.unk00 == 1) {
                change = change * 3 >> 2;
            }
        }
    } else if (change > 0 && (g_flags & (4 << data->side->side))) {
        if (g_settings.unk00 == 0) {
            change >>= 1;
        } else if (g_settings.unk00 == 1) {
            change = change * 3 >> 2;
        }
    }
    data->health += change;
    if (data->health <= 0) {
        object->flags &= ~0x4000000;
    }
    CatchShot(object, data, 0);
    if (mover->unk08 == 7) {
        data->unk3D6 = 0;
        if (mover->unk10 == 0 && mover->totals[10] == 0) {
            QueueBankSfx(data->side->sounds, 2);
        }
    }
    if (data->health <= 0) {
        if (data->unk3F8 != 1) {
            SetBattleHealth(data->side->side, 0);
            data->health = -0x1400;
            object->overrideIndex = 1;
            object->nodeFlags &= ~5;
            data->unk3F8 = 1;
            data->unk3FA = 300;
            g_characterHandlers[data->side->character](object, 3, 0);
        }
        return;
    }
    if (data->health > data->maxHealth) {
        data->health = data->maxHealth;
    }
    if (data->unk3F8 >= 4) {
        UpdateVictory(object, data);
        return;
    }
    if (enemy != NULL && object->holder == enemy) {
        if (enemy->updateIndex == 3) {
            object->controlIndex = 0;
            object->updateIndex = 3;
            object->kind = 0;
            object->flags |= 0x100;
            object->nodeFlags |= 1;
            data->opponent = data->other = data->threat = NULL;
            UpdateWeaponSlots(data->weapons, 3, data->energy);
        }
    } else if (data->entry.unk06 == 0) {
        ScenePlace *place = mover->effects[2].unk00;

        if (place != NULL) {
            object->velocity.x = object->velocity.y = object->velocity.z = 0;
            object->flags &= ~0x20;
            if (place->unk53 == 22) {
                WarpWarrior(object, NULL, -7);
                data->entry.unk00 = (ObjectNode *)place;
            } else {
                WarpWarrior(object, &((ScenePlace *)place->unk5C)->position, -7);
            }
        }
    }
    if (data->mover.unk0C != 0 && !(g_time & 3)) {
        PlaceEffect(4, &object->position);
    }
}

/* Numbers of animations. */
#define IS_JUMP(anim) ((anim) >= 3 && (anim) <= 4)
#define IS_ATTACK(anim) ((anim) >= 5 && (anim) <= 7)

/* Which animation a warrior should show now. */
void ChooseWarriorAnim(Object *object, WarriorData *data)
{
    s32 anim;
    s32 last;
    s32 attack LEFTOVER(0);
    s32 i;

    anim = GetAnimIndex(object);
    last = anim;
    if (object->flags & 4) {
        last = -1;
    } else if (object->flags & 0x4000000) {
        return;
    }
    if (IS_JUMP(last) || last == 9 || IS_ATTACK(last)) {
        attack = GetAnimProgress(object);
        if (attack >= 0x1000) {
            if (IS_ATTACK(last)) {
                RESET_TURN_RATE(&data->mover);
            }
            last = -1;
        }
    }
    if ((anim == 9 && attack < 0x1000) || anim == 1) {
        return;
    }
    attack = -1;
    if (data->flags & 0x200000) {
        anim = 11;
    } else {
        s32 answer = g_characterHandlers[data->side->character](object, 6, 0);

        if (answer != -1) {
            anim = (s16)answer;
            attack = answer >> 16;
        } else if ((object->flags & 0x4020) == 0x20) {
            if (data->mover.unk04 > 0 && data->mover.unk05 < 2) {
                goto jump;
            }
            if (!IS_JUMP(last) && !IS_ATTACK(last)) {
                anim = 8;
            }
        } else if (data->unk3C8 != 0) {
            if (last != 3) {
jump:
                anim = 3;
                last = -1;
            }
        } else if ((data->mover.input & 0xF000) && data->unk3D6 == 0 &&
                   (!(data->flags & 0x10) || !func_800436B0(data->side->weapons[0])) &&
                   (!(data->flags & 0x20) || !func_800436B0(data->side->weapons[1])) &&
                   (!(data->flags & 0x40) || !func_800436B0(data->side->weapons[2])) &&
                   !(g_flags & 0x21004C80) &&
                   (!(object->flags & 0x20) || object->velocity.y >= 0)) {
            anim = 2;
        } else if (last != 4 && !IS_ATTACK(last) && last != 9) {
            if (object->velocity.x != 0 || object->velocity.z != 0 || (object->flags & 0x20)) {
                anim = 10;
            } else {
                anim = 0;
            }
        }
    }
    if (data->flags & 0xE) {
        s32 found = -1;

        for (i = 0; i < 3; i++) {
            if ((data->flags & (2 << i)) && data->side->weapons[i] != NULL) {
                found = i + 5;
            }
        }
        if (found != -1 && ((Anim **)object->animData)[found] == NULL) {
            found = 5;
        }
        attack = found;
        data->flags &= ~0xE;
    }
    if (data->unk3D2 != 0) {
        anim = 15;
    } else if (data->mover.unk08 != 0) {
        anim = 4;
    }
    if (attack != -1) {
        Anim *shown = ((Anim **)object->animData)[attack];

        if (shown->flags & 4) {
            anim = attack;
        } else if (!(anim >= 2 && anim <= 3) || (shown->flags & 1)) {
            QueueAnimEvent(attack);
        }
    }
    if (anim != last) {
        Anim *shown = ((Anim **)object->animData)[anim];

        if (shown != NULL) {
            if (shown->flags & 4) {
                data->unk3D6 = -shown->frameCount;
            }
            QueueAnimEvent(anim);
        }
    }
}

static __inline__ s16 Regain(WarriorData *data, s32 energy)
{
    Side *side = data->side;
    s32 step;

    if ((g_flags & (4 << side->side)) && (u8)g_settings.unk00 < 2) {
        if ((u8)g_settings.unk00 == 0) {
            step = side->unk9C >> 1;
        } else {
            step = side->unk9C * 3 >> 2;
        }
    } else {
        step = data->side->unk9C;
    }
    return energy + step;
}

void UpdateWarriorEnergy(Object *object, WarriorData *data)
{
    if (data->unk3F8 < 4) {
        data->energy += data->mover.totals[9] - data->mover.totals[3];
        if (data->unk3D0 == 0) {
            if (!(data->side->flags & 0x10) || !(object->flags & 0x20)) {
                data->unk3D0 = data->side->unk9E;
                data->energy = Regain(data, data->energy);
            }
        } else {
            data->unk3D0--;
        }
        if (data->fullEnergyFrames != 0) {
            if (--data->fullEnergyFrames != 0) {
                data->energy = data->maxEnergy;
            } else if (data->unk4A4 != NULL) {
                FadeAwayObject(data->unk4A4, 15);
                data->unk4A4->updateIndex = 11;
                data->unk4A4 = NULL;
            }
        } else if (data->energy < 0) {
            data->energy = 0;
        } else if (data->energy > data->maxEnergy) {
            data->energy = data->maxEnergy;
        }
    }
    ChooseWarriorAnim(object, data);
}

void UpdateWarriorWeapons(Object *object, WarriorData *data)
{
    s32 i;

    if (data->unk3F8 == 0 && !(g_flags & 2)) {
        for (i = 0; i < 3; i++) {
            data->unk474[i] = NULL;
            if (data->flags & (2 << i)) {
                Weapon *weapon;

                if (data->weapons[i].unk06 == 0
                    && ((weapon = data->weapons[i].weapon) == NULL || (s8)CanFireWeapon(object, weapon))) {
                    {
                        if (weapon != NULL) {
                            if (data->energy < GetWeaponCost(weapon)) {
                                data->flags = (data->flags | 0x80) & ~(2 << i);
                            } else {
                                Object *projectile;

                                data->energy -= GetWeaponCost(weapon);
                                projectile = FireWeaponShots(object, object, &data->weapons[i]);
                                data->unk474[i] = projectile;
                                if (projectile != NULL) {
                                    if ((projectile->nodeFlags & NODE_HIDDEN) && func_800437FC(projectile)) {
                                        data->unk480[i] = projectile;
                                        data->unk48C[i] = D_800DE948;
                                        data->unk498[i] = g_time + projectile->timer;
                                    } else if (func_800436DC(weapon)) {
                                        data->unk480[i] = projectile;
                                    }
                                }
                            }
                        }
                    }
                } else {
                    data->flags &= ~(2 << i);
                }
            }
        }
    }
}

void StepWarrior(Object *object)
{
    UpdateWarriorState(object, object->data);
    UpdateWarriorWeapons(object, object->data);
    UpdateWarriorEnergy(object, object->data);
}

void GetFighterInfo(s32 side, FighterInfo *info)
{
    Object *object;
    Side *state;
    /* Needed for a match: the original leaves room on its stack for it. Its purpose is unknown. */
    s32 unused[2];

    info->side = side;
    info->flags = 1;
    if (g_loadKind[side] == 0 && (object = GetSideObject(side)) != NULL) {
        WarriorData *data = object->data;

        state = data->side;
        info->character = state->character;
        if (!(g_flags & 0x40002) || !LoadFightHealth(side, (FightHealth *)&info->health)) {
            info->maxHealth = state->maxHealth;
            info->maxEnergy = state->maxEnergy;
        }
        info->health = data->health;
        info->energy = data->energy;
        if (data->health < 150) {
            info->flags |= 0x02;
        }
        if (data->flags & 0x80) {
            info->flags |= 0x04;
        }
        if (data->mover.unk0A != 0) {
            info->flags |= 0x08;
        }
        if (data->mover.unk10 > 0) {
            info->flags |= 0x10;
        }
        if (data->fullEnergyFrames != 0 || data->mover.totals[9] != 0) {
            info->flags |= 0x20;
        }
        if (data->mover.unk0C != 0) {
            info->flags |= 0x40;
        }
        __builtin_memcpy(&info->unk0C, (s32 *)state->shotCosts, 6);
    } else {
        Side *sides = g_characters;
        s32 character = g_sideCharacters[side];

        info->character = character;
        state = sides + character;
        if (!(g_flags & 0x40002) || !LoadFightHealth(side, (FightHealth *)&info->health)) {
            info->health = info->maxHealth = state->maxHealth;
            info->energy = info->maxEnergy = state->maxEnergy;
        }
        FillData((u8 *)&info->unk0C, 0xFF, 6);
    }
}

s32 IsSideDefeated(s32 side)
{
    Object *object;
    WarriorData *data;

    if (side != -1) {
        object = GetSideObject(side);
        if (object != NULL) {
            data = object->data;
            if ((u32)(data->unk3F8 - 2) < 2) {
                return 1;
            }
        }
    }
    return 0;
}

Object *GetSideObject(s32 side)
{
    return g_sides[side].object;
}

void RequestCharacter(s32 side, s32 character)
{
    D_800E03E4 = side;
    g_sideCharacters[side] = character;
    g_loadKind[side] = 1;
    g_unloadNeeded[side] = 1;
}

void BindAnimTracks(void *data, ObjectNode *root, ObjectNode *parent, s32 mode)
{
    ObjectNode *node;
    s32 i;
    s32 nodeMode;
    KeyTrack *track;

    for (node = parent->child; node != NULL; node = node->next) {
        Anim *anim = data;

        nodeMode = mode;
        for (i = 0; i < 4; i++) {
            s8 index = node->anim.indices[i];

            if (index >= 0
                && (anim->tracks[i][index].keys != NO_TRACK
                    || (i == 2 && (s32)anim->tracks[2][index].length < anim->frameCount << 7))) {
                break;
            }
        }
        switch (node->kind) {
        case 5:
            if ((s8)node->unk53 >= 0 && anim->tracks[4][(s8)node->unk53].keys != NO_TRACK) {
                i = 0;
            }
            break;
        case 8:
            if (((s8)node->unk52 >= 0 && anim->tracks[5][(s8)node->unk52].keys != NO_TRACK)
                || ((s8)node->unk53 >= 0 && anim->tracks[5][(s8)node->unk53].keys != NO_TRACK)) {
                i = 0;
            }
            break;
        }
        if (i < 4) {
            if (parent == root && node->kind == 5) {
                anim->flags |= 8;
                return;
            }
            nodeMode = 2;
        }
        track = &anim->tracks[1][node->anim.indices[1]];
        if (nodeMode == 2) {
            track->flags |= 8;
        } else {
            track->flags &= ~8;
        }
        BindAnimTracks(data, root, node, nodeMode);
    }
}

/* A file of a character. */
static __inline__ s32 CharacterFile(s32 character, s32 index)
{
    return g_characterFileStarts[character] + index;
}

/* Where the files of the fighter of a side are loaded to. */
static __inline__ u8 *FighterMemory(s32 side)
{
    return g_loadBuffer + (side * 0x26800 + 0x42000);
}

/* The files of the character that is being loaded. */
static __inline__ s32 FileSize(s32 index)
{
    return GetFileSize(g_nextFile + index);
}

static __inline__ u8 *LoadedFile(s32 index)
{
    return g_fileData + GetFileOffset(g_nextFile + index);
}

/* Turns the kind of weapon in the file, -1 for none, into the weapon. */
#define FIND_WEAPON(slot, side)                          \
    {                                                    \
        if ((s32)(slot) != -1) {                         \
            (slot) = LoadWeapon(side, (s32)(slot));   \
        } else {                                         \
            (slot) = NULL;                               \
        }                                                \
    }

/* Turns an offset from the start of an object into an address. */
#define RELOCATE(pointer, object)                               \
    {                                                           \
        if ((pointer) != NULL) {                                \
            (pointer) = (void *)((s32)(object) + (s32)(pointer)); \
        }                                                       \
    }

/* Sets up a fighter from the files of its character. */
void SetUpFighter(s32 side, s32 character)
{
    Side *fighter = &g_sides[side];
    Object *object;
    WarriorData *data;
    ImageBank *bank;
    s32 i;

    g_nextFile = 0;
    g_fileTable = (PkgEntry *)(g_fileData = FighterMemory(side));
    *fighter = g_characters[character];
    /* i is reused for which of the two sound files it is. */
    i = (g_flags & 0x400002) == 2;
    if (FileSize(i + 3) > 0) {
        SetSoundBankSlot(i ? side + 3 : side + 5);
        fighter->sounds = RelocateSfxBank((SfxBank *)(LoadedFile(i + 3)));
        fighter->flags |= 0x40 << i;
    } else {
        fighter->sounds = NULL;
    }
    bank = (ImageBank *)LoadedFile(2);
    D_800DE8DC = (Tint *)fighter->tints[side];
    RelocateImageBankAs((s32)bank, side + 2);
    D_800DE8DC = NULL;
    SetImageBank(side, bank);
    object = fighter->object = fighter->objects[0] = (Object *)LoadedFile(0);
    object->flags |= 0x10;
    RelocateObjectFile(object, bank);
    data = object->data;
    if (data != NULL) {
        data->side = fighter;
        data->unk4C0 = data + 1;
    }
    RelocateModels((s32 *)LoadedFile(1), (Model **)fighter->anims, 16);
    g_nextFile += 5;
    for (i = 0; i < 16; i++) {
        if (fighter->anims[i] != NULL && (fighter->anims[i]->flags & 1)) {
            BindAnimTracks(fighter->anims[i], object, object, 1);
            if (fighter->anims[i]->flags & 8) {
                fighter->anims[i]->flags &= ~9;
            }
        }
    }
    for (i = 1; i < 3; i++) {
        if (GetFileSize(g_nextFile) > 0) {
            fighter->objects[i] = (Object *)(g_fileData + GetFileOffset(g_nextFile));
            RelocateObjectFile(fighter->objects[i], bank);
        }
        g_nextFile++;
    }
    RELOCATE(data->unk4B0, object);
    RELOCATE(data->unk4B4, object);
    SetSoundBankSlot(side + 5);
    for (i = 0; i < 3; i++) {
        FIND_WEAPON(fighter->weapons[i], side);
        data->weapons[i].weapon = fighter->weapons[i];
        RELOCATE(data->weapons[i].unk08, object);
    }
    FIND_WEAPON(fighter->unkAC, side);
    data->unk45C.weapon = fighter->unkAC;
    RELOCATE(data->unk45C.unk08, object);
    SetSoundBankSlot(side + 3);
    for (i = 0; i < 1; i++) {
        FIND_WEAPON(fighter->unkB0[i], side);
    }
    for (i = 0; i < 3; i++) {
        if (data->weapons[i].weapon != NULL) {
            fighter->shotCosts[i] = GetWeaponCost(data->weapons[i].weapon);
        } else {
            fighter->shotCosts[i] = -1;
        }
    }
    g_characterHandlers[character](object, 1, 0);
    g_loadingSide[0] = -1;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/fighters", LoadCharacterFiles);
#else
/* What is left: six words: in case 4 the register of place->y + place->h and that of the shifted part.y
 * are swapped ($v0 and $v1). The `do { } while (0)` around the switch and the `break`s for `return 0`
 * give the delay slots. Tried: about 250 forms of the comparison, and random changes. */
/* Loads the files of a character for a side, one step at each call. */
s8 LoadCharacterFiles(s32 side, s32 character)
{
    RECT part;

    if (g_loadingSide[0] != -1 && g_loadingSide[0] != side) {
        return 0;
    }
    do {
    switch ((s8)(g_fighterLoadStep[side] - 1)) {
    case 0:
        if (D_800E03EF[side] == 0) {
            g_loadingSide[0] = side;
            ReadPackageFile(g_nextFile = CharacterFile(character, 0),
                          g_fileData = FighterMemory(side), 0);
            g_fighterLoadStep[side] = 2;
            g_loadPartStep[0] = 0;
            break;
        }
        break;
    case 1:
        if (!IsReadDone()) {
            break;
        }
        if (D_800E03EF[side] != 0) {
            break;
        }
        g_fighterLoadStep[side] = 5;
        /* fall through */
    case 4: {
        RECT *place = &g_portraitRects[side];
        s32 file;
        u16 *data;
        s32 size;

        part.y = place->y + g_loadPartStep[0] * 16;
        if (part.y >= place->y + place->h) {
            g_loadPartStep[0] = 0;
            file = g_nextFile + 1;
            if ((g_flags & 0x400002) == 2) {
                file = g_nextFile + 2;
            }
            ReadPackageFile(file, g_fileData, 0);
            g_fighterLoadStep[side] = 3;
            break;
        }
        part.x = place->x;
        part.w = place->w;
        part.h = 16;
        if (part.y + 16 > place->y + place->h) {
            part.h = place->y + place->h - part.y;
        }
        data = (u16 *)(g_fileData + GetFileOffset(0));
        size = part.w * 16;
        data += g_loadPartStep[0] * size;
        LoadImage(&part, (u32 *)data);
        g_loadPartStep[0]++;
        break;
    }
    case 2:
        if (!IsReadDone()) {
            break;
        }
        if (D_800E03EF[side] != 0) {
            break;
        }
        SetSoundBankSlot((g_flags & 0x400002) == 2 ? side + 3 : side + 5);
        TransferSamples(g_fileData + GetFileOffset(0), GetFileSize(0));
        g_fighterLoadStep[side] = 6;
        /* fall through */
    case 5:
        if (!IsSampleTransferDone()) {
            break;
        }
        if (D_800E03EF[side] == 0) {
            ReadPackageFile(g_nextFile + 3, g_fileData = FighterMemory(side), 0);
            g_fighterLoadStep[side] = 4;
            break;
        }
        break;
    case 3:
        if (!IsReadDone()) {
            break;
        }
        if (D_800E03EF[side] == 0) {
            g_fighterLoadStep[side] = 7;
            return 1;
        }
        break;
    }
    } while (0);
    return 0;
}
#endif

/* Loads one of the two sound banks of a side's character, a step at each call. 1 once it is in.
 * The other side's memory is the buffer. */
s32 LoadFighterSounds(s32 side, s32 second)
{
    WarriorData *data;
    s32 bit;
    s32 bank;

    second = second != 0;
    switch (g_loadPartStep[0]) {
    case 0:
        data = g_sides[side].object->data;
        g_fileData = ReadPackageFile(CharacterFile(data->side->character, second + 1),
                                    FighterMemory(1 - side), 0);
        g_loadPartStep[0] = 1;
        break;
    case 1:
        if (IsReadDone()) {
            bank = side + 3;
            if (!second) {
                StopMusic();
                bank = side + 5;
            }
            SetSoundBankSlot(bank);
            TransferSamples(g_fileData + GetFileOffset(0), GetFileSize(0));
            g_loadingSide[1] = 2;
        }
        return 0;
    case 2:
        if (IsSampleTransferDone()) {
            data = g_sides[side].object->data;
            g_fileTable = (PkgEntry *)(g_fileData = FighterMemory(side));
            bit = 0x40 << second;
            if (!(data->side->flags & bit)) {
                data->side->sounds =
                    RelocateSfxBank((SfxBank *)(g_fileData + GetFileOffset(second + 3)));
                data->side->flags |= bit;
            }
            g_loadPartStep[0] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

__inline__ void FreeFighter(s32 side)
{
    Side *fighter = &g_sides[side];
    s32 i;

    StopBankSfx(fighter->sounds);
    for (i = 0; i < 3; i++) {
        if (fighter->weapons[i] != NULL) {
            FreeWeapon(fighter->weapons[i]);
        }
    }
    if (fighter->unkAC != NULL) {
        FreeWeapon(fighter->unkAC);
    }
    for (i = 0; i < 1; i++) {
        if (fighter->unkB0[i] != NULL) {
            FreeWeapon(fighter->unkB0[i]);
        }
    }
    fighter->object = NULL;
}

void LoadFighterModel(Object **objects, s32 side)
{
    Object *object;
    ImageBank *bank;

    if (GetFileSize(g_nextFile) > 0) {
        bank = g_imageBank;
        object = (Object *)(g_fileData + GetFileOffset(g_nextFile));
        RelocateObjectFile(object, bank);
        object->unkA4.value = 1;
        object->animData = NULL;
        object->flags |= 0x10000000;
        object->nodeFlags |= 8;
        if (object->unkC8 != NULL) {
            Side *fighter = g_characters + side;

            object->unkC8->unk54.word = g_gameSheets[fighter->sheet].id;
            object->unkC8->unk5C = fighter->unk38;
            object->unkC8->unk5E = fighter->unk3A;
        }
    } else {
        object = NULL;
    }
    objects[side] = object;
    g_nextFile++;
}

void ClearFighterSlot(Object **slots, s32 index)
{
    if (slots[index] != NULL) {
        slots[index] = NULL;
    }
}

s32 func_800582E4(Object **fighters, s32 arg)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fighters[i] = g_sides[i].object;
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
            || g_characterHandlers[((WarriorData *)fighters[i]->data)->side->character](fighters[i], 14,
                                                                             arg) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Name guessed. */
void ChangeFighterModel(s32 side, s16 event)
{
    Object *object = g_sides[side].object;
    Vec3 from;

    object->flags &= ~0x100;
    SetIntroCamera(object, event);
    g_fighterLoadStep[side] = 7;
    g_loadKind[side] = 1;
    from = object->position;
    StepFighterLoad(side, 2);
    object->velocity.x = object->position.x - from.x;
    object->velocity.y = object->position.y - from.y;
    object->velocity.z = object->position.z - from.z;
    object->position = from;
    SetCameraWait(0);
    object->ground = NULL;
    object->flags = (object->flags | 0x9100) & ~4;
}

s32 LoadNextFighter(void)
{
    s32 other;

    if (g_loadingSide[0] != -1) {
        if (g_loadKind[g_loadingSide[0]] == 0) {
            g_fighterLoadStep[g_loadingSide[0]] = 7;
        }
        if (StepFighterLoad(g_loadingSide[0], 1)) {
            other = 1 - g_loadingSide[0];
            StepFighterLoad(g_loadingSide[0], 2);
            if (g_sideCount == 1 || g_fighterLoadStep[other] == 8) {
                return 1;
            }
            if (g_flags & (0x400 << other)) {
                return 0;
            }
            g_loadingSide[0] = other;
        }
        return 0;
    }
    return 1;
}

/* Name guessed. */
void FinishFighterLoads(void)
{
    s32 i;

    if (g_flags & 0x8000000) {
        if (g_loadingSide[0] != -1) {
            if (g_loadKind[g_loadingSide[0]] == 0) {
                g_fighterLoadStep[g_loadingSide[0]] = 7;
            }
            StepFighterLoad(g_loadingSide[0], 2);
        }
        i = 0;
        do {
            if (g_loadKind[i] == 0) {
                g_fighterLoadStep[i] = 7;
            }
            StepFighterLoad(i, 0);
            StepFighterLoad(i, 2);
        } while (++i < 2);
    } else {
        for (i = 0; i < g_sideCount; i++) {
            g_fighterLoadStep[i] = 7;
            if ((g_flags & 0x40080) == 0x40000) {
                g_loadKind[i] = 1;
            }
            if (HasStageList() && !((g_sides + i)->flags & 8)) {
                g_loadKind[i] = 2;
            }
            StepFighterLoad(i, 2);
        }
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/fighters", ReadyFighter);
#else
/* What is left: one register: the yes/no value of FaceEnemy is in s5, the original has it in s1,
 * which data still holds where the scheduler puts the 1. Other places for the first assignment
 * move the lui of the 0xFFF1FFFF mask. */
/* Turns two warriors to each other. */
static __inline__ s32 FaceEnemy(Object *object, Object *enemy)
{
    s8 turned = 1;

    if (g_sideCount != 1) {
        if (enemy != NULL) {
            Vec3 way;
            s32 angle;

            VEC_SUB(&way, &object->position, &enemy->position);
            angle = VectorAngle(way.z, way.x);
            object->targetHeading = angle;
            object->heading = angle;
            angle = angle + 0x800;
            enemy->targetHeading = angle & 0xFFF;
        } else {
            turned = 0;
        }
    }
    return turned;
}

static __inline__ s32 HasAnimation(Object *object)
{
    s8 found = 0;

    if (GetAnimIndex(object) || GetAnimProgress(object) > 0) {
        found = 1;
    }
    return found;
}

/* Makes a fighter ready. Kind 0 only stops what it does, and kind 2 keeps its health. */
void ReadyFighter(s32 side, s32 kind)
{
    Side *fighter = &g_sides[side];
    WarriorData *data;
    Object *object;
    Object *enemy;
    s8 animated;

    fighter->side = side;
    fighter->character = g_sideCharacters[side];
    data = fighter->object->data;
    data->side = fighter;
    FillData((u8 *)&data->entry, 0, sizeof(Entry));
    FillData((u8 *)&data->unk3F8, 0, 4);
    data->flags = 0;
    data->unk3D3 = -1;
    if ((s8)kind != 0) {
        object = fighter->object;
        if ((s8)kind != 2) {
            if (!(g_flags & 0x40002) || !LoadFightHealth(side, (FightHealth *)&data->health)) {
                data->health = data->maxHealth = fighter->maxHealth;
                data->energy = data->maxEnergy = fighter->maxEnergy;
            }
        }
        data->unk3D0 = 0;
        data->fullEnergyFrames = 0;
        FillData((u8 *)data, 0, sizeof(MoverData));
        data->mover.unk4C = fighter->unkBC;
        object->controlIndex = side + 1;
        object->updateIndex = side + 1;
        object->kind = 1;
        object->overrideIndex = 0;
        object->animData = fighter->anims;
        animated = HasAnimation(object);
        ResetObject(object);
        object->ground = NULL;
        if (g_flags & 2) {
            do {
                D_8011DCB4[fighter->side] = SteerWarrior;
                g_updateHandlers[fighter->side + 1] = StepWarrior;
            } while (0);
            data->mover.move = *(MoveParams *)D_800DE778;
            RESET_TURN_RATE(&data->mover);
            fighter->flags &= ~4;
            object->flags |= 0x400;
            if ((s8)GetCurrentUnitPlace(side, &object->position, (u16 *)&object->heading)) {
                object->targetHeading = object->heading;
                SnapToGround(object);
            }
            if (animated) {
                SetAnimFrame(object, -0x180, 0);
            }
        } else {
            data->mover.move = fighter->move;
            RESET_TURN_RATE(&data->mover);
            enemy = g_sides[1 - side].object;
            if (enemy != NULL && !(((WarriorData *)enemy->data)->flags & 0x200)) {
                enemy = NULL;
            }
            PlaceAtStart(object, enemy, side);
            data->flags |= 0x200;
            object->timer = 15;
            object->red = 0;
            object->flags = ((object->flags | 0x108000) & ~0xE0000) | 0x40000;
            if (FaceEnemy(object, enemy)) {
                MakeRotationY(&object->rotation, object->heading + 0x800);
            }
            g_characterHandlers[g_sideCharacters[side]](object, 0, 0);
            if (g_flags & (4 << side)) {
                s32 character = g_sideCharacters[side];
                ScenePlace *place;

                if (character == 15) {
                    character = 8;
                } else if (character == 14) {
                    character = 11;
                }
                for (place = g_world->places[6]; place != NULL; place = place->next) {
                    if ((u8)place->unk5C == character) {
                        g_characterHandlers[g_sideCharacters[side]](object, 0, (s32)place);
                    }
                }
            }
        }
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x180;
        if (!(fighter->flags & 8)) {
            fighter->flags |= 8;
            LinkObject(fighter->object);
        }
    } else {
        data->mover.unk08 = 0;
        data->mover.unk05 = 0;
        FillData((u8 *)data->mover.contacts, 0, sizeof(data->mover.contacts));
        data->flags |= 0x200;
    }
}
#endif

s8 StepFighterLoad(s32 side, s32 event)
{
    if (event == 0) {
        g_loadPartStep[0] = 0;
        if (!IsReadDone()) {
            D_800E03EF[side] = 1;
            return 0;
        }
    start:
        if (g_unloadNeeded[side] != 0) {
            g_unloadNeeded[side] = 0;
            UnloadSide(side);
            g_fighterLoadStep[side] = 1;
        } else if (g_loadKind[side] == 0) {
            g_fighterLoadStep[side] = 7;
        }
    } else if (g_fighterLoadStep[side] == 8) {
        return 1;
    }
    if (D_800E03EF[side] != 0) {
        if (!IsReadDone()) {
            return 0;
        }
        D_800E03EF[side] = 0;
        goto start;
    }
    if (g_fighterLoadStep[side] != 0 && g_fighterLoadStep[side] != 7) {
        if (event == 2) {
            while (!LoadCharacterFiles(side, g_sideCharacters[side])) {
            }
        } else if (!LoadCharacterFiles(side, g_sideCharacters[side])) {
            return 0;
        }
    }
    if (event == 2 && g_fighterLoadStep[side] == 7) {
        if (g_sides[side].object == NULL) {
            SetUpFighter(side, g_sideCharacters[side]);
        }
        ReadyFighter(side, g_loadKind[side]);
        g_loadKind[side] = 0;
        g_fighterLoadStep[side] = 8;
    }
    return 1;
}

void UnloadSide(s32 side)
{
    if ((u8)(g_fighterLoadStep[side] - 2) < 3) {
        while (!(s8)IsReadDone()) {
        }
    }
    if (g_sides[side].object != NULL) {
        Side *fighter = &g_sides[side];

        if (fighter->flags & 8) {
            fighter->flags &= ~8;
            UnlinkObject(fighter->object);
        }
        FreeFighter(side);
    }
    g_fighterLoadStep[side] = 0;
    if (g_loadingSide[0] == side) {
        g_loadingSide[0] = -1;
    }
}

void RemoveWarrior(Object *object)
{
    WarriorData *data = object->data;

    data->side->flags &= ~8;
    UnloadSide(data->side->side);
}

/* Name guessed. */
void PutAwayFighters(void)
{
    s32 side;

    for (side = 0; side < 2; side++) {
        Side *fighter = &g_sides[side];
        Object *object = fighter->object;

        if (object != NULL) {
            WarriorData *data = object->data;

            if (g_flags & 0x40000) {
                StoreFightHealth(side, (FightHealth *)&data->health);
            }
            data->mover.unk10 = 0;
            if (HasStageList() && data->health > 0) {
                fighter->object->ground = NULL;
                if (fighter->flags & 8) {
                    fighter->flags &= ~8;
                    UnlinkObject(fighter->object);
                }
            } else if (!(g_flags & 0x40000) || data->health <= 0) {
                UnloadSide(side);
            } else {
                fighter->object->ground = NULL;
            }
        }
    }
}

/* Name guessed. */
void InitFighterFiles(void)
{
    g_loadingSide[0] = -1;
    D_801246E4 = SteerEnteringWarrior;
    D_8011B778 = UpdateDyingWarrior;
    D_8011D65C = ReactToNearby;
    D_8011B790 = SenseNearby;
    g_flags |= 0x80000;
    D_800DE774 = &g_fileData[GetFileOffset(++g_nextFile)];
    D_800DE778 = &g_fileData[GetFileOffset(++g_nextFile)];
    g_characters = (Side *)&g_fileData[GetFileOffset(++g_nextFile)];
    g_nextFile += 16;
}
