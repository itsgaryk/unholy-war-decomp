#include "common.h"
#include "frontend_imports.h"
#include "render.h"
#include "u_80021CC8.h"
#include "u_8001D494.h"
#include "u_8002F7F4.h"
#include "u_8003427C.h"
#include "u_80034748.h"
#include "u_8004D55C.h"
#include "u_8009D838.h"

Object *D_800DE928; /* the lists of what is drawn, */
Object *D_800DE930;
Object *D_800DE9C8; /* and what comes to them after this frame */
Object *D_800DE9CC;

/* Puts an object behind another one or, without one, at the start of a list. The loops that run once
 * in this file were found by matching: they decide the order of the blocks and the registers. */
#define SET_NEXT(list, previous, object)                                      \
    do {                                                                      \
        if (previous == NULL) {                                               \
            list = object;                                                    \
        } else {                                                              \
            previous->next = object;                                          \
        }                                                                     \
    } while (0)

/* Draws the objects of a list and removes the ones to be deleted, and then the same for those that
 * were added meanwhile. */
#define DRAW_LIST(list, added, draw)                                          \
    {                                                                         \
        object = list;                                                        \
        previous = NULL;                                                      \
        do {                                                                  \
            while (object != NULL) {                                          \
            next_##draw:                                                      \
                next = (Object *)object->next;                                \
                if (!(object->nodeFlags & NODE_DELETE)) {                     \
                    previous = object;                                        \
                    draw(object);                                             \
                } else {                                                      \
                    SET_NEXT(list, previous, next);                           \
                    func_80051C98(object);                                    \
                }                                                             \
                object = next;                                                \
            }                                                                 \
        } while (0);                                                          \
        do {                                                                  \
            object = added;                                                   \
            if (object != NULL) {                                             \
                added = NULL;                                                 \
                if (previous == NULL) {                                       \
                    list = object;                                            \
                } else {                                                      \
                    previous->next = object;                                  \
                }                                                             \
                goto next_##draw;                                             \
            }                                                                 \
        } while (0);                                                          \
    }

static __inline__ void ResetCameras(void)
{
    Camera *camera;
    s32 i;

    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        camera->unk02 = 0;
    }
}

/* Draws the scene as each camera sees it. */
void func_80021CC8(void)
{
    SVECTOR eye;
    RotMatrix rotation;
    Camera *camera;
    Object *object;
    Object *previous;
    Object *next;
    s32 i;
    s32 j;

    if (g_flags & 0x40) {
        return;
    }
    func_800992E4();
    func_80034AF0();
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        camera->unk02 = 0;
        camera->flags &= ~6;
        if (!(camera->flags & 1)) {
            camera->flags |= 1;
            func_80030D60(&camera->view);
        }
        do {
            gte_SetRotMatrix(&D_800DE988->rotation);
        } while (0);
        func_8009DE98((RotMatrix *)&camera->toView, -camera->view.unk00, -camera->view.heading,
                      -camera->view.unk04 + 0x800);
        g_eyePosition = camera->view.from;
        ApplyRotMatrixLV((VECTOR *)&g_eyePosition, (VECTOR *)camera->toView.t);
        do {
            camera->toView.t[0] = -camera->toView.t[0];
            camera->toView.t[1] = -camera->toView.t[1];
            camera->toView.t[2] = -camera->toView.t[2];
        } while (0);
        g_worldToView = camera->toView;
        TRANSPOSE_MATRIX((RotMatrix *)&camera->toView, &rotation);
        do {
            gte_SetRotMatrix(&rotation);
        } while (0);
        eye.vx = g_eyePosition.x >> 8;
        eye.vy = g_eyePosition.y >> 8;
        eye.vz = g_eyePosition.z >> 8;
        for (j = 0; j < PLANE_COUNT; j++) {
            gte_ldv0(&camera->unk30[j]);
            gte_rtv0();
            gte_stsv(&camera->planes[j].x);
            camera->planes[j].distance =
                -(eye.vx * camera->planes[j].x + eye.vy * camera->planes[j].y +
                  eye.vz * camera->planes[j].z);
        }
    }
    func_8002130C(D_800DE988, 0, 0);
    STACK_TO_SCRATCHPAD();
    func_8001DBAC();
    STACK_FROM_SCRATCHPAD();
    func_8001FA94();
    STACK_TO_SCRATCHPAD();
    ResetCameras();
    DRAW_LIST(D_800DE928, D_800DE9C8, func_8002100C);
    DRAW_LIST(D_800DE930, D_800DE9CC, func_80020318);
    STACK_FROM_SCRATCHPAD();
    func_8005B874();
    func_800993E4();
}

/* VEC_SUB without the loop. */
#define VEC_SUB_PLAIN(to, a, b)                                               \
    {                                                                         \
        (to)->x = (a)->x - (b)->x;                                            \
        (to)->y = (a)->y - (b)->y;                                            \
        (to)->z = (a)->z - (b)->z;                                            \
    }
#define CROSS_XZ(a, b) (FixedMul((a)->x, (b)->z, 12) - FixedMul((a)->z, (b)->x, 12))
#define SQUARE_XZ(v) (FixedMul((v)->x, (v)->x, 12) + FixedMul((v)->z, (v)->z, 12))
#define LENGTH_XZ(v)                                                          \
    (SQUARE_XZ(v) < 0 ? SquareRoot12((u32)SQUARE_XZ(v) >> 2) << 1 : SquareRoot12(SQUARE_XZ(v)))

