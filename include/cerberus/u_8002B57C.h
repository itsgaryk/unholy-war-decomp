#ifndef U_8002B57C_H
#define U_8002B57C_H

#include "object.h"

s32 func_8002F134(Object *object);
s32 func_8002F164(Object *object);
s32 func_8002BB58(Vec3 *direction, s32 *buttons);
extern s16 D_8012476A;

/* In u_800451F4. */
s8 func_80048E4C(Object *object, Vec3 *position, Vec3 *step, s16 arg3);

/* The animation data an object's unk7C points to, and where in it the object is. */
typedef struct {
    u8 unk00[8];
    s32 frameCount;
} Anim;

typedef struct {
    s32 frame;
    Anim *anim;
} AnimPlace;

/* unkA4 holds frame << 12 | animation << 4, or with bit 0 clear points to it. */
static __inline__ void GetAnimPlace(Object *object, AnimPlace *place)
{
    if (!(object->unkA4.value & 1)) {
        place->frame = object->unkA4.array[0] >> 12;
        place->anim = ((Anim **)object->unk7C)[(object->unkA4.array[0] >> 4) & 0xFF];
    } else {
        place->frame = object->unkA4.value >> 12;
        place->anim = object->unk7C;
    }
}

s32 func_8002F164(Object *object);

typedef struct {
    u8 unk00[0xC];
    u32 until; /* g_scratch.time up to which the target is kept */
    u8 unk10[4];
    Object *target;
} Chase;

Object *func_8002C1C4(Object *object, s32 arg1, Chase *chase, s32 range);
Object *func_8002C4BC(Object *object, WarriorData *data, Chase *chase);

#endif
