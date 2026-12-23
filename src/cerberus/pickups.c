#include "common.h"
#include "strategy.h"
#include "u_800539F8.h"
#include "pickups.h"
#include "gte.h"
#include "game_turn.h"
#include "random_trig.h"
#include "object_load.h"

void UnloadFighters(void)
{
    s32 side;

    for (side = 0; side < 2; side++) {
        UnloadSide(side);
    }
}

void LoadPickups(void)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (g_sceneData->pickups[i].source != NULL) {
            g_sceneData->pickups[i].source = LoadNextObject();
        }
    }
    D_801246FC = UpdatePickup;
    D_8011D66C = FilterPickupHit;
}

/* Throws a pickup from where the camera looks to an object. */
void ThrowPickup(Object *object)
{
    Object *pickup = CloneObject(g_sceneData->pickups[0].source);
    s32 speed; /* first the distance to go: the match needs one variable for both */

    if (pickup != NULL) {
        pickup->unkC2 = -1;
        pickup->updateIndex = 9;
        pickup->position = g_cameras[0].view.to;
        pickup->lastPosition = pickup->position;
        pickup->unk74 = pickup->unk76 = pickup->unk78 = pickup->unk7A = 0x180;
        pickup->velocity.x = object->position.x - pickup->position.x;
        pickup->velocity.y = object->position.y - pickup->position.y;
        pickup->velocity.z = object->position.z - pickup->position.z;
        speed = VEC_LENGTH(&pickup->velocity);
        pickup->timer = FixedMul(speed, 0x1000, 12);
        if (pickup->timer < 10) {
            pickup->timer = 10;
        } else if (pickup->timer > 60) {
            pickup->timer = 60;
        }
        pickup->heading = VectorAngle(-pickup->velocity.z, -pickup->velocity.x);
        MakeRotationY(&pickup->rotation, pickup->heading + 0x800);
        speed = 0x1000000 / (pickup->timer << 12);
        VEC_SCALE(&pickup->velocity, &pickup->velocity, speed, 12);
        pickup->heading = 0x1000;
        pickup->flags |= 0x400;
    }
}

s32 PickEmitterPoint(SoundEmitter *emitter, Vec3 *position, s32 event)
{
    if (event == 0) {
        Vec3 offset;
        RotMatrix saved;

        offset.x = NextRandom() % (emitter->unk54 * 2) - emitter->unk54;
        offset.y = NextRandom() % (emitter->unk56 * 2) - emitter->unk56;
        offset.z = NextRandom() % (emitter->unk58 * 2) - emitter->unk58;
        offset.x <<= 5;
        offset.y <<= 5;
        offset.z <<= 5;
        /* The match needs this loop: perhaps a macro. */
        do {
            gte_ReadRotMatrix(&saved);
        } while (0);
        gte_SetRotMatrix(&emitter->rotation);
        ApplyRotMatrixLV((VECTOR *)&offset, (VECTOR *)position);
        gte_SetRotMatrix(&saved);
        VEC_ADD(position, position, &emitter->position);
    }
    return 1;
}

/* Name guessed. */
s8 PlaceAtEmitter(Object *object, s32 kind, s32 slot)
{
    SoundEmitter *emitter = g_world->places[object->kind];
    SoundEmitter *found[10];
    u32 count = 0;
    s32 walls = 0;
    s32 free = 0;

    for (; emitter != NULL; emitter = emitter->unk00) {
        if (emitter->unk53 == kind && (slot < 0 || emitter->unk5C == slot)) {
            if (!(emitter->flags & 0x81)) {
                if ((s32)emitter->sound < 0) {
                    walls++;
                } else {
                    found[free++] = emitter;
                }
            }
            if ((s32)emitter->sound >= 0) {
                count++;
            }
        }
    }
    if (count != 0) {
        if (free != 0) {
            PlaceOnGround(object, found[NextRandom() % count], PickEmitterPoint);
            return 1;
        }
    } else {
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x180;
        do {
            PlaceOnGround(object, NULL, NULL);
            if (walls == 0) {
                return 1;
            }
            emitter = g_world->places[object->kind];
            for (; emitter != NULL; emitter = emitter->unk00) {
                if (!(emitter->flags & 0x81) && emitter->unk53 == kind
                    && (slot < 0 || emitter->unk5C == slot) && (s32)emitter->sound < 0) {
                    RotMatrix inverse;
                    Vec3 offset;
                    VECTOR inside;
                    RotMatrix saved;

                    offset.x = object->position.x - emitter->position.x;
                    offset.y = object->position.y - emitter->position.y;
                    offset.z = object->position.z - emitter->position.z;
                    TRANSPOSE_MATRIX(&emitter->rotation, &inverse);
                    ROTATE_VECTOR(&inverse, &offset, &inside, &saved);
                    if ((u32)(inside.vx + (emitter->unk54 << 5)) <= emitter->unk54 << 6
                        && (u32)(inside.vy + (emitter->unk56 << 5)) <= emitter->unk56 << 6
                        && (u32)(inside.vz + (emitter->unk58 << 5)) <= emitter->unk58 << 6) {
                        break;
                    }
                }
            }
        } while (emitter != NULL);
        return 1;
    }
    return 0;
}

