#include "common.h"
#include "u_8004D55C.h"
#include "world.h"
#include "u_80098270.h"
#include "u_8003427C.h"
#include "frontend_imports.h"
#include "u_8009D838.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004D55C);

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

s32 func_8004E054(Object *object, ObjectNode *part)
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E0F0);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E7C8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004ECD0);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004F680);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_80050DAC);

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
            channel->unk06 = 0;
            channel->unk04 = 0;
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
                if (channel->unk20 != NULL) {
                    channel->unk20 = MOVED(void *, channel->unk20);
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
                channel->unk04 = channel->unk06 = 0;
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
    object->unk9E = arg3;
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
