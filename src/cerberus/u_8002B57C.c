#include "common.h"
#include "world.h"
#include "u_8002B57C.h"
#include "u_80034748.h"
#include "gte.h"
#include "u_8006082C.h"
#include "settings.h"
#include "u_8005BAE0.h"
#include "u_8009D838.h"
#include "u_800539F8.h"
#include "computer.h"
#include "u_8005CCB0.h"

/* What the character functions answer to event 0x12, 0 for anything without them. */
#define GET_ANSWER(object, answer)                                                       \
    if ((object)->flags & 0x10) {                                                        \
        D_800C9170[((WarriorData *)(object)->data)->side->character](object, 0x12,       \
                                                                     (s32)&(answer));    \
    } else {                                                                             \
        (answer) = 0;                                                                    \
    }

/* The same with the sector that an object stands in, negative for none. */
#define GET_PLACE(object, sector, answer)                                                \
    {                                                                                    \
        Object *object_ = (object);                                                      \
                                                                                         \
        if (object_->ground == NULL) {                                                   \
            (sector) = -1;                                                               \
        } else {                                                                         \
            (sector) = OBJECT_SECTOR(object_);                                           \
        }                                                                                \
        if (object_->unk92 == 5) {                                                       \
            (answer) = -1;                                                               \
        } else {                                                                         \
            GET_ANSWER(object_, answer)                                                  \
        }                                                                                \
    }

/* Finds the way of a warrior to something and the way to its first step, and tells with bits what
 * that step and the two sectors are like. */
s32 func_8002B57C(Object *object, Object *target, Vec3 *delta)
{
    s32 answer;
    s32 targetAnswer;
    s32 sector;
    s32 targetSector;
    s32 count;
    s32 result;

    D_800DF7F0[0].count = 0;
    targetSector = -1;
    sector = -1;
    if (object->ground != NULL && (sector = OBJECT_SECTOR(object)) >= 0) {
        GET_ANSWER(object, answer)
        if (target->unk50 == 0) {
            GET_PLACE(target, targetSector, targetAnswer);
        } else {
            targetSector = (u8)(((LinkedNode *)target)->unk5E + 1) - 1;
            targetAnswer = -1;
        }
        if (targetSector >= 0) {
            func_8002A6A4(object, sector, answer, &target->position, targetSector, targetAnswer);
        }
    }
    count = D_800DF7F0[0].count;
    if (count == 0) {
        D_800DF7F0[0].position = target->position;
        D_800DF7F0[0].count = 1;
        D_800DF7F0[0].flags = 0;
        D_800DF7F0[0].sector = 0;
    } else {
        Vec3 back;
        PathStep *last;
        PathStep *step;

        if (target->unk40.x != 0 || target->unk40.z != 0) {
            back = target->unk40;
        } else if (object->velocity.x != 0 || object->velocity.z != 0) {
            s32 distance;

            back.x = target->position.x - object->position.x;
            back.y = target->position.y - object->position.y;
            back.z = target->position.z - object->position.z;
            distance = FixedMul(back.x, back.x, 12) + FixedMul(back.z, back.z, 12);
            if (distance < 0xE1000) {
                if (distance > 0x19000) {
                    back.x = -object->velocity.x;
                    back.y = -object->velocity.y;
                    back.z = -object->velocity.z;
                } else {
                    back = object->velocity;
                }
            } else {
                back = object->velocity;
            }
        } else {
            back.x = -(func_8005BC24(object->heading) >> 2);
            back.z = -(func_8005BC24(0x400 - object->heading) >> 2);
        }
        step = &D_800DF7F0[count];
        last = &D_800DF7F0[count - 1];
        back.y = 0;
        D_800DF7F0[count].flags = 0;
        step->position.x = last->position.x - back.x;
        step->position.y = last->position.y - back.y;
        step->position.z = last->position.z - back.z;
        D_800DF7F0->count++;
    }
    delta->x = D_800DF7F0[0].position.x - object->position.x;
    delta->y = D_800DF7F0[0].position.y - object->position.y;
    delta->z = D_800DF7F0[0].position.z - object->position.z;
    result = D_800DF7F0[0].flags;
    if (D_800DF7F0[0].sector == 0xFF) {
        result |= 0x100;
    } else if (D_800DF7F0[0].sector == 0xFE) {
        result |= 0x200;
    }
    if (sector >= 0) {
        s32 flags = (D_800DE988->level->sectors + sector)->flags;

        if (flags & 2) {
            result |= 0x400;
        } else if (flags & 4) {
            result |= 0x1000;
        }
    }
    if (targetSector >= 0) {
        s32 flags = (D_800DE988->level->sectors + targetSector)->flags;

        if (flags & 2) {
            result |= 0x800;
        } else if (flags & 4) {
            result |= 0x2000;
        }
    }
    return result;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002BB58);
#else
/* What is left: a nop behind the range check of the switch. */
s16 func_8002BB58(Vec3 *direction, s32 *buttons)
{
    s32 x = direction->x;
    s16 sector;

    if (x == 0 && direction->z == 0) {
        return 0x1000;
    }
    sector = (((s16)func_8005BD64(direction->z, x) - D_80124764[0].view.heading + 0x100)
              & 0xFFF) >> 9;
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
    return ((sector << 9) + D_80124764[0].view.heading) & 0xFFF;
}
#endif

