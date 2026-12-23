#ifndef U_8002F7F4_H
#define U_8002F7F4_H

#include "scratch.h"
#include "object.h"
#include "u_8001D088.h"
#include "u_8002B57C.h"

/* A part of kind 3. It starts like an ObjectNode. */
typedef struct {
    u8 unk00[0x54];
    s16 x;
    s16 y;
    s16 z;
    s16 length;
} VectorNode;

/* A part of kind 1. It starts like an ObjectNode. */
typedef struct {
    u8 unk00[0x93];
    s8 shapeTrack; /* -1 for none */
    MeshPart part;
} MeshNode;

void func_8002D78C(s32 time, KeyTrack *track, Vec3 *value);
void func_8002E79C(s32 time, KeyTrack *track, s16 *value);
void func_80031220(View *view, s32 time);

extern s16 D_800DFE58[]; /* frames that a move takes. The match needs an array */

void func_80031210(s16 value);
s32 func_800311E8(void);
void func_8002E170(s32 time, KeyTrack *track, Quaternion *turn);
void func_8002ECE0(s32 time, KeyTrack *track, Mesh *mesh, MeshPart *part);
void func_8002FBD4(ObjectChannel *channel, Object *target, s32 always);
void func_800303A8(Object *object, ObjectNode *parent, ObjectNode *node);
s8 func_8002F7F4(KeyTrack *track, Vec3 *place, s32 step, s32 distance);

/* The view on its way from one place to another. */
typedef struct {
    s32 done; /* 0x1000: there */
    s32 step; /* added to done each frame */
    View start;
    View change;
} ViewMove;

extern ViewMove D_800DFE5C;

/* How the player looks at the map: each value moves towards one of a few steps. */
typedef struct {
    s16 distanceStep;
    s32 distance;
    s16 pitchStep; /* index into D_800C5DA4 */
    s16 pitch;
    s16 heightStep;
    s16 height;
} MapView;

/* How far off and how high a view wants to be, by the steps that its player chose. */
static __inline__ s32 DistanceGoal(MapView *view)
{
    if (g_flags & 2) {
        return view->distanceStep * (20 << 12) + (40 << 12);
    }
    return view->distanceStep * (20 << 12) + (20 << 12);
}

static __inline__ s32 HeightGoal(MapView *view)
{
    if (view->heightStep != 2) {
        return view->heightStep == 1 ? 0x200 : 0x155;
    }
    return 0x400;
}

extern s16 D_800C5DA4[6];

void func_80030EF0(s32 side, MapView *view);
void func_80030C04(View *view, s32 distance, s32 flat, s32 rise);
s32 func_80030D60(View *view);

void func_80032844(s16 value);
void func_80032858(Object **fighters, View *view, s8 start);

extern s16 D_800C5DB0[]; /* how far a shake moves the camera, by D_800DE724 */

#endif