/* Moves the end of a path, and notes what it comes past on the way. */
void func_800221E0(PathTracer *tracer, s32 last, Vec3 *move, s32 flags)
{
    Vec3 target;
    Vec3 edge;
    Vec3 left;
    Vec3 right;
    s32 i;
    s32 found;
    s32 sideLeft;
    s32 sideRight;
    s32 length;
    s32 n;

    target = tracer->position;
    if (flags) {
        i = tracer->step;
    } else {
        i = last - 1;
    }
    for (; i < last; i++) {
        found = 0;
        if (D_800DF010[i].kind < 0) {
            found = WAYPOINT_END;
        } else if (D_800DF010[i].unk04 != NULL) {
            if (D_800DF010[i].kind > 0) {
                found = WAYPOINT_SECTOR;
                if (D_800DF010[i].unk04->sector != 0xFF) {
                    found |= WAYPOINT_LAST;
                }
            } else if ((D_800DE988->level->sectors + D_800DF010[i].unk04->sector)->flags & 6) {
                found = WAYPOINT_SECTOR;
            }
        }
        if (found || !flags || ((flags & WAYPOINT_LAST) && i == last - 1)) {
            VEC_SUB_PLAIN(&left, D_800DF010[i].left, &tracer->position);
            sideLeft = CROSS_XZ(move, &left);
            VEC_SUB_PLAIN(&right, D_800DF010[i].right, &tracer->position);
            sideRight = CROSS_XZ(move, &right);
            if (sideLeft == sideRight) {
                VEC_SUB_PLAIN(&right, D_800DF010[i].right, D_800DF010[i].left);
                edge.x = right.z;
                edge.y = 0;
                edge.z = -right.x;
                sideLeft = CROSS_XZ(&left, &edge);
                if (sideLeft <= 0) {
                    target = *D_800DF010[i].left;
                } else {
                    sideRight = CROSS_XZ(&edge, &right);
                    if (sideLeft >= sideRight) {
                        target = *D_800DF010[i].right;
                    } else {
                        target = tracer->position;
                    }
                }
            } else if (sideLeft == 0) {
                target = *D_800DF010[i].left;
            } else if (sideRight == 0) {
                target = *D_800DF010[i].right;
            } else if ((sideLeft ^ sideRight) > 0) {
                if ((sideLeft < 0 && sideRight < sideLeft) ||
                    (sideLeft > 0 && sideLeft < sideRight)) {
                    target = *D_800DF010[i].left;
                } else {
                    target = *D_800DF010[i].right;
                }
            } else {
                VEC_SUB_PLAIN(&edge, D_800DF010[i].right, D_800DF010[i].left);
                sideLeft = FixedMul(sideLeft, 0x40000000 / (sideLeft - sideRight), 18);
                VEC_SCALE(&edge, &edge, sideLeft, 12);
                VEC_ADD(&target, &edge, D_800DF010[i].left);
            }
            if (found && flags) {
                D_800DE9D0[tracer->count].flags = found;
                if (D_800DF010[i].kind == 0) {
                    D_800DE9D0[tracer->count].sector = D_800DF010[i].unk04->sector;
                } else {
                    D_800DE9D0[tracer->count].sector = D_800DF010[i].sector;
                }
                D_800DE9D0[tracer->count++].position = target;
            }
        }
    }
    if (!flags || (flags & WAYPOINT_LAST)) {
        VEC_SUB_PLAIN(&target, &target, &tracer->position);
        move = &target;
    }
    VEC_ADD(&tracer->position, &tracer->position, move);
    length = LENGTH_XZ(move);
    tracer->length += length;
    if (!flags) {
        return;
    }
    if (length == 0) {
        if (!(flags & WAYPOINT_REPEAT)) {
            return;
        }
        if (tracer->count != 0) {
            tracer->count--;
        }
    } else {
        if (D_800DF010[last].kind < 0) {
            flags |= WAYPOINT_END;
        } else if (D_800DF010[last].unk04 != NULL) {
            if (D_800DF010[last].kind > 0) {
                flags |= WAYPOINT_SECTOR;
                if (D_800DF010[last].unk04->sector != 0xFF) {
                    flags |= WAYPOINT_LAST;
                }
            } else if ((D_800DE988->level->sectors + D_800DF010[last].unk04->sector)->flags & 6) {
                flags |= WAYPOINT_SECTOR;
            }
        }
        if ((flags & WAYPOINT_LAST) && tracer->count != 0 &&
            tracer->position.x == D_800DE9D0[tracer->count - 1].position.x &&
            tracer->position.z == D_800DE9D0[tracer->count - 1].position.z &&
            tracer->position.y == D_800DE9D0[tracer->count - 1].position.y) {
            tracer->count--;
            flags |= D_800DE9D0[tracer->count].flags;
        }
    }
    n = tracer->count++;
    D_800DE9D0[n].flags = flags;
    D_800DE9D0[n].position = tracer->position;
    D_800DE9D0[n].sector = D_800DF010[last].sector;
}
