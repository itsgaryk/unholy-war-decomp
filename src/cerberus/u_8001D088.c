#include "common.h"
#include "render.h"
#include "u_8001D088.h"

void __main(void)
{
}

#define PLANE_SIDE(plane, point)                                                    \
    ((point).vx * (plane).x + (point).vy * (plane).y + (point).vz * (plane).z +     \
     (plane).distance)

/* Marks the cameras that see something at the position, and returns whether one does. The reach is
 * how far it extends from there, or negative for something that is always in view. */
s32 func_8001D090(Vec3 *position, s32 reach)
{
    SVECTOR point;
    Camera *camera;
    s32 visible;
    s32 i;

    if (reach < 0) {
        for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
            camera->unkB8 = 0;
            camera->flags |= 2;
        }
        return 1;
    }
    point.vx = position->x >> 8;
    point.vy = position->y >> 8;
    point.vz = position->z >> 8;
    reach = -(reach << 9);
    visible = 0;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        camera->unkB8 = 0;
        if ((u32)((PLANE_SIDE(camera->planes[PLANE_FRONT], point) - reach) >> 4) < camera->range &&
            reach < PLANE_SIDE(camera->planes[PLANE_LEFT], point) &&
            reach < PLANE_SIDE(camera->planes[PLANE_RIGHT], point) &&
            reach < PLANE_SIDE(camera->planes[PLANE_TOP], point) &&
            reach < PLANE_SIDE(camera->planes[PLANE_BOTTOM], point)) {
            visible = 1;
            camera->flags |= 2;
        } else {
            camera->flags &= ~2;
        }
    }
    return visible;
}

/* Moves a trail on by a step, taken from the matrix in the scratchpad while active. Returns 0 when
 * the last step has gone. */
s32 func_8001D2BC(Trail *trail, ModelVertex *vertices, ModelFace *face, s8 active)
{
    trail->unk09 = 1;
    trail->current = trail->next;
    if (trail->current < 0) {
        trail->current += trail->length;
    }
    if (!(trail->flags & 2)) {
        if (!active) {
            trail->steps[trail->current].start.pad = 0;
            if (--trail->left == 0) {
                trail->next = -trail->length;
                return 0;
            }
        } else {
            trail->left = trail->length;
            trail->steps[trail->current].matrix = g_partMatrix;
            trail->steps[trail->current].start = vertices[face->vertices[0]].position;
            trail->steps[trail->current].start.pad = 1;
            trail->steps[trail->current].end = vertices[face->vertices[3]].position;
        }
    }
    if (++trail->next == trail->length) {
        trail->next = 0;
    }
    return 1;
}
