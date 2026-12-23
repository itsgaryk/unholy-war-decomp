#ifndef U_80040340_H
#define U_80040340_H

#include "object.h"
#include "sfx_queue.h"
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

void MakeRotationX(RotMatrix *rotation, s16 angle);
void MakeRotationYX(RotMatrix *rotation, s16 a, s16 b);

s32 GetSlotTarget(WeaponSlot *slot, s32 count, s32 key, Object **target);
void AimWeapons(WeaponSlot *slots, s32 count, Object *object, Object *target);

void func_800442D8(Object *object, Weapon *weapon);
void func_800443A4(Object *object, Weapon *weapon);
s32 StepAngle(s16 target, s16 current, s16 range);
s32 TestAttackOnTarget(Object *owner, Attack *attack, Object *target);
s8 SteerShot(Object *projectile);
void BounceShot(Object *projectile, s8 bounce);
s32 TestShotOnTarget(Object *projectile, Object *target);
s32 HasShotHit(Object *projectile, Object *target);
Object *CreateShot(Weapon *weapon, Object *from, Object *owner, s32 index);
s32 TestShotHit(Object *projectile, Object *target, s32 when);
void SetWeaponLevel(Weapon *weapon, s8 level);
void SetWeaponDamage(Weapon *weapon, s16 damage);
void SetWeaponCost(Weapon *weapon, s16 cost);
u8 func_80043434(Object *projectile);
s32 func_80043450(Weapon *weapon);
s32 GetWeaponKind(Weapon *weapon);
s32 GetShotDamage(Object *projectile, s32 *kind);
s32 func_800434E8(Object *projectile);
s32 GetShotFiredTime(Object *projectile);
u16 func_80043518(Object *projectile);
s32 func_800436B0(Weapon *weapon);
s32 func_800436DC(Weapon *weapon);
s32 GetWeaponRange(Weapon *weapon);
s32 GetWeaponSpeed(Weapon *weapon);
s32 func_80043788(Object *projectile);
s32 func_800437C4(Object *projectile);
s32 func_800437FC(Object *projectile);
s32 func_80043834(Object *projectile);

s32 GetWeaponCost(Weapon *weapon);
Weapon *GetShotWeapon(Object *projectile);
s32 CanFireWeapon(Object *object, Weapon *weapon);
void UpdateWeaponSlots(WeaponSlot *slots, s32 count, u32 energy);
Weapon *LoadWeapon(s32 side, s32 kind);
void FreeWeapon(Weapon *weapon);
void InitShot(Object *projectile, Weapon *weapon);
s32 func_8004386C(Object *object);
void SetShotHitDirection(Object *projectile, Object *target, SVECTOR *direction);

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
        GetSfxVolumeAndPan(&object->lastPosition, weapon->soundRange, &level, &pan);
        if (level < 0x555) {
            if (level == 0) {
                pan = 5;
            }
            level = 0x555;
        }
        level = (level * g_sfxVolume) >> 12;
        if (level != 0) {
            QueueSfx(BankSample(weapon->sounds, index), NULL, 0, level, pan, 2);
        }
    }
}

static __inline__ void PlayFirstWeaponSound(Object *object, Weapon *weapon)
{
    s32 level;
    s32 pan;

    if (object != NULL && weapon->sounds != NULL) {
        GetSfxVolumeAndPan(&object->lastPosition, weapon->soundRange, &level, &pan);
        if (level < 0x555) {
            if (level == 0) {
                pan = 5;
            }
            level = 0x555;
        }
        level = (level * g_sfxVolume) >> 12;
        if (level != 0) {
            QueueSfx(FirstSample(weapon->sounds), NULL, 0, level, pan, 2);
        }
    }
}

/* Changes how a warrior moves for a while. Returns the frames that it takes: 0 if somebody holds
 * the warrior, or if a change of the kind 5 or 7 ends one that was there. */
static __inline__ s32 AddChange(Object *object, Object *source, s32 kind, s32 frames,
                                Attack *attack)
{
    MoverData *data;
    MoverChange *change;
    s32 i;

    if (kind == 7 || kind == 5) {
        if (object->unk4C != NULL) {
            return 0;
        }
        data = object->data;
        for (i = 0, change = data->changes; i < 20; i++, change++) {
            if (change->frames != 0 && change->kind == kind) {
                change->frames = 0;
                if (change->source != NULL) {
                    change->source->timer = 0;
                }
                frames = 0;
            }
        }
    }
    data = object->data;
    for (i = 0, change = data->changes; i < 20; i++, change++) {
        if (change->frames == 0) {
            change->kind = kind;
            change->frames = frames;
            change->amount = attack->changeAmount;
            change->source = source;
            if (source != NULL && frames == 0) {
                source->timer = 0;
            }
            break;
        }
    }
    return frames;
}

#endif
