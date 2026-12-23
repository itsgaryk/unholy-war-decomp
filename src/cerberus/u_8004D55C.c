#include "common.h"
#include "u_8004D55C.h"
#include "world.h"
#include "gte.h"
#include "strategy.h"
#include "u_80098270.h"
#include "u_8003427C.h"
#include "frontend_imports.h"
#include "u_8009D838.h"
#include "u_800539F8.h"
#include "u_8005242C.h"
#include "u_8001D494.h"
#include "u_80083BBC.h"
#include "u_800451F4.h"
#include "u_80040340.h"

/* Moves an object, puts it on the ground below it and tells its handler. */
void func_8004D55C(Object *object)
{
    Vec3 step; /* also holds heights while the object is put on the ground */
    Vec3 old;
    Ground *ground;
    Object *holder;
    s32 way; /* 0: held by another object, 1: moves by itself, 2: bounces */
    s32 inAir;
    s32 flags;
    s32 height;
    s32 reach;

    if (!(object->flags & 0x2000)) {
        func_8004CAE8(object);
        if (!(object->flags & 0x2000)) {
            return;
        }
    }
    VEC_SUB(&old, &object->position, &object->velocity);
    if (object->unk4C != NULL || (object->flags & 0x100)) {
        holder = object->unk4C;
        if (holder != NULL) {
            old = object->offset;
            if (!(holder->nodeFlags & 4)) {
                object->nodeFlags &= ~4;
            }
        }
        way = 0;
        if (object->unkC8 == NULL || (object->nodeFlags & 0x21) || (object->unkC8->flags & 1)) {
            goto placed;
        }
    } else {
        if (object->unkA2 != 0x1000) {
            VEC_SCALE(&step, &object->velocity, object->unkA2, 12);
            if ((object->flags & 0x30) == 0x30 &&
                (((WarriorData *)object->data)->flags & 0x20000)) {
                step.y = object->velocity.y;
            }
            VEC_ADD(&object->position, &old, &step);
        }
        way = object->unk92 == OBJECT_PROJECTILE && func_800437C4(object) ? 2 : 1;
    }
    flags = object->flags;
    if ((flags & 0x110) != 0x110) {
        inAir = flags & 0x20;

        ground = object->ground = func_8003642C(object, &object->groundIndex);
        if (ground == NULL || (object->flags & 0x20)) {
            step.x = object->position.y;
            if (object->position.y < old.y) {
                object->position.y = old.y;
            }
            object->flags |= 0x20;
            if (g_scratchStack != NULL) {
                void *stack;

                GET_STACK(stack);
                SET_STACK(g_scratchStack);
                func_8003697C(object);
                SET_STACK(stack);
            } else {
                func_8003697C(object);
            }
            object->position.y = step.x;
            if (way == 1) {
                object->unk40.x = object->unk40.y = object->unk40.z = 0;
            }
            ground = object->ground;
        }
        object->flags &= ~0x40;
        if (ground != NULL) {
            if (way == 2) {
                height = object->lastPosition.y + (object->position.y - old.y);
                reach = object->unk76 << 5;
            } else {
                if (object->flags & 0x400) {
                    height = 0x7FFFF000;
                } else {
                    height = object->position.y;
                }
                reach = 0x155;
            }
            step.y = object->position.y;
            func_800353B4(ground, object->groundIndex, &object->position, &object->position);
            if (object->unkC8 != NULL) {
                if (object->flags & 4) {
                    object->unkC8->unk40.x = object->unkC8->unk40.y = object->unkC8->unk40.z = 0;
                } else {
                    object->unkC8->unk40.x = object->position.x - object->unkC8->position.x;
                    object->unkC8->unk40.y = object->position.y - object->unkC8->position.y;
                    object->unkC8->unk40.z = object->position.z - object->unkC8->position.z;
                }
                object->unkC8->position = object->position;
            }
            if (object->flags & 0x20) {
                if (way == 0 || height - reach >= object->position.y) {
                    object->position.y = step.y;
                } else {
                    if (way == 2) {
                        func_80041238(object, (Object *)ground,
                                      (SVECTOR *)&ground->faces[object->groundIndex].normalX);
                        object->position.y += reach;
                    } else {
                        object->unk40 = ground->unk40;
                    }
                    if (inAir) {
                        if (object->flags & 0x200) {
                            object->unkA2 = 0xFFF;
                        }
                        object->flags |= 0x40;
                    }
                    if (FixedMul(ground->faces[object->groundIndex].normalX,
                                 ground->rotation.m[1][0], 12) +
                            FixedMul(ground->faces[object->groundIndex].normalY,
                                     ground->rotation.m[1][1], 12) +
                            FixedMul(ground->faces[object->groundIndex].normalZ,
                                     ground->rotation.m[1][2], 12) >
                        0xB50) {
                        object->flags &= ~0x20;
                    }
                }
                inAir = 0x20;
            }
            if (!(object->flags & 0x20) && ground->kind != 2 &&
                (inAir || object->unk40.x != object->velocity.x ||
                 object->unk40.y != object->velocity.y || object->unk40.z != object->velocity.z)) {
                RotMatrix inverse;
                RotMatrix saved;

                TRANSPOSE_MATRIX(&ground->rotation, &inverse);
                VEC_SUB(&step, &object->position, &ground->position);
                ROTATE_VECTOR(&inverse, &step, &object->offset, &saved);
            }
        }
    }
placed:
    step = object->velocity;
    if (way == 2 || (way == 1 && !(object->flags & 0x20))) {
        object->velocity.x = object->velocity.x - object->unk40.x;
        object->velocity.y = object->velocity.y - object->unk40.y;
        object->velocity.z = object->velocity.z - object->unk40.z;

        if ((object->flags & 0x430) == 0x10 &&
            (object->velocity.x != 0 || object->velocity.y != 0 || object->velocity.z != 0)) {
            func_8005DE80(object);
        }
    }
    if (object->unk93 > 0) {
        D_8011B774[object->unk93](object);
    } else if (object->unk91 != 0) {
        D_801246D8[object->unk91](object);
    }
    object->unk40.x = object->position.x - old.x;
    object->unk40.y = object->position.y - old.y;
    object->unk40.z = object->position.z - old.z;
    step.x = object->unk40.x - step.x;
    step.y = object->unk40.y - step.y;
    step.z = object->unk40.z - step.z;
    if (step.x != 0 || step.y != 0 || step.z != 0) {
        func_8004C7E8(object, &step);
    }
    object->flags &= ~0x2000;
    if ((object->flags & 0x4000004) != 0x4000000) {
        func_8002F3C4(object);
    }
}

