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

void func_80051598(Object *object)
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

void func_800515DC(Object *object)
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_80051614);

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800521FC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8004D55C", func_800522EC);
