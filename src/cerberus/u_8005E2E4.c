#include "common.h"
#include "fixed.h"
#include "gte.h"
#include "frontend_imports.h"
#include "u_8009D838.h"
#include "u_8005E2E4.h"
#include "u_80078CD4.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005E2E4);

void func_8005E9FC(PingPong *p, s32 speed, u32 delays, u32 limits)
{
    p->min = limits;
    p->max = limits >> 16;
    p->minDelay = delays;
    p->delay = 0;
    p->speed = speed;
    p->maxDelay = delays >> 16;
    p->value = p->min;
    p->step = (p->max - p->min + speed - 1) / speed;
}

s32 func_8005EA70(PingPong *p)
{
    s32 next;

    if (p->delay != 0) {
        p->delay--;
        return p->value;
    }
    next = p->value + p->step;
    if (next >= p->max) {
        next = p->max;
        p->delay = p->maxDelay;
        p->step = -p->step;
    } else if (next <= p->min) {
        next = p->min;
        p->delay = p->minDelay;
        p->step = -p->step;
    }
    return p->value = next;
}

/* Makes a vector one unit (0x1000) long. */
#define NORMALIZE(v)                                                    \
    do {                                                                \
        SVECTOR *normal;                                                \
                                                                        \
        func_8009D838((v)->x, (v)->y, (v)->z);                          \
        normal = &g_scratch.normal;                                     \
        do {                                                            \
            (v)->x = normal->vx;                                        \
            (v)->y = normal->vy;                                        \
            (v)->z = normal->vz;                                        \
        } while (0);                                                    \
    } while (0)

/* The direction at right angles to a plane through three points. */
#define GET_NORMAL(to, a, b, c)                                         \
    do {                                                                \
        s32 x1 = (b)->x - (a)->x;                                       \
        s32 y1 = (b)->y - (a)->y;                                       \
        s32 z1 = (b)->z - (a)->z;                                       \
        s32 x2 = (c)->x - (b)->x;                                       \
        s32 y2 = (c)->y - (b)->y;                                       \
        s32 z2 = (c)->z - (b)->z;                                       \
                                                                        \
        cross.x = FixedMul(y1, z2, 12) - FixedMul(y2, z1, 12);          \
        cross.y = FixedMul(z1, x2, 12) - FixedMul(z2, x1, 12);          \
        cross.z = FixedMul(x1, y2, 12) - FixedMul(x2, y1, 12);          \
        NORMALIZE(&cross);                                              \
        (to)->vx = cross.x;                                             \
        (to)->vy = cross.y;                                             \
        (to)->vz = cross.z;                                             \
    } while (0)

#define SET_CORNER(corner, x_, y_)                                      \
    do {                                                                \
        (corner)->x = (x_);                                             \
        (corner)->y = (y_);                                             \
    } while (0)

/* Works out which way the five planes face that enclose what a view of this size shows. */
void func_8005EAF8(SVECTOR *normals, ScreenSize *size, s32 distance)
{
    Vec3 p[3]; /* the eye and two corners */
    Vec3 cross; /* the normal, for GET_NORMAL */
    s32 x;
    s32 y;

    normals[0].vx = 0;
    normals[0].vy = 0;
    normals[0].vz = 0x1000;
    p[0].x = p[0].y = p[0].z = 0;
    p[1].z = p[2].z = distance >> 5;
    x = (size->width >> 1) << 7;
    y = (size->height >> 1) << 7;
    p[1].x = -x;
    p[1].y = y;
    p[2].x = -x;
    p[2].y = -y;
    GET_NORMAL(&normals[1], &p[0], &p[1], &p[2]);
    SET_CORNER(&p[1], x, -y);
    GET_NORMAL(&normals[2], &p[0], &p[2], &p[1]);
    SET_CORNER(&p[2], x, y);
    GET_NORMAL(&normals[3], &p[0], &p[1], &p[2]);
    SET_CORNER(&p[1], -x, y);
    GET_NORMAL(&normals[4], &p[0], &p[2], &p[1]);
    do {
        gte_SetGeomScreen(distance >> 12);
    } while (0);
}

__inline__ void func_8005F01C(Camera *camera, s32 screen)
{
    if (camera->view.screen != screen) {
        camera->view.screen = screen;
        func_8005EAF8(camera->normals, (ScreenSize *)&camera->width, screen);
    }
}

s32 func_8005F054(Camera *camera, s16 angle)
{
    s16 half = angle >> 1;
    s32 scale;
    s32 width;

    if (half == 0) {
        return 0;
    }
    scale = 0x40000000 / (func_8005BC24(half) >> 2);
    width = FixedMul(func_8005BC24(0x400 - half) >> 2, (s16)camera->width << 11, 12);
    return FixedMul(width, scale, 18);
}

__inline__ s32 func_8005F124(Camera *camera)
{
    s32 scale;
    s32 width;

    scale = 0x40000000 / (func_8005BC24(0x187) >> 2);
    width = FixedMul(func_8005BC24(0x279) >> 2, (s16)camera->width << 11, 12);
    return FixedMul(width, scale, 18);
}

/* Sets the part of the screen that the camera covers, and what follows from it. */
void func_8005F1D0(s32 x, s32 y, s32 width, s32 height)
{
    ScreenSize size;

    D_80124764[0].x = x;
    D_80124764[0].y = y;
    D_80124764[0].width = width;
    D_80124764[0].height = height;
    func_8005F01C(D_80124764, func_8005F124(D_80124764));
    size.width = width;
    size.height = height - 52;
    func_8005EAF8(D_8011DF84, &size, D_80124764[0].view.screen);
    gte_SetGeomScreen(D_80124764[0].view.screen >> 12);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F31C);

/* Guess: what it costs a piece to go from one cell to another, or 0 if it cannot. */
s32 func_800601F0(CellRef *from, CellRef *to, Mover *mover)
{
    u32 steps;
    s32 cost;
    s32 count;

    if (to == NULL || to == from) {
        return 0;
    }
    steps = func_8003D9F4(mover->from, to);
    if (steps <= mover->leader->distance) {
        cost = 1;
        if (func_8007B93C(to, mover->info, -1) >= 0) {
            if (steps != mover->leader->distance) {
                goto done;
            }
            if (mover->info->terrain[MAP_CELL(to)->terrain].effect == 7) {
                return 0x32000;
            }
            count = func_80078604(to, -1);
            if (count != 0) {
                cost = (mover->info->power << 12) * ((count + 1) >> 1) + 1;
            }
            cost += 0x1000;
        }
        if (steps == mover->leader->distance) {
            cost += mover->info->power << 12;
        }
done:
        return cost;
    }
    return func_800A8698(from, to, mover);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_800603A0);

s32 func_80060784(s32 index)
{
    return D_800E06FC[index].flags == 0;
}

s32 func_800607A8(s32 index, s32 bit)
{
    return ((D_800E06FC[index].flags >> bit) ^ 1) & 1;
}

void func_800607D8(s32 index)
{
    s32 current = D_800E06FC[index].current;
    u16 flags = D_800E06FC[index].flags;

    D_800E06FC[index].flags = flags & ~(1 << current);
}