__inline__ s32 func_8004DEB4(Contact *contacts, Object *object, s32 arg2)
{
    s32 i = 0;
    u32 time = g_time;

    for (; i < 15; i++, contacts++) {
        if (contacts->object == object && contacts->unk1C == arg2) {
            if (contacts->unk20 != time) {
                return time >= contacts->unk24;
            }
            break;
        }
    }
    return 1;
}

s8 func_8004DF28(Contact *contacts, Object *object, s32 arg2, u32 arg3)
{
    s32 i;

    if (!func_8004DEB4(contacts, object, arg2)) {
        return 0;
    }
    for (i = 0; i < 15; i++, contacts++) {
        if (contacts->unk24 < g_time) {
            func_800490B0(object, arg3 >> 16, &contacts->unk04, &contacts->unk10);
            contacts->object = object;
            contacts->unk1C = arg2;
            contacts->unk20 = g_time;
            contacts->unk24 = g_time + (arg3 & 0xFFFF);
            break;
        }
    }
    return 1;
}

__inline__ s8 func_8004E054(Object *object, ObjectNode *part)
{
    s32 result = 0;

    if (((part->unk52 >> 2) & 0xF) != 1) {
        result = 1;
    } else if ((object->flags & 0x60) != 0x20 || (part->unk53 >= 0x10 && part->unk53 < 0x12) || (s8)part->unk53 == 13) {
        if (object->ground != NULL && (object->ground->faces[object->groundIndex].flags & 2)) {
            result = 1;
        }
    }
    return result;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E0F0);
#else
/* What is left: the code is exact, but the first jump table sends cases 2, 5, 8 and 9 to the
 * `return -1` of case 1. The original sends them to their own. About 200 forms
 * of the two cases were tried. */
/* Whether an object can use a part of another one now: 0 for no, -1 for yes. */
s32 func_8004E0F0(Object *object, Object *other)
{
    WarriorData *data = object->data;
    s8 slot = other->unk53 - 13;

    switch (slot) {
    case 1:
        if (g_time >= data->mover.unk94 && func_8004E054(object, (ObjectNode *)other)) {
            if (object->flags & 0x10) {
                if (((WarriorData *)object->data)->side->character != 11) {
                    return -1;
                }
            } else {
                return -1;
            }
        }
        return 0;
    case 0:
    case 3:
    case 4:
        if (data->mover.unk08 != 0 || !func_8004E054(object, (ObjectNode *)other)) {
            return 0;
        }
        /* fall through */
    case 2:
    case 5:
    case 8:
    case 9:
        return -1;
    default:
        if (other->unk53 >= 12) {
            return 0;
        }
        switch ((other->unk52 >> 2) & 0xF) {
        case 0:
        case 3:
        case 4:
            return -1;
        case 2:
            if (object->velocity.x != 0 || object->velocity.y != 0 || object->velocity.z != 0) {
                return -1;
            }
            return 0;
        }
        if (object->flags & 0x10) {
            data = object->data;
            switch ((other->unk52 >> 2) & 0xF) {
            case 7:
                return -((D_800DDD00[data->side->side] & 0x8000) != 0);
            case 8:
                return -((D_800DDD00[data->side->side] & 0x2000) != 0);
            case 6: {
                s32 pressed = 0;

                if ((D_800DDD00[data->side->side] & D_800DE6BC[3]) &&
                    !(D_800DDD08[data->side->side] & D_800DE6BC[3])) {
                    pressed = -!(data->flags & 0x40000);
                }
                return pressed;
            }
            case 9:
                return -((D_800DDD00[data->side->side] & 0x4000) != 0);
            case 10:
                return -((D_800DDD00[data->side->side] & 0x1000) != 0);
            case 5:
                return -((D_800DDD00[data->side->side] &
                          (D_800DE6BC[0] | D_800DE6BC[1] | D_800DE6BC[2])) != 0);
            }
        }
        return 0;
    }
}
#endif

s32 func_8004E540(Object *object, SoundEmitter *emitter, s32 time)
{
    s16 kind = time & 7;
    WarriorData *data = object->data;
    s8 slot = emitter->unk53 - 13;

    time >>= 3;
    switch (slot) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        data->mover.effects[emitter->unk53 - 13].unk00 = emitter;
        data->mover.effects[emitter->unk53 - 13].time = time;
        break;
    case 5:
        if (time == 0) {
            if (!(object->flags & 0x20) || (data->mover.unk04 == -1 && data->mover.unk48 <= 0)) {
                data->mover.effects[5].unk00 = emitter;
                data->mover.effects[5].time = 0;
                data->mover.unk06 = 0;
            }
            return 0;
        }
        data->mover.effects[5].unk00 = emitter;
        data->mover.effects[5].time = time;
        data->mover.unk06 = kind;
        return 1;
    case 8:
        if (time == 0) {
            object->flags |= 0x80;
        }
        return 0;
    case 9:
        data->mover.effects[2].unk00 = emitter;
        data->mover.effects[2].time = time;
        break;
    default:
        func_8005A74C(emitter, time);
        break;
    }
    return 0;
}

