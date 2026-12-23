#include "common.h"
#include "u_80034748.h"
#include "u_8004D55C.h"

void func_80034748(void)
{
}

void func_80034750(void)
{
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034758);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034A40);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034AA4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034AF0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034B4C);

void func_800350C4(void *model, s32 frame)
{
    if (model != NULL) {
        ((ModelHeader *)model)[-1].time = SCRATCHPAD->time + frame;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800350F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_8003517C);

void func_800351FC(void)
{
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035204);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_8003524C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035368);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800353B4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035C98);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035F58);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800362A8);
#else
/* What is left: most of it shifts by one word; the branches around the shared exit. */
GroundFace *func_800362A8(Ground *ground, GroundFace *face, s32 *edge)
{
    s32 link = GROUND_LINKS(ground)[face - ground->faces].neighbours[*edge];

    if (link != 0) {
        face = &ground->faces[(link >> 3) - 1];
        *edge = link & 3;
        if ((face->flags & FACE_ALWAYS_WALKABLE) ||
            FixedMul(face->normalX, ground->rotation.m[1][0], 12) +
                    FixedMul(face->normalY, ground->rotation.m[1][1], 12) +
                    FixedMul(face->normalZ, ground->rotation.m[1][2], 12) >=
                0xB51) {
            return face;
        }
        return NULL;
    }
    *edge = -1;
    return NULL;
}
#endif

s32 func_800363F8(Ground *ground, s32 index)
{
    FaceLink *link = GROUND_LINKS(ground);

    link += index;
    return link->unk00;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_8003642C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_8003697C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80036D84);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800371D0);