/* The sine of the angle between two directions on the ground, times their lengths. */
static __inline__ s32 CrossGround(Vec3 *a, Vec3 *b)
{
    return FixedMul(a->x, b->z, 12) - FixedMul(a->z, b->x, 12);
}

s32 func_8002BC74(Vec3 *position)
{
    PathStep *step = D_800DF7F0;
    s32 left = D_800DF7F0[0].count;
    s32 x;
    s32 z;
    s32 turn;
    s32 nextTurn;
    s16 sector;
    s16 result;
    s16 heading;
    Vec3 way;
    Vec3 side;

    if (left != 0) {
        while (--left != 0 && !(step->flags & 0x87)) {
            step++;
        }
        way.x = x = step->position.x - position->x;
        way.y = step->position.y - position->y;
        way.z = z = step->position.z - position->z;
        if (left != 0) {
            if (x == 0 && z == 0) {
                return 0;
            }
            sector = (((s16)func_8005BD64(z, x) - D_80124764[0].view.heading + 0x100) & 0xFFF) >> 9;
            heading = (D_80124764[0].view.heading + (sector << 9)) & 0xFFF;
            result = sector;
            step++;
            side.x = func_8005BC24(heading) >> 2;
            side.y = 0;
            side.z = func_8005BC24(0x400 - heading) >> 2;
            turn = CrossGround(&way, &side);
            if (turn != 0) {
                side.x = step->position.x - position->x;
                side.y = step->position.y - position->y;
                side.z = step->position.z - position->z;
                nextTurn = CrossGround(&way, &side);
                if (nextTurn != 0 && (turn ^ nextTurn) > 0) {
                    if (turn < 0) {
                        result = sector - 1;
                    } else {
                        result = sector + 1;
                    }
                    result &= 7;
                }
            }
            switch (result) {
            case 0:
                return 0x1000;
            case 1:
                return 0x9000;
            case 2:
                return 0x8000;
            case 3:
                return 0xC000;
            case 4:
                return 0x4000;
            case 5:
                return 0x6000;
            case 6:
                return 0x2000;
            case 7:
                return 0x3000;
            }
        }
    }
    return 0;
}

__inline__ s8 func_8002BF20(Object *from, Object *to, s32 scale)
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

