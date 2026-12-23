#ifndef U_80040340_H
#define U_80040340_H

#include "object.h"
#include "u_8005C068.h"
#include "u_8005CCB0.h"

/* A flat picture. The words are those of a drawing packet: a corner in its texture (v << 8 | u),
 * with the palette or the texture page above it. */
typedef struct {
    s32 flags; /* 0x08, 0x10: mirrored */
    s32 unk04;
    u32 uv0;
    u32 uv1;
    u32 uv2;
    u32 uv3;
} Sprite;

void func_8009EAA4(RotMatrix *rotation, s16 angle);
void func_8009ED08(RotMatrix *rotation, s16 a, s16 b);

s32 func_80044278(WeaponSlot *slot, s32 count, s32 key, Object **target);
void func_80043ABC(WeaponSlot *slots, s32 count, Object *object, Object *target);

void func_800442D8(Object *object, Weapon *weapon);
void func_800443A4(Object *object, Weapon *weapon);
s32 func_800524D0(s16 target, s16 current, s16 range);
s32 func_800407A4(Object *owner, Attack *attack, Object *target);
s8 func_800423F4(Object *projectile);
void func_8004130C(Object *projectile, s8 bounce);
s32 func_80040A04(Object *projectile, Object *target);
s32 func_80040A50(Object *projectile, Object *target);
Object *func_80044830(Weapon *weapon, Object *from, Object *owner, s32 index);
s32 func_80040AC4(Object *projectile, Object *target, s32 when);
void func_800419E4(Weapon *weapon, s8 level);
void func_800419EC(Weapon *weapon, s16 damage);
void func_80041A0C(Weapon *weapon, s16 cost);
u8 func_80043434(Object *projectile);
s32 func_80043450(Weapon *weapon);
s32 func_8004345C(Weapon *weapon);
s32 func_8004349C(Object *projectile, s32 *kind);
s32 func_800434E8(Object *projectile);
s32 func_80043504(Object *projectile);
u16 func_80043518(Object *projectile);
s32 func_800436B0(Weapon *weapon);
s32 func_800436DC(Weapon *weapon);
s32 func_8004370C(Weapon *weapon);
s32 func_80043764(Weapon *weapon);
s32 func_80043788(Object *projectile);
s32 func_800437C4(Object *projectile);
s32 func_800437FC(Object *projectile);
s32 func_80043834(Object *projectile);

s32 func_80043548(Weapon *weapon);
Weapon *func_80043604(Object *projectile);
s32 func_80043618(Object *object, Weapon *weapon);
void func_800438DC(WeaponSlot *slots, s32 count, u32 energy);
Weapon *func_800430F4(s32 side, s32 kind);
void func_8004330C(Weapon *weapon);
void func_800444A0(Object *projectile, Weapon *weapon);
s32 func_8004386C(Object *object);
void func_80041238(Object *projectile, Object *target, SVECTOR *direction);

/* One of the sounds of a weapon, at the place of an object. */
static __inline__ SfxSample *BankSample(SfxBank *bank, s32 index)
{
    if (bank != NULL) {
        if (index < bank->count) {
            return &bank->samples[index];
        }
        return &bank->samples[0];
    }
    return NULL;
}

static __inline__ SfxSample *FirstSample(SfxBank *bank)
{
    if (bank == NULL) {
        return NULL;
    }
    return &bank->samples[0];
}

static __inline__ void PlayWeaponSound(Object *object, Weapon *weapon, s32 index)
{
    s32 level;
    s32 pan;

    if (object != NULL && weapon->sounds != NULL) {
        func_8005C384(&object->lastPosition, weapon->soundRange, &level, &pan);
        if (level < 0x555) {
            if (level == 0) {
                pan = 5;
            }
            level = 0x555;
        }
        level = (level * D_800C9FB0) >> 12;
        if (level != 0) {
            func_8005C068(BankSample(weapon->sounds, index), NULL, 0, level, pan, 2);
        }
    }
}

#endif
