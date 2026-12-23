#ifndef U_8005242C_H
#define U_8005242C_H

#include "object.h"
#include "u_8005BAE0.h"
#include "u_8004D55C.h"

void func_8005242C(Object *object);
void func_80052454(Object *object, Object **from, Object **to);
void func_800526F0(Object **slot);
void func_8009EB70(RotMatrix *rotation, s16 angle);
s32 func_800524D0(s16 wanted, s16 current, s16 step);
void func_80052548(Object *object, s16 target, s32 step);

/* func_800526F0 inlined, as other units have it. */
static __inline__ void ReleaseObject(Object **slot)
{
    if (*slot != NULL) {
        func_800522EC(*slot, 15);
        (*slot)->unk91 = 11;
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

void func_800525D4(Object *object, Vec3 *velocity, s32 maxTurn);

#endif
