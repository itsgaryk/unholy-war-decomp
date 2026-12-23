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
extern u8 D_800DE9BD; /* also in u_8005A098.h */
extern u8 *D_800DE6BC; /* the input bit of each weapon */

/* Handlers filled in by func_80059338. */
extern void (*D_801246E4)();
extern void (*D_8011B778)();
extern void (*D_8011D65C)();
extern void (*D_8011B790)();

/* Scratch objects, indexed through D_800DE944. */
extern u8 *D_800DE774;
extern u8 *D_800DE778;
extern u8 *D_800DE8EC;

void func_800530AC();
void func_80053710();
void func_800541D4();
void func_80055E88();
void func_800583FC(s32 side, s16 event);
void func_80059338(void);
void func_80059208(void);
s32 func_800582E4(Object **fighters, s32 arg);
void func_80055C3C(Object *object, WarriorData *data);
void func_80055D54(Object *object);
void func_800552C4(Object *object, WarriorData *data);
void func_80055474(Object *object, WarriorData *data);
void func_8003A538(s32 side, s16 *health);
/* The handler of each character, called with an event number. */
extern s32 (*D_800C9170[])(Object *object, s32 event, s32 arg);
void func_8003E488(Object *object, s32 event);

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
