#ifndef U_8004D55C_H
#define U_8004D55C_H

#include "object.h"
#include "u_8005A098.h"

/* A part that moves the objects on it or near it. It starts like an ObjectNode, and has its
 * sizes at the same place as a SoundEmitter. */
typedef struct {
    u8 unk00[0x20];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x10];
    u8 kind;
    u8 flags;
    u8 unk52;
    u8 unk53;
    s16 sizes[3]; /* 5 bits below the unit of positions */
    s16 unk5A;
    s32 strength;
    s32 limit; /* the greatest speed it gives; for the parts of func_8004ECD0 PUSH_ flags */
    u32 damage; /* the low half: how much it hurts. The high half: frames until it does again */
} PushPart;

/* PushPart.limit in func_8004ECD0. With neither, it pushes along its own y axis. */
#define PUSH_FADES 0x02 /* away from its middle, less with the distance */

/* Not declared by any other header yet. */
void StartModelAnimation(void *model, s32 frame);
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
void TriggerEmitter(SoundEmitter *emitter, s32 time);
s32 func_800522EC(Object *object, u16 time);
void func_80051C98(Object *object);
void func_800521F4(Object *object);
void func_80051598(Object *object);
void func_800515DC(Object *object);

s32 EstimateLength(s32 x, s32 y, s32 z);
s32 func_8004F378(Object *from, Object *to, Vec3 *delta);

void func_800516C0(Object *object);
void func_800517D4(ObjectNode *node, u8 *block, u8 *old);

#endif
