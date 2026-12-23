#ifndef U_8004D55C_H
#define U_8004D55C_H

#include "object.h"
#include "u_8005A098.h"

/* Not declared by any other header yet. */
void func_800350C4(void *model, s32 frame);
void func_80051614(Object *object);
void func_800521FC(Object *object, s32 frames, s32 fadeIn);
Object *func_800518CC(Object *model);
s8 func_8004DF28(Contact *contacts, Object *object, s32 arg2, u32 arg3);
s32 func_8004E0F0(Object *object, Object *other);
s32 func_8004E540(Object *object, SoundEmitter *emitter, s32 time);
void func_80051CE0(ObjectNode *parent, Object *object);
void func_8004F45C(Object *object, MoverData *data, Vec3 *step);
Object *func_80051EFC(Object *object, Object *to, Object *part, s32 arg3);
void func_800490B0(Object *object, s32 when, Vec3 *push, Vec3 *place);

/* In u_8005A098. */
void func_8005A74C(SoundEmitter *emitter, s32 time);
s32 func_800522EC(Object *object, u16 time);
void func_80051C98(Object *object);
void func_800521F4(Object *object);
void func_80051598(Object *object);
void func_800515DC(Object *object);

s32 func_8003524C(s32 x, s32 y, s32 z);
s32 func_8004F378(Object *from, Object *to, Vec3 *delta);

void func_800516C0(Object *object);
void func_800517D4(ObjectNode *node, u8 *block, u8 *old);

#endif
