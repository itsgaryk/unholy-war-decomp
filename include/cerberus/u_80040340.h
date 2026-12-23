#ifndef U_80040340_H
#define U_80040340_H

#include "object.h"

/* Pairs an object with another one. Guess: what a projectile or weapon is linked to. */
typedef struct {
    u8 unk00[4];
    u16 key;
    u8 unk06[6];
    Object *other;
    u8 unk10[8];
} ObjectLink;

s32 func_80044278(ObjectLink *link, s32 count, s32 key, Object **other);

/* Where a sound of a warrior or projectile comes from, and how loud it is there. */
void func_8005C384(Vec3 *position, s32 range, s32 *level, s32 *pan);
void func_800442D8(Object *object, Weapon *weapon);
void func_800443A4(Object *object, Weapon *weapon);
s32 func_800407A4(Object *owner, Attack *attack, Object *target);
void func_80040A04(Object *projectile, Object *target);
s32 func_80040A50(Object *projectile, Object *target);
void func_800419E4(Weapon *weapon, s8 level);
void func_800419EC(Weapon *weapon, s16 damage);
void func_80041A0C(Weapon *weapon, s16 cost);
u8 func_80043434(Object *projectile);
s16 func_80043450(Weapon *weapon);
s32 func_8004345C(Weapon *weapon);
s32 func_8004349C(Object *projectile, s32 *kind);
s32 func_800434E8(Object *projectile);
s32 func_80043504(Object *projectile);
u8 func_80043518(Object *projectile);
s32 func_800436B0(Weapon *weapon);
s32 func_800436DC(Weapon *weapon);
s32 func_8004370C(Weapon *weapon);
s32 func_80043764(Weapon *weapon);
s32 func_80043788(Object *projectile);
s32 func_800437C4(Object *projectile);
s32 func_800437FC(Object *projectile);
s32 func_80043834(Object *projectile);

s32 func_80043548(Weapon *weapon);
Object *func_800430F4(s32 side, s32 kind);

#endif
