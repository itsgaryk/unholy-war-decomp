#include "common.h"
#include "gte.h"
#include "render.h"
#include "u_8001D088.h"
#include "u_8001D494.h"
#include "u_80034748.h"
#include "u_8003427C.h"
#include "u_80038CA0.h"
#include "u_8004D55C.h"
#include "u_8005CCB0.h"
#include "effects.h"
#include "u_8009D838.h"

Object *D_800DE70C; /* the one that is drawn */

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001D494);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001DBAC);

/* Places an object that hangs on a part of another one: on the middle of a face, or on its origin.
 * Returns 0 if there is no such part, or if it is gone and the object goes too. */
s32 func_8001E40C(ObjectNode *parent, Object *object)
{
    Ground *part = (Ground *)object->unk4C;
    s32 face;

    if (part == NULL) {
        return 0;
    }
    gte_SetRotMatrix(&parent->rotation);
    face = object->unk98.pad >> 1;
    if (face == 0) {
        object->position = parent->position;
    } else {
        Vec3 middle;
        GroundFace *on = &part->faces[face - 1];
        GroundVertex *a = &part->vertices[on->vertices[0]];
        GroundVertex *b = &part->vertices[on->vertices[1]];
        GroundVertex *c = &part->vertices[on->vertices[2]];
        GroundVertex *d = &part->vertices[on->vertices[3]];

        middle.x = ((a->x + b->x + c->x + d->x) >> 2) << 5;
        middle.y = ((a->y + b->y + c->y + d->y) >> 2) << 5;
        middle.z = ((a->z + b->z + c->z + d->z) >> 2) << 5;
        /* In a macro: the loop keeps the address of middle from being set up too early. */
        do {
            ApplyRotMatrixLV((VECTOR *)&middle, (VECTOR *)&object->position);
        } while (0);
        VEC_ADD(&object->position, &object->position, &parent->position);
    }
    if (object->flags & 4) {
        object->offset = object->position;
    }
    if (part->kind == 1) {
        object->unk40 = parent->unk40;
    } else {
        VEC_SUB(&object->unk40, &parent->unk40, &part->unk40);
    }
    if (object->unk98.pad & 1) {
        func_8009E338((MATRIX *)&object->rotation, &object->turn);
    }
    if ((object->nodeFlags & NODE_DELETE) || (part->kind == 0 && (part->nodeFlags & NODE_DELETE))) {
        func_800521F4(object);
        object->nodeFlags |= NODE_DELETE;
        return 0;
    }
    return 1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001E6B8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001F108);

/* Draws an object with its trails. */
void func_8001F84C(Object *object)
{
    s32 i;
    Camera *camera;
    s32 left;
    ObjectTrack *track;

    STACK_TO_SCRATCHPAD();
    func_8001F108(object);
    STACK_FROM_SCRATCHPAD();
    if (!(object->flags & 1) || (object->nodeFlags & (NODE_RELIGHT | NODE_DELETE | 4)) != 4) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & (NODE_VISIBLE | NODE_DELETE))) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        object->spheres = NULL;
        D_800DE70C = object;
        func_8001E6B8(object);
        if (object->spheres != NULL) {
            object->spheres->flags |= 0x40;
        }
        if (object->flags & 4) {
            object->flags &= ~4;
            object->nodeFlags &= ~4;
            func_800350C4(object->unk60, 1);
        }
        object->nodeFlags &= ~NODE_RELIGHT;
    }
    STACK_TO_SCRATCHPAD();
    left = object->trackCount;
    if (left != 0) {
        track = object->tracks;
        do {
            if (track->unk0A != 0 && track->unk09 == 0
                && (s8)func_8001D2BC((Trail *)track, NULL, NULL, 0)) {
                for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
                    D_800DDD58 = camera;
                    func_800942EC((Trail *)track, NULL, NULL);
                }
            }
            track->unk09 = 0;
            track++;
        } while (--left != 0);
    }
    STACK_FROM_SCRATCHPAD();
    g_flags &= ~0x20000;
    SCRATCHPAD->unkA4 = 0;
    SCRATCHPAD->unkAC = 0;
}

