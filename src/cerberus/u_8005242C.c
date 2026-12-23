#include "common.h"
#include "u_8004D55C.h"
#include "u_8005240C.h"
#include "u_8005242C.h"

void func_8005242C(Object *object)
{
    func_80052454(object, &D_800DE8F0, NULL);
}

void func_80052454(Object *object, Object **from, Object **to)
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
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_800524D0);
#else
/* What is left: register use and the order of the tests. func_80052548 is probably func_800524D0 inlined; no signature tried gives either. */
s32 func_800524D0(s16 wanted, s16 current, s16 step)
{
    s32 limit;
    s32 distance;

    limit = step >> 1;
    if (current != 0x1000 && limit < 0x800) {
        distance = (limit + (wanted - current)) & 0xFFF;
        if (step < distance) {
            if (((distance - limit) & 0xFFF) > 0x800) {
                return (current - limit) & 0xFFF;
            }
            return (current + limit) & 0xFFF;
        }
    }
    return wanted;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_80052548);
#else
/* What is left: register use and the order of the tests. func_80052548 is probably func_800524D0 inlined; no signature tried gives either. */
void func_80052548(Object *object, s16 target, s32 step)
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
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_800525D4);
#else
/* What is left: registers around the calls of TurnTowards' arguments. */
void func_800525D4(Object *object, Vec3 *velocity, s32 maxTurn)
{
    s16 current;
    s16 target;
    s16 heading;

    if ((u32)(velocity->x + 0x20) > 0x40 || (u32)(velocity->z + 0x20) > 0x40) {
        heading = func_8005BD64(-velocity->z, -velocity->x);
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
    func_8009EB70(&object->rotation, (s16)(object->heading + 0x800));
}
#endif

void func_800526F0(Object **slot)
{
    if (*slot != NULL) {
        func_800522EC(*slot, 15);
        (*slot)->unk91 = 11;
        *slot = NULL;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_8005273C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_80052964);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_80052BDC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_80052E60);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_800530AC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_8005337C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005242C", func_80053710);
