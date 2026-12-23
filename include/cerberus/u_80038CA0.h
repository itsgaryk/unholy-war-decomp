#ifndef U_80038CA0_H
#define U_80038CA0_H

#include "fixed.h"
#include "strategy.h"
#include "u_8006082C.h"
#include "u_800A8698.h"
#include "world.h"

/* The health of a piece, for the time of a fight. */
typedef struct {
    s16 health;
    s16 maxHealth;
    s16 unk04;
    s16 unk06;
} FightHealth;

extern Light *g_activeLights[]; /* in the scratchpad, ended by NULL */
extern RotMatrix g_lightDirections; /* a row for each of them */
extern RotMatrix g_viewRotation;
extern Vec3 g_viewPosition;
extern RotMatrix g_lightColors; /* a column for each of them */
extern Vec3 D_800E01B8;
extern CVECTOR D_800DDCF0; /* the usual colour of the ambient light */
extern s32 D_800DDCE0;
extern s32 D_800DDCE4;

s32 func_80038CA0(CVECTOR *color);
void func_80038E54(void);
void func_80038EB0(s32 x, s32 y);
void func_80038F14(void);
void func_80038EFC(s32 *a, s32 *b);
void func_80039794(void);
s32 func_80039D50(SVECTOR *position, s32 level);
s32 func_80039ACC(s32 count);
void func_80039448(Object *object, Light *light);
s32 func_800394C8(Vec3 *position, s32 a, s32 brightness, s32 ambient, CVECTOR *color);
void func_8003A218(Light *light, Vec3 *color);
GroundFace *func_8003A264(Ground *ground, s32 index, GroundFace **faces);
void func_8003A394(s32 side, s32 entry, FightHealth *health);
s8 func_8003A414(s32 side, FightHealth *health);
void func_8003A538(s32 side, FightHealth *health);

#endif
