#ifndef U_800451F4_H
#define U_800451F4_H

#include "object.h"
#include "world.h"
#include "sound_memory.h"

/* A place in the scene where creatures appear, one at a time. It starts like an ObjectNode. */
typedef struct {
    u8 unk00[0x51];
    u8 nodeFlags; /* NODE_HIDDEN: stopped */
    u8 unk52[0x12];
    s32 flags; /* negative: what.summon is set */
    u8 unk68[0x38];
    s16 timer; /* frames until the next one, -1 for never */
    u8 unkA2[0xE];
    u32 event; /* starts and stops it (MatchEvents) */
    Object *object;
    union {
        s32 kind; /* one of SceneData.unk84 */
        Summon *summon;
    } what;
} SummonPlace;

void UpdateSummonPlace(SummonPlace *place);

/* Guess: handlers that other code calls through these. */
extern void (*D_8011D660)();
extern void (*D_8011DCBC)();
extern void (*D_801246F0)();
extern void (*D_8011B780)();
extern s32 (*D_8011B798)();
extern void (*D_8011D664)();
extern void (*D_8011DCC0)();
extern void (*D_80124700)();

/* Defined in u_80040340. */
s32 ShotReactToNearby(Object *projectile, Object *target, s32 when);
void UpdateShot();

void StepShot();
s32 CollideSummon();
s32 SummonReactToNearby();
void SteerSummon(Object *object);
void UpdateVelocity(Object *object, Vec3 *step, s32 arg2);
void BounceOffPushPart(Object *object, MoverData *data);
void StepSummon();
void InitShotHandlers(void);
Object *GetSummonOwner(Object *object);
void StopSummonSound(Object *object);
Object *CreateSummon(Object *source, Summon *summon);
void InitSummonHandlers(void);
void MoveSpheres(Object *object, Vec3 *step);
void PrepareObjectHits(Object *object);

s32 GetSummonDamage(Object *object);
s32 func_80046A70();
s32 IsSummonAtLimit(Summon *summon);
s32 func_80046AE4(Object *object);
void InitSummon(Object *object, Object *source);
Summon *LoadSummon(s32 side, s32 kind);
void FreeSummon(Summon *summon);
void func_80048330(Object *object);
/* StopBankSfx is in sound_memory.h. */

void CollideWithScenery(Object *object);
extern u8 D_800C5F7C[6][4]; /* the corners of each side of a box (CollideWithGround) */
s8 CollideWithGround(Object *object, Ground *ground, GroundFace *faces, s32 count);
#endif