s32 SpawnPickup(s32 slot)
{
    Object *object = CloneObject(g_sceneData->pickups[slot].source);

    if (object == NULL) {
        return 0;
    }
    if (object->unkC8 != NULL) {
        object->unkC8->flags &= ~NODE_HIDDEN;
    }
    object->unkC2 = slot;
    object->flags |= 0x520;
    object->timer = g_sceneData->pickups[slot].lifetime * 30;
    object->updateIndex = 9;
    object->kind = 5;
    if (!PlaceAtEmitter(object, 0x13, slot)) {
        object->nodeFlags |= NODE_DELETE | NODE_HIDDEN;
        return 0;
    }
    object->position.y += 0x6000;
    object->lastPosition = object->position;
    object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x180;
    ThrowPickup(object);
    QueueBankSfx(g_selectSounds, 0);
    return 1;
}

s32 GetPickupSlot(Object *object)
{
    return object->unkC2;
}

void UpdatePickupSpawns(void)
{
    PickupSlot *slot;
    s32 i;

    if (g_sceneData != NULL) {
        slot = &g_sceneData->pickups[1];
        if (g_sceneData->pickups[0].lifetime != 0) {
            i = 5;
            if (g_unkBA == -1) {
                do {
                    if (slot->lifetime != 0) {
                        slot->timer = (slot->delay + NextRandom() % slot->spread) * 30;
                    }
                    slot++;
                } while (--i != 0);
            } else {
                do {
                    if (slot->lifetime != 0 && --slot->timer == 0) {
                        if (!(s8)SpawnPickup(slot - g_sceneData->pickups)) {
                            slot->timer = 1;
                        } else {
                            slot->timer = (slot->delay + NextRandom() % slot->spread + slot->lifetime) * 30;
                        }
                    }
                    slot++;
                } while (--i != 0);
            }
        }
    }
}

void CollectPickup(Object *object, s32 time, Object *by)
{
    PickupSlot *slot = &g_sceneData->pickups[object->unkC2];
    ObjectNode *part;

    if (by->flags & 0x10) {
        QueueBankSfx(g_selectSounds, 1);
    }
    if ((object->timer = time) != 0) {
        if (by->kind == 1) {
            part = (ObjectNode *)by;
        } else {
            for (part = by->children; part != NULL; part = part->next) {
                if ((*(s32 *)&part->kind & 0x81FF) == 6) {
                    break;
                }
            }
        }
        object->kind = 0;
        AttachObject(object, by, part, 0);
        if (object->unkC8 != NULL) {
            object->unkC8->flags |= NODE_HIDDEN;
        }
    }
    slot->timer = (slot->delay + NextRandom() % slot->spread) * 30;
    g_pendingEvents[g_pendingEventCount++] = TwoCharId('0', object->unkC2 + '0') | 0x4000;
}

void UpdatePickup(Object *object)
{
    Object *holder = object->holder;

    if (holder != NULL && holder->overrideIndex == 1) {
        object->timer = 0;
    } else if (!(g_flags & 0x80) || object->unkC2 == -1) {
        object->timer--;
    }
    if (object->timer <= 0 || (g_flags & 0x1200)
        || ((g_flags & 0x80) && HasStageList())) {
        object->updateIndex = 0;
        object->nodeFlags |= NODE_DELETE;
    }
}

/* Name guessed. */
s32 FilterPickupHit(s32 unused, Object *object)
{
    if (object->unk50 == 3 && object->unk53 == 0x13 && (s32)object->unk60 < 0) {
        return -1;
    }
    return 0;
}
