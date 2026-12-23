#include "common.h"
#include "world.h"
#include "u_8002B57C.h"
#include "gte.h"
#include "u_8006082C.h"
#include "settings.h"
#include "u_8005BAE0.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002B57C);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C1C4);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002C628);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002CF00);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002D3B8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002D78C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002DDE0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002B57C", func_8002E170);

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
