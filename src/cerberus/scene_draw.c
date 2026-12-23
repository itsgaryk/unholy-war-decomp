#include "common.h"
#include "frontend_imports.h"
#include "render.h"
#include "scene_draw.h"
#include "object_draw.h"
#include "u_8002F7F4.h"
#include "scene.h"
#include "u_80034748.h"
#include "u_8004D55C.h"
#include "u_8009D838.h"

Object *g_unshadowedObjects; /* the lists of what is drawn, */
Object *g_shadowedObjects;
Object *g_unshadowedObjectsTail; /* and what comes to them after this frame */
Object *g_shadowedObjectsTail;

/* Puts an object behind another one or, without one, at the start of a list. The loops that run
 * once in this file were found by matching: they decide the order of the blocks and the
 * registers. */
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

    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
        camera->unk02 = 0;
    }
}

/* Draws the scene as each camera sees it. */
void DrawScene(void)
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
    BeginFrame();
    AnimateSheets();
    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
        camera->unk02 = 0;
        camera->flags &= ~6;
        if (!(camera->flags & 1)) {
            camera->flags |= 1;
            func_80030D60(&camera->view);
        }
        /* The three loops that run once are needed to match: macros of the original. */
        do {
            gte_SetRotMatrix(&g_world->rotation);
        } while (0);
        TurnLoadedMatrixXYZ((RotMatrix *)&camera->toView, -camera->view.unk00,
                            -camera->view.heading, -camera->view.unk04 + 0x800);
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
            gte_ldv0(&camera->normals[j]);
            gte_rtv0();
            gte_stsv(&camera->planes[j].x);
            camera->planes[j].distance =
                -(eye.vx * camera->planes[j].x + eye.vy * camera->planes[j].y +
                  eye.vz * camera->planes[j].z);
        }
    }
    DrawAttachments((ObjectNode *)g_world, NULL, 0);
    STACK_TO_SCRATCHPAD();
    DrawProps();
    STACK_FROM_SCRATCHPAD();
    UpdateObjects();
    STACK_TO_SCRATCHPAD();
    ResetCameras();
    DRAW_LIST(g_unshadowedObjects, g_unshadowedObjectsTail, DrawObjectIfInView);
    DRAW_LIST(g_shadowedObjects, g_shadowedObjectsTail, DrawShadowedObject);
    STACK_FROM_SCRATCHPAD();
    func_8005B874();
    EndFrame();
}

/* Moves the end of a path, and notes what it comes past on the way. */
void AdvancePathTracer(PathTracer *tracer, s32 last, Vec3 *move, s32 flags)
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
        if (g_pathEdges[i].kind < 0) {
            found = STEP_END;
        } else if (g_pathEdges[i].passage != NULL) {
            if (g_pathEdges[i].kind > 0) {
                found = STEP_SECTOR;
                if (g_pathEdges[i].passage->sectors[0] != 0xFF) {
                    found |= STEP_LAST;
                }
            } else if ((g_world->level->sectors + g_pathEdges[i].passage->sectors[0])->flags & 6) {
                found = STEP_SECTOR;
            }
        }
        if (found || !flags || ((flags & STEP_LAST) && i == last - 1)) {
            VEC_SUB_PLAIN(&left, g_pathEdges[i].left, &tracer->position);
            sideLeft = CROSS_XZ(move, &left);
            VEC_SUB_PLAIN(&right, g_pathEdges[i].right, &tracer->position);
            sideRight = CROSS_XZ(move, &right);
            if (sideLeft == sideRight) {
                VEC_SUB_PLAIN(&right, g_pathEdges[i].right, g_pathEdges[i].left);
                edge.x = right.z;
                edge.y = 0;
                edge.z = -right.x;
                sideLeft = CROSS_XZ(&left, &edge);
                if (sideLeft <= 0) {
                    target = *g_pathEdges[i].left;
                } else {
                    sideRight = CROSS_XZ(&edge, &right);
                    if (sideLeft >= sideRight) {
                        target = *g_pathEdges[i].right;
                    } else {
                        target = tracer->position;
                    }
                }
            } else if (sideLeft == 0) {
                target = *g_pathEdges[i].left;
            } else if (sideRight == 0) {
                target = *g_pathEdges[i].right;
            } else if ((sideLeft ^ sideRight) > 0) {
                if ((sideLeft < 0 && sideRight < sideLeft) ||
                    (sideLeft > 0 && sideLeft < sideRight)) {
                    target = *g_pathEdges[i].left;
                } else {
                    target = *g_pathEdges[i].right;
                }
            } else {
                VEC_SUB_PLAIN(&edge, g_pathEdges[i].right, g_pathEdges[i].left);
                sideLeft = FixedMul(sideLeft, 0x40000000 / (sideLeft - sideRight), 18);
                VEC_SCALE(&edge, &edge, sideLeft, 12);
                VEC_ADD(&target, &edge, g_pathEdges[i].left);
            }
            if (found && flags) {
                g_foundPath[tracer->count].flags = found;
                if (g_pathEdges[i].kind == 0) {
                    g_foundPath[tracer->count].sector = g_pathEdges[i].passage->sectors[0];
                } else {
                    g_foundPath[tracer->count].sector = g_pathEdges[i].sector;
                }
                g_foundPath[tracer->count++].position = target;
            }
        }
    }
    if (!flags || (flags & STEP_LAST)) {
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
        if (!(flags & STEP_REPEAT)) {
            return;
        }
        if (tracer->count != 0) {
            tracer->count--;
        }
    } else {
        if (g_pathEdges[last].kind < 0) {
            flags |= STEP_END;
        } else if (g_pathEdges[last].passage != NULL) {
            if (g_pathEdges[last].kind > 0) {
                flags |= STEP_SECTOR;
                if (g_pathEdges[last].passage->sectors[0] != 0xFF) {
                    flags |= STEP_LAST;
                }
            } else if ((g_world->level->sectors + g_pathEdges[last].passage->sectors[0])->flags &
                       6) {
                flags |= STEP_SECTOR;
            }
        }
        if ((flags & STEP_LAST) && tracer->count != 0 &&
            tracer->position.x == g_foundPath[tracer->count - 1].position.x &&
            tracer->position.z == g_foundPath[tracer->count - 1].position.z &&
            tracer->position.y == g_foundPath[tracer->count - 1].position.y) {
            tracer->count--;
            flags |= g_foundPath[tracer->count].flags;
        }
    }
    n = tracer->count++;
    g_foundPath[n].flags = flags;
    g_foundPath[n].position = tracer->position;
    g_foundPath[n].sector = g_pathEdges[last].sector;
}