void func_8004E66C(MoverData *data, s8 active)
{
    s32 *totals = data->totals;
    MoverChange *change;
    s32 i;

    func_80098F48((u8 *)totals, 0, sizeof(data->totals));
    if (!active) {
        data->totals[2] = 0x1000;
        return;
    }
    for (i = 0, change = data->changes; i < 20; i++, change++) {
        if (change->frames != 0) {
            change->frames--;
            if (change->kind == 5) {
                if (change->source->timer != 0) {
                    totals[5] = (s32)change->source;
                } else {
                    change->kind = 0;
                    change->frames = 0;
                }
            } else if (change->kind == 7) {
                if (change->source->timer == 0) {
                    change->kind = 0;
                    change->frames = 0;
                } else {
                    totals[7] = (s32)change->source;
                    totals[2] += change->amount;
                }
            } else {
                totals[change->kind] += change->amount;
            }
        } else {
            change->kind = 0;
        }
    }
    totals += 2;
    if (*totals >= 0xFD8) {
        *totals = 0x29;
    } else {
        *totals = 0x1000 - *totals;
    }
}

/* Throws an object off the part that it has touched. The part says along which of its axes. */
void func_8004E7C8(Object *object, MoverData *data)
{
    PushPart *part = data->effects[5].unk00;
    Vec3 axis;
    Vec3 speed;
    s32 factor; /* also the length of speed */
    s32 way;

    if (part != NULL) {
        way = data->unk06 - 1;
        if (way < 0) {
            axis.x = 0;
            axis.y = 0x1000;
            axis.z = 0;
        } else {
            /* The match needs a loop around this test: perhaps a macro. */
            do {
                if (way & 1) {
                    axis.x = part->rotation.m[0][way >> 1];
                    axis.y = part->rotation.m[1][way >> 1];
                    axis.z = part->rotation.m[2][way >> 1];
                } else {
                    axis.x = -part->rotation.m[0][way >> 1];
                    axis.y = -part->rotation.m[1][way >> 1];
                    axis.z = -part->rotation.m[2][way >> 1];
                }
            } while (0);
        }
        factor = -(VEC_DOT(&object->velocity, &axis) * 2);
        VEC_SCALE(&speed, &axis, factor, 12);
        VEC_ADD(&speed, &object->velocity, &speed);
        VEC_SCALE(&axis, &axis, part->strength, 12);
        VEC_ADD(&speed, &speed, &axis);
        factor = VEC_LENGTH_LONG(&speed);
        if (factor > part->limit) {
            factor = FixedMul(part->limit, 0x40000000 / factor, 18);
            VEC_SCALE(&speed, &speed, factor, 12);
        }
        object->velocity = speed;
        {
            s32 lift = object->velocity.y;

            data->unk48 = lift;
            if (lift > 0) {
                data->unk48 = lift;
                data->unk05 = 0;
                data->unk04 = 1;
                object->flags |= 0x20;
            }
        }
    } else if (!(object->flags & 0x20)) {
        data->unk48 = 0;
    }
}

/* Adds to the speed upwards of an object, which leaves the ground if it then rises. */
static __inline__ void AddLift(Object *object, MoverData *data, s32 lift)
{
    data->unk48 += lift;
    if (data->unk48 > 0) {
        if (data->unk04 <= 0) {
            object->flags |= 0x20;
            if (lift > 0) {
                data->unk04 = 1;
                data->unk05 = data->move.unk2C;
            }
        }
    } else if ((object->flags & 0x20) && data->unk48 < 0 && data->unk04 >= 0) {
        data->unk04 = -1;
    }
}

/* Adds the push of a part to the step of an object. */
void func_8004ECD0(Object *object, MoverData *data, PushPart *part, Vec3 *step, s32 limit)
{
    Vec3 push;
    s32 distance; /* then the strength there, or the greatest speed */
    s32 range;
    s32 square; /* then the factor that brings the step down to the limit */

    if (part->limit != 0) {
        if (part->limit & PUSH_FADES) {
            VEC_SUB(&push, &part->position, &object->position);
            distance = func_8003524C(push.x, push.y, push.z);
            range = part->sizes[0];
            if (range < part->sizes[1]) {
                range = part->sizes[1];
            }
            if (range < part->sizes[2]) {
                range = part->sizes[2];
            }
            range <<= 5;
            if (distance > range) {
                return;
            }
            distance = FixedMul(distance, 0x40000000 / range, 18);
            distance = FixedMul(0x1000 - distance, part->strength, 12);
            /* This loop and the one below: the match needs them, perhaps macros. */
            do {
                push.y = 0;
            } while (0);
            func_8009D838(push.x, 0, push.z);
            push.x = FixedMul(SCRATCHPAD->normal.vx, distance, 12);
            push.y = FixedMul(SCRATCHPAD->normal.vy, distance, 12);
            push.z = FixedMul(SCRATCHPAD->normal.vz, distance, 12);
        } else {
            do {
                push.x = part->position.x - object->position.x;
                push.y = part->position.y - object->position.y;
                push.z = part->position.z - object->position.z;
                push.y = 0;
            } while (0);
            func_8009D838(push.x, 0, push.z);
            push.x = FixedMul(SCRATCHPAD->normal.vx, part->strength, 12);
            push.y = FixedMul(SCRATCHPAD->normal.vy, part->strength, 12);
            push.z = FixedMul(SCRATCHPAD->normal.vz, part->strength, 12);
        }
        VEC_ADD(step, step, &push);
    } else {
        push.x = part->rotation.m[0][1];
        push.y = part->rotation.m[1][1];
        push.z = part->rotation.m[2][1];
        VEC_SCALE(&push, &push, part->strength, 12);
        VEC_ADD(step, step, &push);
        square = FixedMul(step->x, step->x, 12) + FixedMul(step->z, step->z, 12);
        distance = limit + part->strength;
        if (square > FixedMul(distance, distance, 12)) {
            s32 length = square < 0 ? SquareRoot12((u32)square >> 2) << 1 : SquareRoot12(square);

            square = FixedMul(distance, 0x40000000 / length, 18);
            step->x = FixedMul(step->x, square, 12);
            step->z = FixedMul(step->z, square, 12);
        }
    }
    AddLift(object, data, push.y);
}