/* Makes an object the next one in the scene after another, or the first one. */
#define LINK_AFTER(last, object)                                              \
    do {                                                                      \
        if ((last) == NULL) {                                                 \
            D_800DE8F0 = (object);                                            \
        } else {                                                              \
            (last)->next = (object);                                          \
        }                                                                     \
    } while (0)

/* Moves and draws all objects of the scene, and takes out the ones that are to go. */
void func_8001FA94(void)
{
    Object *last;
    Object *held;
    Object *object;
    Object *next;

    func_8005D1B4(0);
    STACK_TO_SCRATCHPAD();
    last = NULL;
    func_8004CFD8();
    STACK_FROM_SCRATCHPAD();
    object = D_800DE8F0;
    held = NULL;
    if (object != NULL) {
draw:
        next = object->next;
        if ((object->nodeFlags & NODE_DELETE) && !(object->flags & 0x2000)) {
            if (object->unk4C == NULL) {
                LINK_AFTER(last, next);
                if (object->flags & 0x10) {
                    object->flags &= ~0x10;
                } else {
                    func_80051C98(object);
                }
            }
        } else {
            func_8004D55C(object);
            if (object->unk4C != NULL && object->unk4C->unk50 == 0
                && (object->unk4C->flags & 0x2000)) {
                LINK_AFTER(last, next);
                object->next = held;
                held = object;
            } else {
                last = object;
                func_8001F84C(object);
            }
        }
        object = next;
        if (object != NULL) {
            goto draw;
        }
    }
    object = D_800DE988->objects;
    if (object != NULL) {
        D_800DE988->objects = NULL;
        LINK_AFTER(last, object);
        goto draw;
    }
    object = held;
    if (object != NULL) {
        LINK_AFTER(last, object);
        do {
            func_8001F84C(object);
            object = object->next;
        } while (object != NULL);
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001FC9C);
#else
/* What is left: only registers: g_partToView.t and g_eyePosition are in $s3 and $s4, i and faces
 * in $s5 and $s6, and here the other way round, and the load of faceCount for the call comes too
 * early. The global allocator doubles the lifetime of an address held in a register, so these two
 * were probably not plain constants. Tried loops around each step, and pointers in the macros. */
/* Draws the faces of one part. */
void func_8001FC9C(ObjectNode *node)
{
    SVECTOR eye;
    Camera *camera;
    s32 i;
    NodeFaces *faces = (NodeFaces *)&node->unk54;

    if (faces->faceCount == 0) {
        return;
    }
    g_partMatrix = *(MATRIX *)&node->rotation;
    g_flags &= ~1;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        D_800DDD58 = camera;
        if (camera->flags & 2) {
            WORLD_TO_VIEW(&g_viewPosition, (Vec3 *)g_partToView.t);
            gte_ldclmv(&g_partMatrix.m[0][0]);
            gte_rtir();
            eye.vx = (g_eyePosition.x - g_partMatrix.t[0]) >> 8;
            gte_stclmv(&g_partToView.m[0][0]);
            gte_ldclmv(&g_partMatrix.m[0][1]);
            gte_rtir();
            eye.vy = (g_eyePosition.y - g_partMatrix.t[1]) >> 8;
            gte_stclmv(&g_partToView.m[0][1]);
            gte_ldclmv(&g_partMatrix.m[0][2]);
            gte_rtir();
            eye.vz = (g_eyePosition.z - g_partMatrix.t[2]) >> 8;
            gte_stclmv(&g_partToView.m[0][2]);
            TRANSPOSE_MATRIX((RotMatrix *)&g_partMatrix, &g_viewRotation);
            gte_SetRotMatrix(&g_viewRotation);
            gte_ldv0(&eye);
            gte_rtv0();
            gte_stsv(&g_eyeDirection);
            func_80092010(D_800DE70C->vertices,
                          &((ModelFace *)D_800DE70C->faces)[faces->firstFace], faces->faceCount);
        }
    }
}
#endif

