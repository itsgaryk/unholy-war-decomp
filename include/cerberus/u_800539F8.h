#ifndef U_800539F8_H
#define U_800539F8_H

#include "object.h"

extern s32 D_800DE93C;
extern Side D_800E0224[2];

/* State of a fight, straight after the two sides. */
extern s8 D_800E03E4;
extern s8 D_800E03E5[]; /* [0]: the side whose turn it is? -1 for neither */
extern s8 D_800E03E7[2];
extern s8 D_800E03E9[2];
extern s8 D_800E03EB[2];
extern s8 D_800E03ED[2];
extern u8 D_800DDD30;

void func_800545F8(s32 value);
void func_80054604(s32 amount);
s32 func_80056108(Object *object, WarriorData *data);
void func_80056C10(Object *object, WarriorData *data);
void func_80056DDC(Object *object, WarriorData *data);
void func_80056FC8(Object *object);
Object *func_800572CC(s32 side);
void func_800572F0(s32 side, s8 character);
void func_80054B58(Object *object);
void func_800580D0(s32 side);
s32 func_80058524(void);
s8 func_80058DD8(s8 side, s32 event);
s32 func_80057278(s32 side);
void func_800582C0(Object **slots, s32 index);
void func_8005904C(s32 side);
void func_800591BC(Object *object);

#endif
