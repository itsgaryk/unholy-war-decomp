#include "common.h"
#include "u_8004D55C.h"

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_8004F378);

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

void func_80051614(Object *object)
{
    object->flags &= ~8;
    func_800350C4(object->unk60, 0);
    func_80051598(object);
    func_800515DC(object);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800516C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800517D4);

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
