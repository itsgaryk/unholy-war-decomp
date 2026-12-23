#ifndef U_8004D55C_H
#define U_8004D55C_H

#include "object.h"

/* Not declared by any other header yet. */
void func_800350C4(void *model, s32 frame);
void func_80051614(Object *object);
void func_800521FC(Object *object, s32 frames, s32 fadeIn);
Object *func_800518CC(Object *model);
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
