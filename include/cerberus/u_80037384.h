#ifndef U_80037384_H
#define U_80037384_H

#include "types.h"

/* Guess: a lookup table from an id to a string or resource. */
typedef struct {
    s32 value;
    s16 key;
    u8 unk06[6];
} KeyValue;

extern KeyValue D_800C5E14[];
extern s32 D_800DE994;
extern s32 D_800DE998;
extern s32 D_800DE9A8;

void func_80037384(s32 xy, s32 a, s32 b, s32 c);
void func_800374C0(s32 xy, s32 a, s32 b, s32 c);
void func_80037600(s32 a, s32 value);
void func_80037624(void);
void func_80037644(s32 a, s32 b);
void func_80037710(s32 colour);
s32 func_80038504(s32 key);

#endif
