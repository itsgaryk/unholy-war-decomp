#include "common.h"
#include "u_80021CC8.h"
#include "u_80022C9C.h"
#include "u_8002B57C.h"
#include "u_800539F8.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_80022C9C);

/* What the character functions answer to event 0x12, 0 for anything without them. */
#define GET_ANSWER(object, answer)                                                       \
    if (!((object)->flags & 0x10)) {                                                     \
        (answer) = 0;                                                                    \
    } else {                                                                             \
        D_800C9170[((WarriorData *)(object)->data)->side->character](object, 0x12,       \
                                                                     (s32)&(answer));    \
    }

/* Whether an object can get to another one, or to a sector. */
s32 func_80024AB8(Object *object, Object *other, s32 targetSector)
{
    s32 answer;
    s32 otherAnswer;
    s32 sector;
    u16 link;

    if (other == NULL) {
        return 0;
    }
    if (object->ground == NULL) {
        return 0;
    }
    sector = OBJECT_SECTOR(object);
    if (sector < 0) {
        return 0;
    }
    if (targetSector < 0) {
        if (other->unk50 != 0) {
            return 0;
        }
        if (other->ground == NULL) {
            return 0;
        }
        targetSector = OBJECT_SECTOR(other);
        if (targetSector < 0) {
            return 0;
        }
    }
    GET_ANSWER(object, answer)
    link = ((u16 (*)[4])D_800DE988->level->sectors[sector].unk0C)[targetSector][answer >> 1];
    if (link != 0) {
        if (link & 0xBFFF) {
            return 1;
        }
        if (!(object->flags & 0x10)) {
            return 1;
        }
        if (((WarriorData *)object->data)->entry.unk06 == 0) {
            return 1;
        }
    }
    if (other->unk50 == 0 && (other->flags & 0x10)) {
        D_800C9170[((WarriorData *)other->data)->side->character](other, 0x12, (s32)&otherAnswer);
        if (otherAnswer != -1) {
            return -1;
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_80024D58);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_80025B78);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_8002669C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_80028B50);

#define ABS(x) ((x) < 0 ? -(x) : (x))

#define ABS(x) ((x) < 0 ? -(x) : (x))

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Whether the way from one object to another one is free for a shot. */
s8 func_8002A2D0(Object *object, Object *target)
{
    Vec3 from;
    Vec3 to;
    s32 sector;
    s32 targetSector;
    s32 deltaX;
    s32 deltaY;
    s32 deltaZ;
    s32 distance; /* along x, and then whether it is further along z */
    s32 alongZ;
    s32 rise;
    PathStep *step;

    if (object->ground == NULL) {
        return 0;
    }
    sector = OBJECT_SECTOR(object);
    if (sector < 0) {
        return 0;
    }
    if (target == NULL) {
        return 0;
    }
    if (target->ground == NULL) {
        return 0;
    }
    targetSector = OBJECT_SECTOR(target);
    if (targetSector < 0) {
        return 0;
    }
    if (func_80024D58(&object->position, sector, &target->position, targetSector, 6, 1) < 0) {
        return 0;
    }
    if (D_800DE9D0[0].count == 0) {
        return 0;
    }
    step = D_800DE9D0;
    func_80028B50(object, step, sector, 6);
    if (D_800DE9D0[0].flags & 7) {
        return 0;
    }
    from = object->position;
    if (object->flags & 0x10) {
        from.y += (object->unk76 + (object->unk76 >> 1)) << 5;
    }
    from.y -= 0x1800;
    to = target->position;
    if (target->unk92 != OBJECT_PROJECTILE) {
        to.y += target->unk76 << 5;
    }
    deltaX = to.x - from.x;
    to.y -= 0x1800;
    distance = ABS(deltaX);
    deltaY = to.y - from.y;
    deltaZ = to.z - from.z;
    distance = deltaZ < 0 ? distance < -deltaZ : distance < deltaZ;
    do {
        if (step->flags & 7) {
            goto blocked;
        }
        if (step->flags & 0x40) {
            if (!distance) {
                s32 scale = 0x40000000 / deltaX;

                rise = FixedMul(FixedMul(step->position.x - from.x, deltaY, 12), scale, 18);
            } else {
                s32 scale = 0x40000000 / deltaZ;

                rise = FixedMul(FixedMul(step->position.z - from.z, deltaY, 12), scale, 18);
            }
            if (step->position.y >= from.y + rise) {
                goto blocked;
            }
        }
    } while (!(step++->flags & 0x80));
    return 1;
blocked:
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_8002A6A4);
