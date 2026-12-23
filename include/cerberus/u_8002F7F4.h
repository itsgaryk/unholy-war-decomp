#ifndef U_8002F7F4_H
#define U_8002F7F4_H

#include "scratch.h"
#include "object.h"
#include "u_8001D088.h"

void func_8002D78C(s32 time, KeyTrack *track, Vec3 *value);
void func_8002E79C(s32 time, KeyTrack *track, s16 *value);
s32 func_80031220(View *view, s32 time);

extern s16 D_800DFE58;

void func_80031210(s16 value);
s32 func_800311E8(void);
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

extern s16 D_800C5DA4[6];

void func_80030EF0(s32 side, MapView *view);
void func_80030C04(View *view, s32 distance, s32 flat, s32 rise);
s32 func_80030D60(View *view);

#endif
