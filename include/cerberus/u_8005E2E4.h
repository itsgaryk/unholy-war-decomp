#ifndef U_8005E2E4_H
#define U_8005E2E4_H

#include "strategy.h"
#include "u_80040028.h"
#include "u_8001D088.h"

/* A value that steps back and forth between two limits, waiting at each end. */
typedef struct {
    u8 minDelay;
    u8 maxDelay;
    u8 speed;
    u8 min;
    u8 max;
    u8 value;
    s8 step;
    u8 delay;
} PingPong;

s32 func_8005E2E4(void);
void func_8005E9FC(PingPong *p, s32 speed, u32 delays, u32 limits);
s32 func_8005EA70(PingPong *p);
s32 func_80060784(s32 index);
s32 func_800607A8(s32 index, s32 bit);
void func_800607D8(s32 index);
typedef struct {
    s16 width;
    s16 height;
} ScreenSize;

extern SVECTOR D_8011DF84[5]; /* the same as Camera.normals for a view that is 52 lines lower */

s32 func_8003D9F4(MapPos *from, MapPos *to);
s32 func_8007B93C(CellRef *to, PieceInfo *info, s32 a);
s32 func_80078604(CellRef *cell, s32 side);
s32 func_800A8698(CellRef *from, CellRef *to, Mover *mover);
s32 func_8005F31C(Object *object, WarriorData *data);
s32 func_800603A0(Object *object, s32 event, void *arg);
PowerCost *func_8007DE2C(s32 side, TeamUnit *unit);
s32 func_8003CBEC(s32 side, MapPos *pos);
void func_8003F778(MapPos *from, u32 (*cost)(), s32 arg);
void func_800AA370(Mover *mover);
s32 func_800601F0(CellRef *from, CellRef *to, Mover *mover);

/* The pause menu. */
typedef struct {
    s8 player; /* the one who paused the game */
    s8 choice; /* 0 or 1, the upper or the lower word */
    PingPong pulse;
} PauseMenu;

extern PauseMenu D_800E05F4;
extern char D_800DDD40[]; /* "Yes" */
extern char D_800DDD44[]; /* "No" */
extern char D_800DDD48[]; /* "Quit" */
extern char D_800DDD50[]; /* "Paused" */


void func_8005EAF8(SVECTOR *normals, ScreenSize *size, s32 distance);
void func_8005F01C(Camera *camera, s32 screen);
s32 func_8005F054(Camera *camera, s16 angle);
s32 func_8005F124(Camera *camera);
void func_8005F1D0(s32 x, s32 y, s32 width, s32 height);

#endif
