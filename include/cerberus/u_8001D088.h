#ifndef U_8001D088_H
#define U_8001D088_H

#include "fixed.h"
#include "sdk.h"
#include "strategy.h"
#include "types.h"

/* A side of the space that a camera sees. The normal points inwards. */
typedef struct {
    s32 distance;
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} Plane;

/* From where to where the map is looked at (func_80031220). */
typedef struct {
    s16 unk00;
    s16 heading;
    s16 unk04; /* taken off the heading where the pad is read (ButtonsToDirection) */
    s16 unk06;
    s32 screen; /* the distance for gte_SetGeomScreen */
    Vec3 from;  /* x alone is the distance, in a view that moves to another place */
    Vec3 to;
} View;

/* The parts that a view is taken from while g_flags has 0x10 (func_80033848). */
typedef struct {
    ObjectNode *from;
    ObjectNode *to;
} ShownView;

/* Camera.planes. The names are a guess. */
enum { PLANE_FRONT, PLANE_LEFT, PLANE_TOP, PLANE_RIGHT, PLANE_BOTTOM, PLANE_COUNT };

/* How far a point is in front of a plane. */
#define PLANE_SIDE(plane, point)                                                    \
    ((point).vx * (plane).x + (point).vy * (plane).y + (point).vz * (plane).z +     \
     (plane).distance)

typedef struct {
    u8 flags; /* 1: normals is set, 2: the thing tested last is in view */
    u8 unk01;
    s16 unk02;
    View view;
    u16 x; /* what it covers of the screen */
    s16 y;
    u16 width;
    s16 height;
    SVECTOR normals[PLANE_COUNT]; /* of the planes in view space, in the same order */
    Plane planes[PLANE_COUNT];
    MATRIX toView; /* from the world */
    u32 range; /* how far it sees from the front plane */
    s32 unkB8;
    u8 unkBC[0x10];
    void (*unkCC)(void *window); /* called each frame by DrawGameFrame, */
    void (*unkD0)(void *window); /* this one first */
} Camera;

/* How a face is painted. The words go into the drawing packets as they are. */
typedef struct {
    u32 flags;
    u32 color;
    union {
        u32 uv[4]; /* around the face: the last two change places in a packet */
        struct {   /* for a texture that moves or that is laid out by the vertices */
            u8 left;
            u8 top;
            u8 right;
            u8 bottom;
            u32 page;
            u8 scrollX;
            u8 scrollY;
        } area;
    } u;
} Material;

/* One face of a model. */
typedef struct {
    Material *material;
    u16 vertices[4];
    s32 distance; /* of its plane from the origin. Bit 0: seen from both sides */
    SVECTOR normal; /* pad moves the face towards the back */
} ModelFace;

/* One step of a trail: where the thing was, and two points of it. */
typedef struct {
    MATRIX matrix;
    SVECTOR start; /* pad is 1 while the step is shown */
    SVECTOR end;
} TrailStep;

typedef struct {
    s32 shadeStep; /* how much lighter each step is than the one before */
    s32 scaleStep; /* and how much wider. 0x1000 is 1.0 */
    u8 length; /* number of steps */
    u8 unk09;
    u8 left; /* steps that are still shown after the thing stopped */
    u8 flags;
    Material *material;
    s32 *parts; /* the texture animation (AnimateTexture) */
    s16 next; /* negative for a trail that starts */
    s16 current;
    TrailStep *steps;
} Trail;

typedef struct {
    SVECTOR position;
    SVECTOR normal;
} ModelVertex;

extern Camera g_cameras[1];
extern ShownView g_shownView;
extern Camera *g_drawCamera; /* the one that is drawn for */

s32 IsInView(Vec3 *position, s32 reach);
s32 UpdateTrail(Trail *trail, ModelVertex *vertices, ModelFace *face, s8 active);

#endif
