#include "common.h"
#include "u_8004D55C.h"
#include "frontend_imports.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004D55C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004DEB4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004DF28);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E054);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E0F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E540);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E66C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004E7C8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004ECD0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004F21C);

/* 0x1000 at no distance, 0 from the range on. */
static __inline__ s32 Falloff(s32 distance, s32 range)
{
    if (distance >= range) {
        return 0;
    }
    return 0x1000 - FixedMul(distance, 0x40000000 / range, 18);
}

s32 func_8004F378(Object *from, Object *to, Vec3 *delta)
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004F45C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004F680);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_80050B24);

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800516C0);
#else
/* What is left: 2 words: the mask constant is loaded one instruction early. */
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
    object->unk94 = 0;
    object->flags |= 4;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800517D4);
#else
/* What is left: registers: the original keeps link in a saved register, as if it were live across the call. */
void func_800517D4(ObjectNode *node, u8 *block, u8 *old)
{
    ObjectNode **link = &node->child;

    for (node = node->child; node != NULL; node = node->next) {
        if (node->kind != 0) {
            ObjectNode *copy = (ObjectNode *)(block + ((u8 *)node - old));

            *link = copy;
            func_800517D4(copy, block, old);
            link = &copy->next;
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
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800518CC);

void func_80051C98(Object *object)
{
    if (object->flags & 2) {
        object->nodeFlags |= NODE_FREE;
    } else {
        free3(object);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_80051CE0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_80051EFC);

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
