#ifndef U_80034748_H
#define U_80034748_H

#include "object.h"
#include "u_80040028.h"
#include "u_80098128.h"
#include "world.h"

extern u16 D_800DFF7C[]; /* room for a palette */
extern s32 *D_800E017C[10]; /* parts of the sheets with animated textures */

void func_80034758(Texture *texture, ColorCycle *cycles, s32 time);
void func_80034A40(SheetRef *sheet);
void func_80034AA4(SheetRef *sheet);
void func_80034AF0(void);
s8 func_80034B4C(s32 *parts, s32 time);
void func_800350C4(void *model, s32 frame);
s8 func_800350F0(s32 *parts);
Object *func_80035204(Object *source);
s32 func_8003524C(s32 x, s32 y, s32 z);
u32 func_80035368(u32 value);
s32 func_80035C98(Ground *ground, GroundFace *face, SVECTOR *from, SVECTOR *to);
s8 func_80035F58(Ground *ground, GroundFace *face, Vec3 *position);
GroundFace *func_800362A8(Ground *ground, GroundFace *face, s32 *edge);
s32 func_800363F8(Ground *ground, s32 index);

#endif