/* Brings the texture animation of a part up to date. Returns 0 if it is not to be drawn. */
static __inline__ s8 UpdatePart(ObjectNode *node)
{
    if (!(s8)func_800350F0(node->unk58)) {
        if (!(*(u16 *)&node->unk52 & 8)) {
            node->flags |= NODE_VISIBLE;
            return 0;
        }
        func_800350C4(node->unk58, 0);
        func_800350F0(node->unk58);
    }
    *(u16 *)&node->unk52 &= ~8;
    return 1;
}

/* Moves and draws the parts below another one. */
void func_8002009C(ObjectNode *parent)
{
    ObjectNode *node;
    s32 kind;
    Camera *camera;
    s32 i;

    for (node = parent->child; node != NULL; node = node->next) {
        node->flags &= ~(NODE_RELIGHT | 4);
        kind = node->kind;
        if (D_800DE70C->flags & 4) {
            node->flags |= NODE_RELIGHT;
            if (kind == 7) {
                func_800350C4(node->unk58, 1);
            }
        }
        node->flags |= parent->flags & (NODE_RELIGHT | 4);
        if ((node->flags & (NODE_RELIGHT | 4)) != 4) {
            gte_SetRotMatrix(&parent->rotation);
            ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
            VEC_ADD_TO(&node->position, &parent->position);
            if (!(node->flags & 8)) {
                func_8009E338((MATRIX *)&node->rotation, &node->turn);
                func_8002009C(node);
            }
            if (kind == 5) {
                if ((node->flags & 0x14) == 0x10) {
                    func_8001FC9C(node);
                }
            } else if (kind == 7) {
                if ((node->flags & 0x14) == 0x10) {
                    g_viewPosition = node->position;
                    if (UpdatePart(node)) {
                        for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
                            if (camera->flags & 2) {
                                D_800DDD58 = camera;
                                func_80093278(node);
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Moves and draws an object, with its shadow. */
void func_80020318(Object *object)
{
    s32 inView;
    Camera *camera;
    s32 i;
    s32 color;
    s32 lit;
    CVECTOR unused; /* the original keeps 8 bytes for a local that nothing touches */

    if ((object->flags & 4) || (object->nodeFlags & NODE_RELIGHT)) {
        object->lastPosition = object->position;
    }
    object->flags |= 1;
    inView = func_8001D090(&object->lastPosition, object->unk7A);
    if ((s8)inView) {
        if (!(object->flags & 0x100000)) {
            *(s32 *)&object->red = 0x808080;
        }
        if (object->flags & 0x8000) {
            color = *(s32 *)&object->red & 0xFFFFFF;
        } else if (!(s8)func_800394C8(&object->lastPosition, object->unk7A, -1, -1, NULL)) {
            inView = 0;
            goto hidden;
        } else {
            color = func_80038CA0((CVECTOR *)&object->red);
        }
        lit = (((u32)object->flags >> 17) << 29) | 0x1000000;
        SCRATCHPAD->unkA4 = color | lit;
        func_800350F0(object->unk60);
        object->flags &= ~1;
    }
hidden:
    object->flags &= ~0x80;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        camera->unk02 = 0;
        if (!(s8)inView) {
            camera->unkB8 = 0;
            camera->flags &= ~2;
        }
    }
    if (!(object->flags & 1) || !(object->nodeFlags & 4)) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & NODE_VISIBLE)) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        D_800DE70C = object;
        func_8002009C((ObjectNode *)object);
        if ((object->flags & 4) || (object->nodeFlags & NODE_RELIGHT)) {
            object->flags &= ~4;
            object->nodeFlags &= ~(NODE_RELIGHT | 4);
            func_800350C4(object->unk60, 1);
        }
        if (!(object->nodeFlags & 5)) {
            if (object->unkC8 != NULL && !(object->unkC8->flags & NODE_VISIBLE)) {
                g_viewPosition = object->position;
                object->unkC8->unk60.half[0] = 0;
                object->unkC8->unk60.half[1] = object->heading;
                func_80092FD4(object->unkC8);
            }
        }
    }
    SCRATCHPAD->unkA4 = 0;
}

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
