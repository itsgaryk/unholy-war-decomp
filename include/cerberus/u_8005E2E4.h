#ifndef U_8005E2E4_H
#define U_8005E2E4_H

#include "types.h"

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

/* Guess: one record per player or slot. */
typedef struct {
    u16 flags; /* one bit for each entry of characters[] that may be picked */
    s16 unk02;
    u8 unk04[2];
    s8 current;
    s8 unk07;
    u8 unk08[2];
    s8 count;
    s8 characters[0x11];
    s32 *values; /* points at valueStore when a custom list is given */
    s32 valueStore[0x10];
} SelectState;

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

extern SelectState D_800E06FC[];

void func_8005E9FC(PingPong *p, s32 speed, u32 delays, u32 limits);
s32 func_8005EA70(PingPong *p);
s32 func_80060784(s32 index);
s32 func_800607A8(s32 index, s32 bit);
void func_800607D8(s32 index);
void func_8005EAF8(void *out, s16 *width, s32 value);
void func_8005F01C(Widget *w, s32 value);
s32 func_8005F054(Widget *w, s16 step);
s32 func_8005F124(Widget *w);

#endif
