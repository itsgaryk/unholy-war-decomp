#include "common.h"
#include "u_8001D088.h"
#include "u_8001D494.h"
#include "u_80034748.h"
#include "u_80038CA0.h"
#include "u_8004D55C.h"
#include "u_8005CCB0.h"

Object *D_800DE70C; /* the one that is drawn */

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001D494);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001DBAC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001E40C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001E6B8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001F108);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001F84C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001FA94);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001FC9C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8002009C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_80020318);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_80020600);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_80020A70);

/* Draws an object if it is in view, and keeps track of whether it is (0x01 in its flags: not). */
void func_8002100C(Object *object)
{
    s32 brightness;

    func_8002F3C4(object);
    if (object->unk4C != NULL) {
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = object->unk7A;
    }
    object->flags |= 1;
    if ((s8)func_8001D090(&object->lastPosition, object->unk7A)) {
        brightness = FIXED_ONE;
        if (!(object->flags & 0x8000)) {
            brightness = -1;
        }
        if ((s8)func_800394C8(&object->lastPosition, object->unk7A, brightness, brightness, NULL)) {
            func_800350F0(object->unk60);
            object->flags &= ~1;
        }
    }
    if (!(object->flags & 1) || !(object->nodeFlags & 4)) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & (NODE_VISIBLE | NODE_DELETE))) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        D_800DE70C = object;
        func_80020A70(object);
        if (object->flags & 4) {
            object->flags &= ~4;
            object->nodeFlags &= ~4;
            func_800350C4(object->unk60, 1);
            object->lastPosition = object->position;
        }
    }
}

/* Puts a part of the scene back as it is at the start. */
void func_800211B0(ObjectNode *node, ObjectNode *parent)
{
    node->unk40.x = node->unk40.y = node->unk40.z = 0;
    node->flags &= 0x7A;
    if (parent != NULL && (parent->flags & NODE_VISIBLE)) {
        node->flags |= NODE_VISIBLE;
    }
    if (node->kind == 1) {
        Object *object = (Object *)node;

        func_80051614(object);
        object->flags &= ~0x7E5E04;
        if (object->flags & 0x8000) {
            object->nodeFlags |= NODE_VISIBLE;
            object->flags |= 0x800;
        }
        if (object->flags & 0x10000) {
            object->flags |= 0x4000;
        }
        func_8003083C(object, 0);
    } else if (node->kind == 2) {
        node->flags |= NODE_RELIGHT;
        func_800350C4(((Prop *)node)->unk60, 0);
    } else if (node->kind == 7) {
        func_800350C4(node->unk58, 0);
        if (parent == NULL && node->anim.track != NO_TRACK) {
            node->anim.track->time = -0x80;
        }
    } else if (node->kind == 3) {
        if (node->unk53 < 12) {
            func_8005A74C((SoundEmitter *)node, -1);
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8002130C);