s32 func_8002BFA4(Object *object, WarriorData *data, s32 frames, s8 sometimes)
{
    if (data->mover.unk10 == 0
        && (!sometimes || D_800C9FA4.unk00 == 2 || (D_800C9FA4.unk00 == 1 && (func_8005BAE0() & 0xF) == 0))) {
        if (data->unk410 != NULL) {
            if (data->unk410->unk92 == OBJECT_SUMMONED) {
                if (data->unk40C < 20 << 12) {
                    return 3;
                }
            } else if (data->unk40C < 40 << 12 && func_8004386C(data->unk410) < 0) {
                Object *projectile = data->unk410;
                Vec3 step;

                if (projectile->timer + 7 < frames) {
                    frames = projectile->timer + 7;
                }
                step.x = object->unk40.x - projectile->unk40.x;
                step.y = object->unk40.y - projectile->unk40.y;
                step.z = object->unk40.z - projectile->unk40.z;
                step.x *= frames;
                step.y *= frames;
                step.z *= frames;
                if (func_80048E4C(object, &projectile->lastPosition, &step, projectile->unk7A)
                    && ((object->flags & 0x500) || func_8002A2D0(data->unk410, object))) {
                    return 2;
                }
            }
        }
        if (data->unk400 != NULL) {
            if (data->unk3FC < 20 << 12
                && (u32)(data->unk400->lastPosition.y - object->lastPosition.y + (20 << 12)) <= 40 << 12
                && ((WarriorData *)data->unk400->data)->unk3D6 <= 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* Finds a place away from an enemy: the one out of its reach that is closest to the line from the
 * enemy to the object, or a random one if there is none. */
LinkedNode *func_8002C1C4(Object *object, Object *enemy, Chase *chase, s32 range)
{
    Vec3 from;
    Vec3 way;
    u32 left = chase->nodes.count;
    s32 reach;
    s16 heading;
    s32 angle;
    s16 turn;
    s16 least;
    LinkedNode *best;
    LinkedNode *place;

    if (left == 0) {
        return NULL;
    }
    left = func_8005BAE0() % left;
    if (range > 60 << 12) {
        range = 60 << 12;
    }
    best = NULL;
    reach = FixedMul(range, range, 12);
    way.x = object->position.x - enemy->position.x;
    way.y = object->position.y - enemy->position.y;
    way.z = object->position.z - enemy->position.z;
    if (FixedMul(way.x, way.x, 12) + FixedMul(way.z, way.z, 12) <= 0xE1000) {
        from.x = enemy->position.x;
        from.z = enemy->position.z;
    } else {
        from.x = enemy->position.x + enemy->unk40.x * 4;
        from.z = enemy->position.z + enemy->unk40.z * 4;
        way.x = object->position.x + object->unk40.x * 4 - from.x;
        way.z = object->position.z + object->unk40.z * 4 - from.z;
    }
    least = 0x1000;
    heading = func_8005BD64(way.z, way.x);
    for (place = chase->nodes.first; place != NULL; place = place->next, left--) {
        if (!func_80024AB8(object, (Object *)place, (u8)(place->unk5E + 1) - 1)) {
            if (left == 0) {
                left = 1;
            }
            continue;
        }
        way.x = place->position.x - from.x;
        way.z = place->position.z - from.z;
        if ((u32)(FixedMul(way.x, way.x, 12) + FixedMul(way.z, way.z, 12)) > (u32)reach &&
            (s16)(angle = func_8005BD64(way.z, way.x)) != 0x1000) {
            turn = heading - angle;
            turn &= 0xFFF;
            angle = turn > 0x800 ? 0x1000 - turn : turn;
            if ((s16)angle < least) {
                least = angle;
                best = place;
            }
        } else if (left == 0 && best == NULL) {
            best = place;
        }
    }
    return best;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C4BC);
#else
/* What is left: the original jumps from a failed search straight to clearing the target. */
Object *func_8002C4BC(Object *object, WarriorData *data, Chase *chase)
{
    Object *target = NULL;

    if (g_time < chase->until && chase->target != NULL) {
        if (chase->target->unk50 != 0 || !(chase->target->flags & 0x10) || data->unk400 != 0) {
            target = chase->target;
        }
    } else if (data->unk400 != 0) {
        target = func_8002C1C4(object, data->unk400, chase, 0x32000);
        chase->target = target;
        if (target == NULL) {
            return target;
        }
        chase->until = g_time + 15;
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

/* Picks whom the computer goes after: its opponent, something else of interest if that is close and
 * roughly in the same direction, or a place to retreat to. A choice is kept for 15 frames. */
Object *func_8002C628(Object *object, void *moverData, Chase *chase, s32 range)
{
    WarriorData *data = moverData;
    Vec3 toItem;
    Vec3 toEnemy;
    Object *target;
    s32 near;

    if (chase->unk02 == 1 && chase->until > g_time && chase->target != NULL &&
        (chase->target->unk50 != 0 || !(chase->target->flags & 0x10) || data->unk400 != NULL)) {
        target = chase->target;
    } else {
        target = data->unk408;
        if (data->unk400 != NULL) {
            near = range >> 1;
            if (target != NULL) {
                if (data->unk3FC >= data->unk404 + near) {
                    goto keep;
                }
                toItem.x = data->unk408->position.x - object->position.x;
                toItem.y = data->unk408->position.y - object->position.y;
                toItem.z = data->unk408->position.z - object->position.z;
                toEnemy.x = data->unk400->position.x - object->position.x;
                toEnemy.y = data->unk400->position.y - object->position.y;
                toEnemy.z = data->unk400->position.z - object->position.z;
                if (FixedMul(toItem.x, toEnemy.x, 12) + FixedMul(toItem.z, toEnemy.z, 12) > 0) {
                    s32 side;
                    s32 quarter;

                    toItem.y = 0;
                    VEC_NORMALIZE(&toItem);
                    quarter = range >> 2;
                    side = FixedMul(toEnemy.x, toItem.z, 12) - FixedMul(toEnemy.z, toItem.x, 12);
                    if ((u32)(side + quarter) <= (u32)(quarter * 2) &&
                        func_8002A2D0(data->unk400, data->unk408)) {
                        goto enemy;
                    }
                }
keep:
                near >>= 1;
            } else {
enemy:
                if (data->unk3FC >= range || data->unk3FC >= (range + near) >> 1) {
                    target = data->unk400;
                } else {
                    target = NULL;
                }
            }
            if (data->unk3FC <= near ||
                (target == NULL && data->mover.unk10 == 0 && object->ground != NULL &&
                 OBJECT_SECTOR(object) >= 0 &&
                 ((D_800DE988->level->sectors + OBJECT_SECTOR(object))->flags & 2))) {
                target = (Object *)func_8002C1C4(object, data->unk400, chase, range + 0xA000);
            }
        }
        chase->target = target;
        if (target == NULL) {
            chase->unk02 = 0;
        } else {
            chase->unk02 = 1;
            chase->until = SCRATCHPAD->time + 15;
        }
    }
    return target;
}

s32 func_8002C9FC(WarriorData *data, WarriorData **opponent)
{
    s32 result = 0;
    s32 distance;
    s32 sector;

    if (data->unk400 != NULL) {
        *opponent = data->unk400->data;
        if ((*opponent)->side->flags & 1) {
            if (data->entry.unk06 != 0) {
                result = -1;
            } else if (((*opponent)->side->flags & 0x10) && (*opponent)->energy < 250) {
                if (data->mover.unk10 == 0 && data->unk400->ground != NULL
                    && (sector = OBJECT_SECTOR(data->unk400)) >= 0
                    && ((D_800DE988->level->sectors + sector)->flags & 2)) {
                    result = -1;
                } else if (data->unk410 != NULL && data->unk410->unk92 == OBJECT_PROJECTILE
                    && (*opponent)->side->character == 2
                    && func_80043488(data->unk410) == data->unk400
                    && data->unk410->velocity.x == 0 && data->unk410->velocity.z == 0) {
                    result = -1;
                } else {
                    result = 1;
                }
            } else {
                D_800C9170[(*opponent)->side->character](data->unk400, 0x12, (s32)&distance);
                if (distance >= 6 && (data->unk400->flags & 0x20)
                    && data->unk400->position.y - data->unk400->unkC8->position.y > 10 << 12) {
                    result = -1;
                } else if (data->side->character == 10 && distance == 5) {
                    result = 1;
                    if (data->unk3FC < 20 << 12) {
                        result = -1;
                    }
                }
            }
        }
    }
    return result;
}

/* Goes to another state for a number of frames. */
#define CHASE_STATE(chase, state, frames)                                     \
        (chase)->unk08 = g_time + frames;                                   \
        (chase)->target = NULL;                                               \
        (chase)->unk01 = (state);                                             \
        (chase)->unk02 = 0                                                   

void func_8002CCB4(Object *object, Object *enemy)
{
    WarriorData *data = object->data;
    Chase *chase = data->unk4C0;

    if (enemy == NULL || data->unk3F8 != 0) {
        chase->unk04 = 0;
        CHASE_STATE(chase, -1, 0);
        return;
    }
    if ((chase->unk01 & 0xFF) == 2) {
        s32 danger;

        if (chase->unk08 < g_time || (danger = func_8002BFA4(object, data, 3, 0)) == 2
            || (danger == 1
                && FixedMul(object->unk40.x, enemy->unk40.x, 12) + FixedMul(object->unk40.z, enemy->unk40.z, 12) > 0)) {
            s16 health = ((WarriorData *)enemy->data)->health;

            CHASE_STATE(chase, 0, 0);
            chase->unk04 = health;
        }
    } else if ((s8)chase->unk01 <= 0) {
        chase->unk01 = 0;
        if (D_800C9FA4.unk00 != 2) {
            s16 lost;
            u32 wait;
            u32 time;

            if (chase->unk04 != 0) {
                lost = chase->unk04 - ((WarriorData *)enemy->data)->health;
            } else {
                lost = 10000;
            }
            if ((D_800C9FA4.unk00 == 0 && lost >= 100) || (D_800C9FA4.unk00 == 1 && lost >= 250 && (func_8005BAE0() & 1))) {
                chase->until = 0;
                wait = func_8005BAE0();
                time = g_time + 90;
                chase->unk08 = time + wait % 90;
                chase->target = NULL;
                chase->unk01 = 2;
                chase->unk02 = 0;
            }
        }
    }
}

/* What the first members of WarriorData.unk4C0 are when the computer plays. */
typedef struct {
    u8 unk00[0x10];
    u32 turnTime; /* until then it goes on the way it went */
} ComputerData;

/* Whether the way to go is the opposite of the one before, or at least another one. */
static __inline__ s32 IsTurn(u32 held, u32 buttons)
{
    switch (buttons) {
    case 0x8000:
        return (held & 0x2000) != 0;
    case 0x2000:
        return (held & 0x8000) != 0;
    case 0x1000:
        return (held & 0x4000) != 0;
    case 0x4000:
        return (held & 0x1000) != 0;
    default:
        return held != 0 && !(held & buttons);
    }
}

/* The buttons that the computer holds down for a side in this frame. */
s32 func_8002CF00(s32 side)
{
    u32 buttons = 0;

    if (g_flags & 2) {
        buttons = func_800AC118(side);
    } else if (g_flags & 0xC00) {
        return 0;
    } else {
        Object *object = func_800572CC(side);

        if (object != NULL) {
            Object *other = func_800572CC(1 - side);

            func_8002CCB4(object, other);
            if (g_time >= 15 && !(g_flags & 0x11C073E0) && other != NULL && object->unk91 != 3) {
                WarriorData *data = object->data;

                if (data->unk3F8 == 0) {
                    buttons = HELD_BUTTONS(data);
                    if ((g_time & 1) == data->side->side) {
                        if (other->unk4C == object || data->mover.totals[7] != 0 ||
                            data->mover.totals[5] != 0) {
                            buttons ^= USED_BUTTONS;
                        } else {
                            u32 held = buttons;

                            buttons = D_800C9170[data->side->character](object, 0x12, 0);
                            if (buttons & 0xF000) {
                                ComputerData *own;
                                s32 turn = IsTurn(held, buttons);

                                own = data->unk4C0;
                                if (turn) {
                                    if (own->turnTime > g_time) {
                                        buttons = (buttons & ~0xF000) | (held & 0xF000);
                                    } else {
                                        own->turnTime = g_time + 7;
                                    }
                                }
                                if (!(buttons & D_800DE6BC[3]) && !(held & D_800DE6BC[3]) &&
                                    !(object->flags & 0x20) && D_800C9FA4.unk00 != 0 &&
                                    (D_800C9FA4.unk00 != 1 || (func_8005BAE0() & 0xF) == 0)) {
                                    s32 kind;

                                    if ((data->unk410 != NULL && data->unk40C < 20 << 12 &&
                                         (kind = func_8004386C(data->unk410)) == 7 &&
                                         func_8002BF20(object, data->unk410, kind)) ||
                                        (data->unk400 != NULL &&
                                         (((WarriorData *)other->data)->flags & 0x40000) &&
                                         !(data->flags & 0x40000) &&
                                         data->side->character !=
                                             ((WarriorData *)other->data)->side->character &&
                                         data->unk3FC < 35 << 12 &&
                                         func_8002BF20(object, data->unk400, 30))) {
                                        buttons |= D_800DE6BC[3];
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return buttons;
}

/* From a time to the part of the way covered then, for something that starts or stops slowly. */
#define EASE(at, rate, amount, inverse)                                                     \
    {                                                                                       \
        at = FixedMul(FixedMul(rate, FixedMul(at, at, 12), 12), amount, 12);                \
        at = FixedMul(at, inverse, 12) >> 8;                                                \
    }

/* How much of the time between two keys has gone, 0x100000 for all of it. `when` is that of the
 * second key at first, then the length between the two. */
s32 func_8002D3B8(s32 time, u32 when, u32 from, u32 to, u32 *keys)
{
    u32 begin = KEY_TIME(from);
    u32 inverse;
    s32 at;
    s32 rate;
    s32 leave;
    s32 enter;
    Ease *first;

    when = (when - begin) >> 7;
    time -= begin;
    if (when <= 0x100) {
        inverse = D_800C59A0[when];
    } else {
        inverse = 0x100000 / when;
    }
    leave = from & 0xFF;
    enter = to & 0xFF;
    at = time << 5;
    if ((leave | enter) != 0) {
        rate = ((from >> 8) & 0xFFF) + 0x800;
        if (leave != 0) {
            if (enter != 0) {
                Ease *stop;
                s32 limit;

                first = &((Ease *)keys)[-leave];
                limit = first->startUntil * when;
                stop = &((Ease *)keys)[-enter];
                if (at < limit) {
                    EASE(at, rate, first->start, inverse);
                } else if (at < (s32)(stop->stopAt * when)) {
                    at = FixedMul(rate, time << 6, 12) - FixedMul(rate, limit, 12);
                } else {
                    when <<= 12;
                    at = when - at;
                    EASE(at, rate, stop->stop, inverse);
                    at = when - at;
                }
            } else {
                s32 limit;

                first = &((Ease *)keys)[-leave];
                limit = first->startUntil * when;
                when <<= 12;
                if (at < limit) {
                    EASE(at, rate, first->start, inverse);
                } else if (at < (s32)when) {
                    at = FixedMul(rate, time << 6, 12) - FixedMul(rate, limit, 12);
                } else {
                    at = when;
                }
            }
        } else {
            Ease *stop = &((Ease *)keys)[-enter];

            if (at < (s32)(stop->stopAt * when)) {
                at = FixedMul(rate, time << 6, 12);
            } else {
                when <<= 12;
                at = when - at;
                EASE(at, rate, stop->stop, inverse);
                at = when - at;
            }
        }
    }
    return FixedMul(at, inverse, 12);
}

/* One coordinate of a place between two keys. The larger the numbers of a track can get, the more
 * of the products need 64 bits. */
#define PLACE_LARGE(m)                                                            \
    (FixedMul(last->place.m, from, 12) + FixedMul(key->place.m, to, 12)           \
     + ((last->leave.m * leave + key->enter.m * enter) >> 12))
#define PLACE_SMALL(m)                                                            \
    ((last->place.m * from + key->place.m * to + last->leave.m * leave            \
      + key->enter.m * enter) >> 12)
#define PLACE_ANY(m)                                                              \
    (FixedMul(last->place.m, from, 12) + FixedMul(key->place.m, to, 12)           \
     + FixedMul(last->leave.m, leave, 12) + FixedMul(key->enter.m, enter, 12))

/* Where an object of a track is at a time. Before time 0 it moves towards the first key. */
void func_8002D78C(s32 time, KeyTrack *track, Vec3 *value)
{
    PlaceKey *key;
    PlaceKey *last;
    u32 when;
    s32 from;
    s32 to;
    s32 leave;
    s32 enter;

    if (time < 0) {
        Vec3 *to;
        s32 part;

        time -= 0x80;
        part = -0x80000 / time;
        if (track->keys == NO_TRACK) {
            to = (Vec3 *)track;
        } else {
            to = &((PlaceKey *)track->keys)->place;
        }
        value->x += ((to->x - value->x) * part) >> 12;
        value->y += ((to->y - value->y) * part) >> 12;
        value->z += ((to->z - value->z) * part) >> 12;
        return;
    }
    if (track->keys == NO_TRACK) {
        *value = *(Vec3 *)track;
        return;
    }
    key = (PlaceKey *)track->keys;
    last = &key[track->keyCount - 1];
    when = KEY_TIME(last->time);
    if (time >= when) {
        if (time == when) {
            *value = last->place;
            return;
        }
        when = KEY_TIME(track->length);
        if (time >= when) {
            if ((track->flags & 3) == 3) {
                *value = key->place;
            } else {
                *value = last->place;
            }
            return;
        }
    } else {
        do {
            key++;
            when = KEY_TIME(key->time);
        } while (time >= when);
        last = key - 1;
    }
    do {
        s32 t = func_8002D3B8(time, when, last->time, key->time, track->keys);
        u32 square = (u32)FixedMul(t, t, 12) >> 8;
        u32 cube = (u32)FixedMul(square, t, 12) >> 8;

        enter = cube - square;
        to = (s32)(square * 3 - cube * 2) >> 8;
        from = 0x1000 - to;
        leave = (s32)(enter + t - square) >> 8;
        enter = enter >> 8;
    } while (0);
    if (track->flags & 0x20) {
        value->x = PLACE_LARGE(x);
        value->y = PLACE_LARGE(y);
        value->z = PLACE_LARGE(z);
    } else if (track->flags & 0x10) {
        value->x = PLACE_SMALL(x);
        value->y = PLACE_SMALL(y);
        value->z = PLACE_SMALL(z);
    } else {
        value->x = PLACE_ANY(x);
        value->y = PLACE_ANY(y);
        value->z = PLACE_ANY(z);
    }
}

/* The cosine of the angle between two turns, in 14 bits. */
static __inline__ void CompareTurns(Quaternion *a, Quaternion *b, s32 *cosine)
{
    *cosine = (a->x * b->x + (a->y * b->y + a->z * b->z + a->w * b->w)) >> 14;
}

/* Moves a turn towards the first key of a track, which it is to reach at time 0. */
void func_8002DDE0(s32 time, KeyTrack *track, Quaternion *turn)
{
    s32 part = 0x4000 - -0x200000 / (time - 0x80);
    Quaternion *to;
    s32 cosine;
    s32 left;
    s32 sign;

    if (track->keys == NO_TRACK) {
        to = (Quaternion *)track;
    } else {
        to = &((TurnKey *)track->keys)->turn;
    }
    CompareTurns(turn, to, &cosine);

    if ((u32)(cosine + 0x3FF0) >= 0x7FE0) {
        left = 0x4000 - part;
        sign = part;
        if (cosine < 0) {
            sign = -sign;
        }
        turn->x = ((turn->x * left) >> 14) + ((to->x * sign) >> 14);
        turn->y = ((turn->y * left) >> 14) + ((to->y * sign) >> 14);
        turn->z = ((turn->z * left) >> 14) + ((to->z * sign) >> 14);
        turn->w = ((turn->w * left) >> 14) + ((to->w * sign) >> 14);
    } else {
        s16 angle;
        s16 after;

        angle = func_8005BED8(cosine < 0 ? -cosine : cosine, 0x4000);
        after = (part * angle) >> 14;
        part = 0x10000000 / func_8005BC24(angle);
        left = FixedMul(func_8005BC24(angle - after), part, 14);
        sign = FixedMul(func_8005BC24(after), part, 14);
        if (cosine < 0) {
            sign = -sign;
        }
        turn->x = FixedMul(turn->x, left, 14) + FixedMul(to->x, sign, 14);
        turn->y = FixedMul(turn->y, left, 14) + FixedMul(to->y, sign, 14);
        turn->z = FixedMul(turn->z, left, 14) + FixedMul(to->z, sign, 14);
        turn->w = FixedMul(turn->w, left, 14) + FixedMul(to->w, sign, 14);
    }
}

/* The turn of a track at a time. Before time 0 it moves towards the first key. */
void func_8002E170(s32 time, KeyTrack *track, Quaternion *turn)
{
    TurnKey *key;
    TurnKey *last;
    u32 when;
    s32 part;
    s32 left;

    if (time < 0) {
        func_8002DDE0(time, track, turn);
        return;
    }
    if (track->keys == NO_TRACK) {
        *turn = *(Quaternion *)track;
        return;
    }
    key = (TurnKey *)track->keys;
    last = &key[track->keyCount - 1];
    when = KEY_TIME(last->time);
    if (time >= when) {
        if (time == when) {
            *turn = last->turn;
            return;
        }
        when = KEY_TIME(track->length);
        if (time >= when) {
            if ((track->flags & 3) == 3) {
                *turn = key->turn;
            } else {
                *turn = last->turn;
            }
            return;
        }
    } else {
        do {
            key++;
            when = KEY_TIME(key->time);
        } while (time >= when);
        last = key - 1;
    }
    part = func_8002D3B8(time, when, last->time, key->time, track->keys) >> 6;
    if (key->spins == 0) {
        left = 0x4000 - part;
        turn->x = ((last->turn.x * left) >> 14) + ((key->turn.x * part) >> 14);
        turn->y = ((last->turn.y * left) >> 14) + ((key->turn.y * part) >> 14);
        turn->z = ((last->turn.z * left) >> 14) + ((key->turn.z * part) >> 14);
        turn->w = ((last->turn.w * left) >> 14) + ((key->turn.w * part) >> 14);
    } else {
        s16 angle = key->angle;
        s16 after = (part * (angle + (s16)((key->spins - 1) << 11))) >> 14;
        s32 right;

        part = 0x10000000 / func_8005BC24(angle);
        left = FixedMul(func_8005BC24(angle - after), part, 14);
        right = func_8005BC24(after);
        right = FixedMul(right, part, 14);
        turn->x = FixedMul(last->turn.x, left, 14) + FixedMul(key->turn.x, right, 14);
        turn->y = FixedMul(last->turn.y, left, 14) + FixedMul(key->turn.y, right, 14);
        turn->z = FixedMul(last->turn.z, left, 14) + FixedMul(key->turn.z, right, 14);
        turn->w = FixedMul(last->turn.w, left, 14) + FixedMul(key->turn.w, right, 14);
        if (part > 0x50000) {
            s32 length;

            CompareTurns(turn, turn, &length);
            if ((u32)(length + 0x3FF0) < 0x7FE0) {
                length = 0x10000000 / (s32)func_80035368(length);
                turn->x = (turn->x * length) >> 14;
                turn->y = (turn->y * length) >> 14;
                turn->z = (turn->z * length) >> 14;
                turn->w = (turn->w * length) >> 14;
            }
        }
    }
}

s32 func_8002E680(s32 time, KeyTrack *track)
{
    u32 *keys;
    u32 *key;
    u32 when;

    if (time < 0) {
        time = 0;
    }
    if (track->keys == NO_TRACK) {
        return time >= (s32)track->length;
    }
    keys = track->keys;
    key = &keys[track->keyCount - 1];
    when = KEY_TIME(*key);
    if (time >= when) {
        if (time != when) {
            when = KEY_TIME(track->length);
            if (time >= when && (track->flags & 3) == 3) {
                return time - when >= KEY_TIME(*keys);
            }
        }
    } else {
        if (time < KEY_TIME(*keys)) {
            return 0;
        }
        do {
            keys++;
            when = KEY_TIME(*keys);
        } while (time >= when);
        key = keys - 1;
    }
    return ((key - track->keys) + 1) & 1;
}

void func_8002E79C(s32 time, KeyTrack *track, s16 *value)
{
    CurveKey *key;
    CurveKey *last;
    u32 when;
    s32 from;
    s32 to;
    s32 leave;
    s32 enter;

    if (track->keys == NO_TRACK) {
        *value = (s32)track->length >> 12;
        return;
    }
    if (time < 0) {
        time = 0;
    }
    key = (CurveKey *)track->keys;
    last = &key[track->keyCount - 1];
    when = KEY_TIME(last->time);
    if (time >= when) {
        if (time == when) {
            *value = last->value >> 12;
            return;
        }
        when = KEY_TIME(track->length);
        if (time >= when) {
            if ((track->flags & 3) == 3) {
                *value = key->value >> 12;
            } else {
                *value = last->value >> 12;
            }
            return;
        }
    } else {
        do {
            key++;
            when = KEY_TIME(key->time);
        } while (time >= when);
        last = key - 1;
    }
    do {
        s32 t = func_8002D3B8(time, when, last->time, key->time, track->keys);
        u32 square = (u32)FixedMul(t, t, 12) >> 8;
        u32 cube = (u32)FixedMul(square, t, 12) >> 8;

        enter = cube - square;
        to = (s32)(square * 3 - cube * 2) >> 8;
        from = 0x1000 - to;
        leave = (s32)(enter + t - square) >> 8;
        enter = enter >> 8;
    } while (0);
    *value = (FixedMul(last->value, from, 12) + FixedMul(key->value, to, 12)
              + FixedMul(last->leave, leave, 12) + FixedMul(key->enter, enter, 12)) >> 12;
}

void func_8002E9B4(Mesh *mesh, MeshPart *part)
{
    s32 count = part->faceCount;
    ModelVertex *vertices = mesh->vertices;
    MeshFace *face = &mesh->faces[part->firstFace];

    while (count-- != 0) {
        ModelVertex *a = &vertices[face->vertices[0]];
        ModelVertex *b = &vertices[face->vertices[1]];
        ModelVertex *c = &vertices[face->vertices[2]];
        ModelVertex *d = &vertices[face->vertices[3]];
        SVECTOR other;
        SVECTOR normal;

        normal.vx = c->position.vx - a->position.vx;
        normal.vy = c->position.vy - a->position.vy;
        normal.vz = c->position.vz - a->position.vz;
        other.vx = d->position.vx - b->position.vx;
        other.vy = d->position.vy - b->position.vy;
        other.vz = d->position.vz - b->position.vz;
        gte_ldopv1(&normal);
        gte_ldopv2SV(&other);
        gte_op12();
        gte_stsv(&normal);
        VectorNormalSS(&normal, &normal);
        face->distance = -((a->position.vx * normal.vx + a->position.vy * normal.vy
                            + a->position.vz * normal.vz) >> 3) | 1;
        *(s32 *)&face->normal.vx = *(s32 *)&normal.vx;
        face->normal.vz = normal.vz;
        SV_ADD(&a->normal, &a->normal, &normal);
        SV_ADD(&b->normal, &b->normal, &normal);
        SV_ADD(&c->normal, &c->normal, &normal);
        SV_ADD(&d->normal, &d->normal, &normal);
        face++;
    }
    count = part->vertexCount;
    vertices += part->firstVertex;
    while (count-- != 0) {
        VectorNormalSS(&vertices->normal, &vertices->normal);
        vertices++;
    }
}

/* Puts the points of a part at the places of a list, and clears their normals. */
#define COPY_SHAPE(mesh, part, shape)                                         \
    do {                                                                      \
        SVECTOR *from_ = (shape);                                             \
        ModelVertex *vertex_ = &(mesh)->vertices[(part)->firstVertex];        \
        s32 count_ = (part)->vertexCount;                                     \
                                                                              \
        do {                                                                  \
            vertex_->normal.vx = vertex_->normal.vy = vertex_->normal.vz = 0; \
            vertex_->position = *from_++;                                     \
            vertex_++;                                                        \
        } while (--count_ != 0);                                              \
    } while (0)

/* Gives the points of a part the shape that a track has at a time, and works out its normals. */
void func_8002ECE0(s32 time, KeyTrack *track, Mesh *mesh, MeshPart *part)
{
    ShapeKey *key;
    ShapeKey *last;
    SVECTOR *from;
    SVECTOR *to;
    ModelVertex *vertex;
    u32 when;
    s32 count;
    s32 ratio;
    s32 left;

    if (time < 0) {
        SVECTOR *to;
        ModelVertex *vertex;
        s32 count;
        s32 ratio;
        s32 left;

        ratio = -0x80000 / (time - 0x80);
        if (track->keys == NO_TRACK) {
            to = mesh->shapes[(s32)track->length];
        } else {
            to = mesh->shapes[((ShapeKey *)track->keys)->shape];
        }
        left = 0x1000 - ratio;
        count = part->vertexCount;
        vertex = &mesh->vertices[part->firstVertex];
        do {
            vertex->normal.vx = vertex->normal.vy = vertex->normal.vz = 0;
            gte_lddp(left);
            gte_ldsv(&vertex->position);
            gte_gpf12();
            gte_lddp(ratio);
            gte_ldsv(to);
            gte_gpl12();
            gte_stsv(&vertex->position);
            vertex++;
            to++;
        } while (--count != 0);
    } else if (track->keys == NO_TRACK) {
        COPY_SHAPE(mesh, part, mesh->shapes[(s32)track->length]);
    } else {
        key = (ShapeKey *)track->keys;
        last = &key[track->keyCount - 1];
        when = KEY_TIME(last->time);
        if (time >= when) {
            if (time == when) {
                COPY_SHAPE(mesh, part, mesh->shapes[last->shape]);
                goto done;
            }
            when = KEY_TIME(track->length);
            if (time >= when) {
                if ((track->flags & 3) == 3) {
                    from = mesh->shapes[key->shape];
                } else {
                    from = mesh->shapes[last->shape];
                }
                COPY_SHAPE(mesh, part, from);
                goto done;
            }
        } else {
            while (time >= (when = KEY_TIME((++key)->time))) {
            }
            last = key - 1;
        }
        from = mesh->shapes[last->shape];
        to = mesh->shapes[key->shape];
        ratio = func_8002D3B8(time, when, last->time, key->time, track->keys) >> 8;
        left = 0x1000 - ratio;
        count = part->vertexCount;
        vertex = &mesh->vertices[part->firstVertex];
        do {
            gte_lddp(left);
            gte_ldsv(from);
            *(s32 *)&vertex->normal.vx = 0;
            gte_nop();
            gte_gpf12_b();
            from++;
            gte_lddp(ratio);
            gte_ldsv(to);
            gte_nop();
            vertex->normal.vz = 0;
            gte_gpl12_b();
            to++;
            gte_stsv(&vertex->position);
            vertex++;
        } while (--count != 0);
    }
done:
    func_8002E9B4(mesh, part);
}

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

/* Changes some bits of one entry of unkA4, or of unkA4 itself if it holds the only one. */
#define SET_CHANNEL(object, index, mask, bits)                                \
    do {                                                                      \
        s32 *channel_ = (object)->unkA4.array;                                \
                                                                              \
        if ((s32)channel_ & 1) {                                              \
            channel_ = &(object)->unkA4.value;                                \
        } else {                                                              \
            channel_ += (index);                                              \
        }                                                                     \
        *channel_ = (*channel_ & (mask)) | (bits);                            \
    } while (0)

void func_8002F238(Object *object, u32 frame, s32 anim)
{
    Anim *place = object->unk7C;
    s32 count;

    if (place != NULL) {
        count = 1;
        if (!(object->unkA4.value & 1)) {
            place = ((Anim **)place)[anim];
            if (place == NULL) {
                return;
            }
            count = place->counts[1];
        }
        if (frame == 0x7FFFF000 && (frame = place->frameCount) != 0) {
            frame = (func_8005BAE0() % frame - 1) << 7;
        } else if (place->frameCount == 0) {
            frame = 0;
        }
        while (count-- != 0) {
            SET_CHANNEL(object, count, 0xFFF, frame << 12);
            SET_CHANNEL(object, count, ~0xFF0, anim << 4);
        }
    }
}
