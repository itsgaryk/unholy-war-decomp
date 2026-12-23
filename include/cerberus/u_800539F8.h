#ifndef U_800539F8_H
#define U_800539F8_H

#include "object.h"
#include "u_8001D088.h"
#include "u_8002B57C.h"

extern s32 D_800DE93C;
extern Side D_800E0224[2];

/* State of a fight, straight after the two sides. */
extern s8 D_800E03E4;
extern s8 D_800E03E5[]; /* [0]: the side whose turn it is? -1 for neither */
extern s8 D_800E03E6[];  /* step of func_80057E64, which also names it D_800E03E5[1] */
extern s8 D_800E03E7[2]; /* step of func_80057A3C for each side, 0 when there is nothing to load */
extern RECT D_800C90F4[2]; /* where the picture of a fighter goes in video memory */
extern s8 D_800E03E9[2];
extern s8 D_800E03EB[2];
extern s8 D_800E03ED[2];
extern s8 D_800E03EF[2];
extern u16 D_800C5F94[]; /* by character: the first of its sound files */
extern u8 D_800DDD30;
extern Object *D_800DE948;
extern u8 D_800DE9BD; /* also in u_8005A098.h */
extern u8 *g_actionButtons; /* the input bit of each weapon */

/* Handlers filled in by func_80059338. */
extern void (*D_801246E4)();
extern void (*D_8011B778)();
extern s32 (*D_8011D65C)();
extern s32 (*D_8011B790)();

/* Scratch objects, indexed through g_fileData. */
extern u8 *D_800DE774;
extern u8 *D_800DE778;
extern Side *D_800DE8EC;

/* What is shown of one fighter. */
typedef struct {
    s8 side;
    u8 character;
    u8 flags; /* 1, and more for low health and what lasts for a while */
    u8 unk03;
    s16 health;
    s16 maxHealth;
    s16 energy;
    s16 maxEnergy;
    s32 unk0C; /* copied from Side.unkC0, all bits set if there is no fighter */
    s16 unk10;
} FighterInfo;

void func_80057010(s32 side, FighterInfo *info);

s32 CanReachObject(Object *object, Object *other, s32 arg2);
s32 func_800530AC(Object *object, Object *other, s32 distance);
s32 func_8005337C(Object *object, Object *other, s32 distance, WarriorData *data);
s32 func_80053710(Object *object, Object *other, s32 distance);
void func_80055E88(Object *object);
void func_8005754C(s32 side, s32 character);
s8 func_80057A3C(s32 side, s32 character);
void func_800587BC(s32 side, s32 kind);
s32 func_80057E64(s32 side, s32 second);
void func_800541D4();
void func_800583FC(s32 side, s16 event);
void func_80059338(void);
void func_80059208(void);
s32 func_800582E4(Object **fighters, s32 arg);
void func_80056734(Object *object, WarriorData *data);
s32 func_800550D8(Object *object, WarriorData *data, s8 held);
void func_80055C3C(Object *object, WarriorData *data);
void func_80055D54(Object *object);
void func_800552C4(Object *object, WarriorData *data);
void func_80055474(Object *object, WarriorData *data);
/* The handler of each character, called with an event number. */
extern s32 (*g_characterHandlers[])(Object *object, s32 event, s32 arg);
void func_8003E488(Object *object, s32 event);

void func_800545F8(s32 value);
void func_80054604(s32 amount);
void func_80056108(Object *object, WarriorData *data);
void func_80056C10(Object *object, WarriorData *data);
void func_80056DDC(Object *object, WarriorData *data);
void func_80056FC8(Object *object);
Object *func_800572CC(s32 side);
void func_80057334(void *data, ObjectNode *root, ObjectNode *parent, s32 mode);
void func_800572F0(s32 side, s32 character);
s8 func_8005463C(Object *object);
void func_80054B58(Object *object);
void func_800580D0(s32 side);
s32 func_80058524(void);
s8 func_80058DD8(s32 side, s32 event);
s32 func_80057278(s32 side);
void func_800582C0(Object **slots, s32 index);
void func_8005904C(s32 side);
void func_800591BC(Object *object);

#endif