s32 func_8004F21C(Object *object)
{
    MoverData *data;
    s32 slope;

    if (object->ground != NULL) {
        slope = FixedMul(object->ground->faces[object->groundIndex].normalX, object->ground->rotation.m[1][0], 12) + FixedMul(object->ground->faces[object->groundIndex].normalY, object->ground->rotation.m[1][1], 12)
            + FixedMul(object->ground->faces[object->groundIndex].normalZ, object->ground->rotation.m[1][2], 12);
        if (slope > 0x800) {
            data = object->data;
            if (slope > 0xB50) {
                data->unk48 = data->move.speed;
            } else {
                data->unk48 = FixedMul(data->move.speed, slope, 12);
            }
            if (data->unk0C != 0) {
                data->unk48 *= 2;
            }
            if (data->effects[3].unk00 != NULL) {
                data->unk48 = FixedMul(data->unk48, ((s32 *)data->effects[3].unk00)[24], 12);
            }
            if (data->unk48 != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x1000 at no distance, 0 from the range on. */
static __inline__ s32 Falloff(s32 distance, s32 range)
{
    if (distance >= range) {
        return 0;
    }
    return 0x1000 - FixedMul(distance, 0x40000000 / range, 18);
}

__inline__ s32 func_8004F378(Object *from, Object *to, Vec3 *delta)
{
    Vec3 local;
    s32 distance;
    s32 range;

    if (delta == NULL) {
        delta = &local;
    }
    delta->x = to->position.x - from->position.x;
    delta->y = to->position.y - from->position.y;
    delta->z = to->position.z - from->position.z;
    distance = func_8003524C(delta->x, delta->y, delta->z);
    range = to->unk7A << 5;
    return Falloff(distance, range);
}

static __inline__ s32 Pull(Object *object, Object *source, Vec3 *delta)
{
    Vec3 local;
    s32 distance;
    s32 range;

    if (delta == NULL) {
        delta = &local;
    }
    delta->x = source->position.x - object->position.x;
    delta->y = source->position.y - object->position.y;
    delta->z = source->position.z - object->position.z;
    distance = func_8003524C(delta->x, delta->y, delta->z);
    range = source->unk7A << 5;
    if (distance < range) {
        return 0x1000 - FixedMul(distance, 0x40000000 / range, 18);
    }
    return 0;
}

void func_8004F45C(Object *object, MoverData *data, Vec3 *step)
{
    Vec3 delta;
    MoverChange *change;
    s32 strength;
    s32 i;

    for (i = 0, change = data->changes; i < 20; i++, change++) {
        if (change->kind == 6) {
            strength = Pull(object, change->source, &delta);
            if (strength != 0) {
                do {
                    strength = FixedMul(strength, change->amount, 12);
                } while (0);
                delta.y = 0;
                func_8009D838(delta.x, delta.y, delta.z);
                delta.x = FixedMul(SCRATCHPAD->normal.vx, strength, 12);
                delta.y = FixedMul(SCRATCHPAD->normal.vy, strength, 12);
                delta.z = FixedMul(SCRATCHPAD->normal.vz, strength, 12);
                VEC_ADD(step, step, &delta);
            }
        }
    }
}

/* Whether a part of the level acts on an object. */
#define IS_PART_ACTIVE(object, part) \
    ((((part)->unk52 >> 2) & 0xF) != 1 || ((object)->flags & 0x60) != 0x20)

/* Works out the speed of an object from the step that it wants to take, and its speed so far. */
void func_8004F680(Object *object, Vec3 *step, s32 buttons)
{
    MoverData *data = object->data;
    Vec3 *velocity = &object->velocity;
    PushPart *part;
    s32 scale;
    s32 slowed; /* the same, twice as much at times; at the end the length of step */
    s32 maxSpeed;
    s32 friction;
    s32 grip;
    s32 length; /* first the rate of turning, which is put back; also a factor */
    s32 i;

    if ((buttons & 0xF000) == 0xF000) {
        scale = 0x1000;
        if ((object->flags & 0x4000010) == 0x10) {
            part = data->effects[0].unk00;
            if (part != NULL && IS_PART_ACTIVE(object, part)) {
                Vec3 push;

                push = *step;
                func_8004ECD0(object, data, part, &push, data->move.unk18);
            }
        }
    } else {
        /* This loop and the next two: the match needs them, perhaps macros. */
        do {
            slowed = data->totals[2];
            scale = slowed;
            if (data->unk0A != 0) {
                slowed *= 2;
            }
        } while (0);
        length = data->unk12;
        if (slowed == 0x1000) {
            ObjectChannel *channel;

            i = object->channelCount;
            if (i != 0) {
                channel = object->channels;
                do {
                    channel->unk08 = channel->unk0A;
                    if (channel->unk08 == 0) {
                        channel->unk08 = 0x1000;
                    }
                    channel++;
                } while (--i != 0);
            }
        } else {
            ObjectChannel *channel;
            s32 count;

            data->unk12 = FixedMul(length, slowed, 12);
            if (data->unk12 <= 0) {
                data->unk12 = 1;
            } else if (data->unk12 > 0x800) {
                data->unk12 = 0x800;
            }
            count = object->channelCount;
            if (count != 0) {
                channel = object->channels;
                do {
                    if (channel->unk0A != 0) {
                        channel->unk08 = FixedMul(channel->unk0A, slowed, 12);
                        if (channel->unk08 <= 0) {
                            channel->unk08 = 1;
                        } else if (channel->unk08 > 0x800) {
                            channel->unk08 = 0x800;
                        }
                    }
                    channel++;
                } while (--count != 0);
            }
        }
        if (!(object->flags & 0x10) ||
            D_800C9170[((WarriorData *)object->data)->side->character](object, 10, (s32)step) < 0) {
            func_800525D4(object, step, data->unk12);
        }
        data->unk12 = length;
        if ((object->flags & 0x4020) == 0x20) {
            maxSpeed = data->move.unk18;
            friction = data->move.unk1C;
            grip = data->move.unk20;
            velocity->y = 0;
        } else {
            maxSpeed = data->move.unk14;
            friction = data->move.unk24;
            grip = data->move.unk28;
        }
        do {
            part = data->effects[4].unk00;
            if (part != NULL && IS_PART_ACTIVE(object, part)) {
                grip = FixedMul(grip, part->strength, 12);
                friction = FixedMul(friction, part->limit, 12);
            } else if (object->flags & 0x40) {
                object->velocity.x = object->velocity.y = object->velocity.z = 0;
            }
        } while (0);
        maxSpeed = FixedMul(maxSpeed, slowed, 12);
        do {
            part = data->effects[3].unk00;
            if (part != NULL && IS_PART_ACTIVE(object, part)) {
                maxSpeed = FixedMul(maxSpeed, part->strength, 12);
            }
        } while (0);
        length = VEC_LENGTH_LONG(velocity);
        if (length > friction) {
            s32 factor = FixedMul(length - friction, 0x40000000 / length, 18);

            VEC_SCALE(velocity, velocity, factor, 12);
        } else {
            velocity->x = velocity->y = velocity->z = 0;
        }
        if (length < maxSpeed || VEC_DOT(step, velocity) < 0) {
            VEC_SCALE(step, step, grip, 12);
            VEC_ADD(step, step, velocity);
            if (data->unk08 < 7) {
                length = VEC_LENGTH_LONG(step);
                if (length > maxSpeed) {
                    length = FixedMul(maxSpeed, 0x40000000 / length, 18);
                    VEC_SCALE(step, step, length, 12);
                }
            }
        } else {
            *step = *velocity;
        }
        VEC_ADD(step, step, &data->unk50);
        if (data->unk08 == 7 && data->move.speed != 0) {
            AddLift(object, data, data->move.speed);
            buttons |= D_800DE6BC[3];
        }
        data->unk50.x = data->unk50.y = data->unk50.z = 0;
        if (object->flags & 0x10) {
            Side *side = ((WarriorData *)object->data)->side;

            if (side->flags & 4) {
                s16 lean = side->unk42;
                s16 turn = object->heading - object->targetHeading;

                if (turn != 0) {
                    s16 limit = (u32)VEC_LENGTH_LONG(step) >> 4;

                    limit = limit > ((WarriorData *)object->data)->side->unk40
                                ? ((WarriorData *)object->data)->side->unk40
                                : limit;
                    if (turn > 0x800) {
                        turn -= 0x1000;
                    } else if (turn < -0x800) {
                        turn += 0x1000;
                    }
                    if (turn < 0) {
                        turn = object->unkBA - lean;
                    } else {
                        turn = object->unkBA + lean;
                    }
                    if (turn > 0x800) {
                        turn -= 0x1000;
                    } else if (turn < -0x800) {
                        turn += 0x1000;
                    }
                    if (turn > limit) {
                        turn -= lean;
                    } else if (turn < -limit) {
                        turn += lean;
                    }
                    object->unkBA = turn & 0xFFF;
                } else {
                    object->unkBA = func_800524D0(0, object->unkBA, lean * 2);
                }
                func_8009E4B4(&object->rotation, &object->rotation, object->unkBA);
            }
        }
        part = data->effects[0].unk00;
        if (part != NULL && IS_PART_ACTIVE(object, part)) {
            func_8004ECD0(object, data, part, step, maxSpeed);
        }
        if (!((object->flags & 0x10) && (((WarriorData *)object->data)->flags & 0x20000) &&
              (object->velocity.x != 0 || object->velocity.z != 0) && object->unk40.x == 0 &&
              object->unk40.z == 0) &&
            data->totals[6] != 0) {
            func_8004F45C(object, data, step);
        }
        object->velocity = *step;
    }
    if (object->flags & 0x20) {
        s32 limit;
        s32 speed;

        if (data->unk04 > 0) {
            s32 lift;

            limit = FixedMul(data->move.unk0C, scale, 12);
            if (data->unk0C != 0) {
                limit *= 2;
            }
            lift = 0;
            if (buttons & D_800DE6BC[3]) {
                lift = data->move.unk04;
            }
            lift = FixedMul(lift, scale, 12);
            if (data->effects[3].unk00 != NULL) {
                limit = FixedMul(limit, ((PushPart *)data->effects[3].unk00)->limit, 12);
            }
            speed = data->unk48;
            if (speed < limit) {
                data->unk48 = speed + lift;
                if (data->unk48 > limit) {
                    data->unk48 = limit;
                }
            }
        } else if (data->unk04 < 0) {
            speed = data->unk48;
            if (speed > data->move.unk10) {
                data->unk48 = speed + data->move.unk08;
                if (data->unk48 < data->move.unk10) {
                    data->unk48 = data->move.unk10;
                }
            }
        }
        object->velocity.y = data->unk48;
        if (data->unk04 == 0) {
            data->unk04 = -1;
        }
    } else if (object->velocity.x != 0 || object->velocity.z != 0) {
        Ground *ground = object->ground;
        GroundFace *face;

        if (ground != NULL) {
            face = &ground->faces[object->groundIndex];
            if (FixedMul(face->normalX, ground->rotation.m[1][0], 12) +
                    FixedMul(face->normalY, ground->rotation.m[1][1], 12) +
                    FixedMul(face->normalZ, ground->rotation.m[1][2], 12) <
                0x1000) {
                length = VEC_LENGTH_LONG(&object->velocity);
                if (length != 0) {
                    VEC_ADD(step, &object->position, &object->velocity);
                    func_800353B4(object->ground, object->groundIndex, step, step);
                    VEC_SUB(step, step, &object->position);
                    slowed = VEC_LENGTH_LONG(step);
                    if (slowed != 0) {
                        slowed = FixedMul(length, 0x40000000 / slowed, 18);
                        VEC_SCALE(&object->velocity, step, slowed, 12);
                    } else {
                        object->velocity.x = object->velocity.y = object->velocity.z = 0;
                    }
                }
            }
        }
    }
    for (i = 6; i >= 0; i--) {
        data->effects[i].unk00 = NULL;
    }
}

/* Throws sparks from where an object was hit, more of them for more damage. */
void func_80050B24(Object *object, Contact *contact, s32 damage, s32 speed)
{
    Vec3 from;
    s32 count;
    Object *effect;

    if (contact != NULL) {
        from.x = contact->unk04.x - contact->unk10.x;
        from.y = contact->unk04.y - contact->unk10.y;
        from.z = contact->unk04.z - contact->unk10.z;
    } else {
        from = object->lastPosition;
    }
    count = damage / 15;
    if (count <= 0) {
        count = 1;
    } else if (count > 15) {
        count = 15;
    }
    do {
        effect = func_800649F4(((WarriorData *)object->data)->side->side);
        if (contact != NULL) {
            effect->position = contact->unk04;
        } else {
            effect->position = object->lastPosition;
        }
        effect->position.x += (func_8005BAE0() & 0x1FFF) - 0x1000;
        effect->position.y += (func_8005BAE0() & 0x1FFF) - 0x1000;
        effect->position.z += (func_8005BAE0() & 0x1FFF) - 0x1000;
        effect->lastPosition = effect->position;
        effect->unk74 = effect->unk76 = effect->unk78 = effect->unk7A = 0x180;
        effect->velocity.x = effect->position.x - from.x;
        effect->velocity.y = effect->position.y - from.y;
        effect->velocity.z = effect->position.z - from.z;
        VEC_SET_LENGTH(&effect->velocity, speed);
    } while (--count);
}

/* Counts down the timers of something that moves, and adds up what has hit it in this frame.
 * Returns 1 when it can move again after a hit, -1 when it has fallen out of the level, or
 * else 0. */
s32 func_80050DAC(Object *object, MoverData *data, s32 *change)
{
    s32 result = 0;
    s32 i;
    Object *pickup; /* also the PushPart that hurts the object */
    Contact *contact;
    s8 immune;

    for (i = 0; i < 7; i++) {
        if (data->effects[i].unk00 != NULL && object->unkA2 < data->effects[i].time) {
            data->effects[i].unk00 = NULL;
        }
    }
    if (!(g_flags & 0x80)) {
        if (data->unk10 > 0) {
            if (--data->unk10 == 0 && (object->flags & 0x10)) {
                func_800526F0(&((WarriorData *)object->data)->unk4A8);
            }
        }
        if (data->unk0A != 0 && --data->unk0A == 0) {
            object->flags &= ~8;
        }
        if (data->unk0C != 0) {
            data->unk0C--;
        }
    }
    pickup = data->effects[6].unk00;
    if (pickup != NULL && (object->flags & 0x10) && pickup->unk4C == NULL && pickup->timer != 0) {
        func_8005273C(object, pickup, data);
    }
    if (data->unk08 != 0 && --data->unk08 == 0) {
        result = 1;
    }
    if (object->flags & 0x40) {
        data->unk48 = 0;
        data->unk05 = 0;
        data->unk04 = 0;
        object->velocity.y = 0;
    } else if (object->flags & 0x20) {
        if (object->velocity.y > 0 && data->unk48 <= 0) {
            data->unk48 = object->velocity.y;
            data->unk04 = 1;
            data->unk05 = data->move.unk2C;
        }
        if (data->unk48 <= data->move.unk10) {
            if (++data->unk05 > 60 && object->ground == NULL) {
                data->unk48 = 0;
                data->unk05 = 0;
                result = -1;
                object->flags &= ~0x20;
            }
        }
        if (data->unk04 > 0) {
            if (++data->unk05 > data->move.unk2C) {
                data->unk05 = 0;
                data->unk04 = 0;
            }
        }
    }
    immune = 0;
    if (data->unk10 != 0 || data->totals[10] != 0) {
        immune = 1;
    }
    {
        s32 event;
        s32 damage;
        s32 slowed;
        s32 total;
        Vec3 delta;

        pickup = data->effects[1].unk00;
        event = 7;
        damage = 0;
        slowed = 0;
        if (pickup != NULL && !immune) {
            u32 hit = ((PushPart *)pickup)->damage;

            data->unk94 = g_time + (hit >> 16);
            damage = hit & 0xFFFF;
            slowed = 0x199;
            if (object->flags & 0x10) {
                func_80050B24(object, NULL, damage, 0);
            }
        }
        for (i = 0, contact = data->contacts; i < 15; i++, contact++) {
            Object *other;
            s32 push; /* first the radius of an explosion, and the distance as a part of it */

            if (contact->unk20 != g_time) {
                continue;
            }
            other = contact->object;
            if (other == NULL || other->unk92 == 0) {
                continue;
            }
            if (other->unk92 == OBJECT_PROJECTILE) {
                if (!(s8)func_80040A50(other, object)) {
                    continue;
                }
                if (func_80043834(other)) {
                    event = 9;
                } else if (immune) {
                    continue;
                }
                push = func_800434E8(other);
                if (push != 0) {
                    VEC_SUB(&delta, &object->lastPosition, &other->lastPosition);
                    delta.x = func_8003524C(delta.x, delta.y, delta.z);
                    if (delta.x > push << 12) {
                        continue;
                    }
                    push = delta.x / push;
                    damage += (0x1000 - push) * func_8004349C(other, NULL) >> 12;
                } else {
                    damage += func_8004349C(other, NULL);
                }
                if ((object->flags & 0x10) && (((WarriorData *)object->data)->flags & 0x40000)) {
                    push = 0;
                } else {
                    push = func_80043788(other);
                    slowed += push >> 16;
                    push = (s16)push;
                }
            } else if (other->unk92 == OBJECT_SUMMONED) {
                if (immune) {
                    continue;
                }
                damage += func_80046A54(other);
                push = func_80046A70(other);
                slowed += push >> 16;
                push = (s16)push;
            } else if (other->flags & 0x10) {
                Vec3 shield;

                D_800C9170[((WarriorData *)other->data)->side->character](other, 8, (s32)&shield);
                event = 9;
                damage += shield.x;
                push = shield.y;
                slowed += shield.z;
            } else {
                continue;
            }
            {
                push = FixedMul(data->unk4C, push, 12);
                func_8009D838(contact->unk10.x, contact->unk10.y, contact->unk10.z);
                delta.x = FixedMul(SCRATCHPAD->normal.vx, push, 12);
                delta.y = FixedMul(SCRATCHPAD->normal.vy, push, 12);
                delta.z = FixedMul(SCRATCHPAD->normal.vz, push, 12);
                VEC_ADD(&data->unk50, &data->unk50, &delta);
            }
            if (!immune && (object->flags & 0x10)) {
                func_80050B24(object, contact, damage, push);
            }
        }
        if (damage != 0) {
            if ((object->flags & 0x10) && object->unk93 == 0) {
                D_800C9170[((WarriorData *)object->data)->side->character](object, event, 0);
            }
            if (data->unk08 == 0) {
                result = 0;
                data->unk08 = 7;
                slowed = FixedMul(data->unk4C, slowed, 12);
                data->move.speed = FixedMul(data->move.speed, slowed, 12);
                data->move.unk04 = FixedMul(data->move.unk04, slowed, 12);
            }
        }
        total = data->totals[8];
        *change = total;
        if (!immune) {
            *change = total - (damage + data->totals[1] + data->totals[4]);
        }
    }
    return result;
}

__inline__ void func_80051598(Object *object)
{
    s32 i = object->trackCount;
    ObjectTrack *track;

    if (i != 0) {
        track = object->tracks;
        do {
            i--;
            track->unk09 = 0;
            track->unk0A = 0;
            track->unk14 = -track->unk08;
            track++;
        } while (i != 0);
    }
}

__inline__ void func_800515DC(Object *object)
{
    s32 i = object->channelCount;
    ObjectChannel *channel;

    if (i != 0) {
        channel = object->channels;
        do {
            channel->tilt = 0;
            channel->turn = 0;
            channel++;
        } while (--i != 0);
    }
}

__inline__ void func_80051614(Object *object)
{
    object->flags &= ~8;
    func_800350C4(object->unk60, 0);
    func_80051598(object);
    func_800515DC(object);
}

void func_800516C0(Object *object)
{
    object->heading = 0x1000;
    object->unk84 = 0x80;
    object->nodeFlags = 0;
    func_80051614(object);
    object->flags &= 0x12000012;
    func_800521F4(object);
    object->velocity.x = object->velocity.y = object->velocity.z = 0;
    object->unk40.x = object->unk40.y = object->unk40.z = 0;
    func_8002F238(object, 0, 0);
    object->spheres = NULL;
    object->flags |= 4;
}

void func_800517D4(ObjectNode *node, u8 *block, u8 *old)
{
    ObjectNode **link = &node->child;

    for (node = node->child; node != NULL; node = node->next) {
        if (node->kind != 0) {
            ObjectNode *copy = (ObjectNode *)(block + ((u8 *)node - old));

            *link = copy;
            link = &copy->next;
            func_800517D4(copy, block, old);
            if (copy->kind == 4) {
                copy->unk70 = 0;
            } else if (copy->kind == 7) {
                if (copy->unk58 != NULL) {
                    copy->unk58 = block + ((u8 *)copy->unk58 - old);
                }
            }
            if (!(copy->flags & 0x10) && copy->child == NULL) {
                copy->flags |= 8;
            }
        }
    }
    *link = NULL;
}

/* Puts an object at the head of a list. */
static __inline__ Object *PushObject(Object **list, Object *object)
{
    Object *first = *list;

    *list = object;
    object->unk91 = 0;
    object->next = first;
    return object;
}

/* Where something in the block of old is in its copy. */
#define MOVED(type, pointer) ((type)((u8 *)object + ((u8 *)(pointer) - (u8 *)old)))

/* Clones an object, with everything it owns, or takes a free one back into use. */
Object *func_800518CC(Object *object)
{
    Object *old = object;

    if (object == NULL) {
        return NULL;
    }
    if (!(object->nodeFlags & NODE_FREE)) {
        ObjectNode *node;
        ObjectNode **link;

        object = malloc3(object->size);
        if (object == NULL) {
            return NULL;
        }
        func_80098FE8((u8 *)object, (u8 *)old, old->size);
        object->flags &= ~2;
        if (object->unk60 != NULL) {
            object->unk60 = MOVED(void *, old->unk60);
        }
        if (object->unkA4.value != 0 && !(object->unkA4.value & 1)) {
            object->unkA4.array = MOVED(s32 *, old->unkA4.array);
        }
        if (object->data != NULL) {
            object->data = MOVED(void *, old->data);
        }
        if (object->unkC8 != NULL) {
            object->unkC8 = MOVED(ObjectNode *, object->unkC8);
        }
        if (object->tracks != NULL) {
            s32 count = object->trackCount;
            ObjectTrack *track;

            object->tracks = track = MOVED(ObjectTrack *, object->tracks);
            do {
                if (track->unk10 != NULL) {
                    track->unk10 = MOVED(void *, track->unk10);
                }
                track->unk18 = MOVED(void *, track->unk18);
                track++;
            } while (--count != 0);
        }
        if (object->channels != NULL) {
            s32 count = object->channelCount;
            ObjectChannel *channel;

            object->channels = channel = MOVED(ObjectChannel *, object->channels);
            do {
                if (channel->node != NULL) {
                    channel->node = MOVED(void *, channel->node);
                }
                channel++;
            } while (--count != 0);
        }
        link = &object->children;
        for (node = object->children; node != NULL; node = node->next) {
            if (node->kind != 0) {
                ObjectNode *copy = MOVED(ObjectNode *, node);

                *link = copy;
                link = &copy->next;
                func_800517D4(copy, (u8 *)object, (u8 *)old);
                if (copy->kind == 4) {
                    copy->unk70 = 0;
                } else if (copy->kind == 7) {
                    if (copy->unk58 != NULL) {
                        copy->unk58 = MOVED(void *, copy->unk58);
                    }
                }
                if (!(copy->flags & 0x10) && copy->child == NULL) {
                    copy->flags |= 8;
                }
            }
        }
        *link = NULL;
    }
    object->heading = 0x1000;
    object->unk84 = 0x80;
    object->unk04 = NULL;
    object->nodeFlags = 0;
    object->flags &= ~8;
    func_800350C4(object->unk60, 0);
    {
        s32 count = object->trackCount;

        if (count != 0) {
            ObjectTrack *track = object->tracks;

            do {
                track->unk09 = 0;
                track->unk0A = 0;
                track->unk14 = -track->unk08;
                track++;
            } while (--count != 0);
        }
    }
    {
        s32 count = object->channelCount;

        if (count != 0) {
            ObjectChannel *channel = object->channels;

            do {
                channel->turn = channel->tilt = 0;
                channel++;
            } while (--count != 0);
        }
    }
    object->flags &= 0x12000012;
    func_800521F4(object);
    object->velocity.x = object->velocity.y = object->velocity.z = 0;
    object->unk40.x = object->unk40.y = object->unk40.z = 0;
    func_8002F238(object, 0, 0);
    object->spheres = NULL;
    object->flags |= 4;
    if (object->flags & 0x10000000) {
        return PushObject(&D_800DE9CC, object);
    }
    if (object->flags & 0x2000000) {
        return PushObject(&D_800DE9C8, object);
    }
    object->next = D_800DE988->objects;
    D_800DE988->objects = object;
    return object;
}

void func_80051C98(Object *object)
{
    if (object->flags & 2) {
        object->nodeFlags |= NODE_FREE;
    } else {
        free3(object);
    }
}

void func_80051CE0(ObjectNode *parent, Object *object)
{
    ObjectNode *node;

    for (node = parent->child; node != NULL; node = node->next) {
        if (!(node->flags & 0x81) && node->kind != 0) {
            if (node->kind == 5 && (s16)node->unk5E != 0 && !(node->unk54.word & 0xF)) {
                ObjectNode *nearest = (ObjectNode *)object->unk4C;

                if (nearest != NULL) {
                    Vec3 old;
                    Vec3 delta;

                    VEC_SUB(&old, &object->position, &nearest->position);
                    VEC_SUB(&delta, &object->position, &node->position);
                    if (VEC_DOT(&delta, &delta) < VEC_DOT(&old, &old)) {
                        object->unk4C = (Object *)node;
                    }
                } else {
                    object->unk4C = (Object *)node;
                }
            }
            func_80051CE0(node, object);
        }
    }
}

/* Hangs an object on another one: below part, or below the part of its own choice. Returns that
 * part. */
Object *func_80051EFC(Object *object, Object *to, Object *part, s32 arg3)
{
    object->unk98.pad = arg3;
    if (part == NULL) {
        object->unk4C = NULL;
        if (SCRATCHPAD->unkC8 != NULL) {
            void *stack;
            ObjectNode *node;

            USE_SCRATCH_STACK(stack);
            for (node = to->children; node != NULL; node = node->next) {
                if (!(node->flags & 0x81) && node->kind != 0) {
                    if (node->kind == 5 && (s16)node->unk5E != 0 && !(node->unk54.word & 0xF)) {
                        Object *held = object->unk4C;

                        if (held != NULL) {
                            Vec3 old;
                            Vec3 new;

                            VEC_SUB(&old, &object->position, &held->position);
                            VEC_SUB(&new, &object->position, &node->position);
                            if (VEC_DOT(&new, &new) < VEC_DOT(&old, &old)) {
                                object->unk4C = (Object *)node;
                            }
                        } else {
                            object->unk4C = (Object *)node;
                        }
                    }
                    func_80051CE0(node, object);
                }
            }
            LEAVE_SCRATCH_STACK(stack);
        } else {
            part = to;
        }
    }
    if (part == to) {
        for (part = (Object *)part->children; part != NULL; part = (Object *)part->unk04) {
            if ((*(s32 *)&part->unk50 & 0x81FF) == 5) {
                break;
            }
        }
        if (part == NULL) {
            part = to;
        }
    }
    /* The match needs these two apart from the rest: perhaps a macro. */
    do {
        object->unk04 = part->children;
        part->children = (ObjectNode *)object;
    } while (0);
    part->nodeFlags &= ~8;
    object->unk4C = to;
    object->flags |= 0x20;
    return part;
}

void func_800521F4(Object *object)
{
    object->unk4C = NULL;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800521FC);
#else
/* What is left: the flag updates are done in steps that a plain s32 folds together; Object.flags is probably made of bit-fields there (include/object.h). */
void func_800521FC(Object *object, s32 frames, s32 fadeIn)
{
    u8 alpha;

    if (!fadeIn) {
        if (!(object->flags & 0x100000)) {
            object->flags = (object->flags & 0xFFF1FFFF) | 0x40000 | 0x100000;
            object->red = 0x7F;
        }
        alpha = object->red - object->red / (frames + 1);
    } else {
        alpha = object->red + (0x7F - object->red) / (frames + 1);
        if (frames == 0) {
            object->flags = object->flags & 0xFFF1FFFF & 0xFFEFFFFF;
        }
    }
    object->red = object->green = object->blue = alpha;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800522EC);
#else
/* What is left: the flag updates are done in steps that a plain s32 folds together; Object.flags is probably made of bit-fields there (include/object.h). */
s32 func_800522EC(Object *object, u16 time)
{
    if (object->flags & 0x01000000) {
        object->timer--;
        func_800521FC(object, object->timer, 0);
        if (object->timer == 0) {
            if (object->unk4C != NULL) {
                object->unk4C->nodeFlags |= 0x40;
            }
            object->nodeFlags |= NODE_DELETE;
            return 1;
        }
    } else {
        object->timer = time;
        object->unk90 = 0;
        object->unk92 = 0;
        if (object->unkC8 != NULL) {
            object->unkC8->flags |= 1;
        }
        object->flags |= 0x01000500;
    }
    return 0;
}
#endif
