#ifndef FIGHTERS_H
#define FIGHTERS_H

#include "object.h"
#include "random_trig.h"
#include "object_update.h"

/* A place in the scene where something can appear. It starts like an ObjectNode. */
typedef struct ScenePlace {
    struct ScenePlace *next;
    u8 unk04[0x1C];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x13];
    s8 unk53;  /* PLACE_START */
    s16 sizeX; /* of a box around position, 5 bits below the unit of positions */
    s16 sizeY;
    s16 sizeZ;
    s16 unk5A;
    s32 unk5C; /* names the ones that belong together */
} ScenePlace;

#define PLACE_START 0x1A

/* Where PickStartPoint puts an object. */
typedef struct {
    ScenePlace *place;
    Object *near; /* without a place: near this object, but not too near */
} StartPlace;

s32 PickStartPoint(StartPlace *start, Vec3 *position, s32 pass);
void PlaceAtStart(Object *object, Object *near, s32 kind);
void WarpWarrior(Object *object, Vec3 *to, s32 frames);
void ApplyPickup(Object *object, Object *pickup, MoverData *data);
void UnlinkObject(Object *object);
void MoveObjectToList(Object *object, Object **from, Object **to);
void DismissEffect(Object **slot);
void MakeRotationY(RotMatrix *rotation, s16 angle);
void TurnObjectTowards(Object *object, s16 target, s32 step);

/* DismissEffect inlined, as other units have it. */
static __inline__ void ReleaseObject(Object **slot)
{
    if (*slot != NULL) {
        FadeAwayObject(*slot, 15);
        (*slot)->updateIndex = 11;
        *slot = NULL;
    }
}

/* The new heading after turning from current towards target by at most half of range. */
static __inline__ s16 TurnTowards(s16 current, s16 target, s16 range)
{
    s32 step = range >> 1;
    s32 diff;

    if (step < 0x800) {
        diff = (step + (target - current)) & 0xFFF;
        if (range < diff) {
            if (((diff - step) & 0xFFF) > 0x800) {
                return (current - step) & 0xFFF;
            }
            return (current + step) & 0xFFF;
        }
    }
    return target;
}

void FaceVelocity(Object *object, Vec3 *velocity, s32 maxTurn);

#endif
