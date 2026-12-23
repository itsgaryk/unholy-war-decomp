#include "common.h"
#include "u_8002B57C.h"
#include "u_8005BAE0.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002B57C);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BB58);
#else
/* What is left: uses a jump table, which needs the unit's read-only data split out, and has not been compared closely. */
s32 func_8002BB58(Vec3 *direction, s32 *buttons)
{
    s32 sector;

    if (direction->x == 0 && direction->z == 0) {
        return 0x1000;
    }
    sector = ((func_8005BD64(direction->z, direction->x) - D_8012476A + 0x100) & 0xFFF) >> 9;
    switch (sector) {
    case 0:
        *buttons |= 0x1000;
        break;
    case 1:
        *buttons |= 0x9000;
        break;
    case 2:
        *buttons |= 0x8000;
        break;
    case 3:
        *buttons |= 0xC000;
        break;
    case 4:
        *buttons |= 0x4000;
        break;
    case 5:
        *buttons |= 0x6000;
        break;
    case 6:
        *buttons |= 0x2000;
        break;
    case 7:
        *buttons |= 0x3000;
        break;
    }
    return (D_8012476A + (sector << 9)) & 0xFFF;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BC74);

s8 func_8002BF20(Object *from, Object *to, s32 scale)
{
    Vec3 step;

    step.x = from->unk40.x - to->unk40.x;
    step.y = from->unk40.y - to->unk40.y;
    step.z = from->unk40.z - to->unk40.z;
    step.x *= scale;
    step.y *= scale;
    step.z *= scale;
    return func_80048E4C(from, &to->lastPosition, &step, to->unk7A);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BFA4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C1C4);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C4BC);
#else
/* What is left: the original jumps from a failed search straight to clearing the target. */
Object *func_8002C4BC(Object *object, WarriorData *data, Chase *chase)
{
    Object *target = NULL;

    if (g_scratch.time < chase->until && chase->target != NULL) {
        if (chase->target->unk50 != 0 || !(chase->target->flags & 0x10) || data->unk400 != 0) {
            target = chase->target;
        }
    } else if (data->unk400 != 0) {
        target = func_8002C1C4(object, data->unk400, chase, 0x32000);
        chase->target = target;
        if (target == NULL) {
            return target;
        }
        chase->until = g_scratch.time + 15;
    }
    if (target != NULL) {
        Vec3 delta;

        delta.x = target->position.x - object->position.x;
        delta.y = target->position.y - object->position.y;
        delta.z = target->position.z - object->position.z;
        if (FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x63FFF) {
            target = NULL;
        }
    }
    return target;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C628);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C9FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002CCB4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002CF00);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002D3B8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002D78C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002DDE0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E170);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E680);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E79C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E9B4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002ECE0);

s32 func_8002F134(Object *object)
{
    s32 index;

    if (object->unkA4.value & 1) {
        index = object->unkA4.value >> 4;
    } else {
        index = object->unkA4.array[0] >> 4;
    }
    return index & 0xFF;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002F164);
#else
/* What is left: the original puts the bit 0 set case after the end of the function, so GetAnimPlace is not quite this. */
s32 func_8002F164(Object *object)
{
    AnimPlace place;

    GetAnimPlace(object, &place);
    if (place.anim != NULL && place.anim->frameCount >= 2) {
        if (place.frame <= 0) {
            return 0;
        }
        return (place.frame << 5) / (place.anim->frameCount - 1);
    }
    return 0x1000;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002F238);
