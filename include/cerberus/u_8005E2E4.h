#ifndef U_8005E2E4_H
#define U_8005E2E4_H

#include "strategy.h"

/* A value that steps back and forth between two limits, waiting at each end. */
typedef struct {
    u8 minDelay;
    u8 maxDelay;
    s8 speed;
    u8 min;
    u8 max;
    u8 value;
    s8 step;
    u8 delay;
} PingPong;

/* Guess: something drawn on a menu screen. */
typedef struct {
    u8 unk00[4];
    u8 red;
    u8 green;
    u8 blue;
    u8 unk07[5];
    s32 value;
    u8 unk10[0x1C];
    s16 width;
    u8 unk2E[2];
    u8 unk30[4];
} Widget;

void func_8005E9FC(PingPong *p, s32 speed, u32 delays, u32 limits);
s32 func_8005EA70(PingPong *p);
s32 func_80060784(s32 index);
s32 func_800607A8(s32 index, s32 bit);
void func_800607D8(s32 index);
void func_8005EAF8(void *out, s16 *width, s32 value);
/* The size the 3D view is set to, with the data func_8005EAF8 works out from it. */
typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    u8 unk08[1]; /* size not known */
} ViewSetup;

extern ViewSetup D_8012478C;
extern s32 D_80124770;
extern u8 D_8011DF84[];

s32 func_8003D9F4(void *paths, CellRef *to);
s32 func_8007B93C(CellRef *to, PieceInfo *info, s32 a);
s32 func_80078604(CellRef *cell, s32 side);
s32 func_800A8698(CellRef *from, CellRef *to, Mover *mover);
s32 func_800601F0(CellRef *from, CellRef *to, Mover *mover);

void func_8005F01C(Widget *w, s32 value);
s32 func_8005F054(Widget *w, s16 step);
s32 func_8005F124(Widget *w);

#endif
