#ifndef U_8002F7F4_H
#define U_8002F7F4_H

#include "scratch.h"
#include "object.h"

void func_8002D78C(s32 time, KeyTrack *track, Vec3 *value);

extern s16 D_800DFE58;

void func_80031210(s16 value);
s32 func_800311E8(void);
s8 func_8002F7F4(KeyTrack *track, u8 *arg1, s32 step, s32 scale);

/* A view that circles a target. */
typedef struct {
    s16 pitch;
    s16 yaw;
    u8 unk04[8];
    Vec3 eye;
    Vec3 target;
} Orbit;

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
void func_80030C04(Orbit *orbit, s32 distance, s32 flat, s32 rise);
s32 func_80030D60(Orbit *orbit);

#endif
