#ifndef U_8005CCB0_H
#define U_8005CCB0_H

#include "object.h"
#include "types.h"
#include "sound_memory.h"

/* Which sound has a sound effect voice. */
typedef struct {
    SfxSample *sample;
    u32 started;
    u32 priority;
} SfxOwner;

/* What one sound effect voice is playing. */
typedef struct {
    SfxSample *sample;
    s32 level;
    s32 frequency;
} SfxSlot;

extern SfxSlot g_sfxSlots[SFX_VOICES];
extern SfxOwner g_sfxVoices[SFX_VOICES];
extern s16 g_sfxVolume; /* sound effect volume */

extern SfxBank *g_titleSounds;
extern SfxBank *g_menuSounds;
extern s32 g_nextFile;
extern u8 *g_fileData;

/* Controller state, one entry for each port. */
extern s32 g_playerButtons[2];
extern s32 g_lastPlayerButtons[2];
extern s32 g_padButtons[2];
extern s32 g_lastPadButtons[2];
extern s8 g_padUnplugged[2]; /* no controller there, */
extern s8 g_lastPadUnplugged[2]; /* and in the last frame */

/* Callbacks filled in by InstallObjectHandlers. */
extern void (*g_overrideHandlers[])(); /* the same, by Object.overrideIndex */
/* By Object.kind: does an object touch another, and how far along its way does it get to one? */
extern s32 (*g_hitHandlers[])();
extern s32 (*g_nearHandlers[])();
extern s32 (*D_8011D668)();
extern void (*g_controlHandlers)();
extern void (*g_updateHandlers[])(); /* what moves an object, by Object.updateIndex */
extern void (*D_8011DCB4[])(); /* another handler for the warrior of each side */
extern void (*D_801246E8)();
extern void (*D_801246EC)();
extern void (*D_801246F4)();
extern void (*D_801246F8)();
extern void (*D_80124704)();

/* A place where a pick-up appears. */
typedef struct {
    u8 delay; /* in seconds: at least delay, and less than delay + spread */
    u8 spread;
    u8 lifetime; /* in seconds */
    u8 unk03;
    u16 timer; /* frames until the next one */
    s16 unk06;
    Object *source;
} PickupSlot;
/* One of the three things that can happen to an object, kept from offset 0xB0. */
typedef struct {
    u32 condition : 12;
    u32 action : 4;
    u32 unk2 : 16;
} EventTrigger;

/* What an object that watches one of the counters keeps from offset 0xB0. */
typedef struct {
    s32 condition; /* for MatchEvents; without one the object shows itself while the test fails */
    s32 change;    /* 0 to set the counter or test for equality, else to add or compare */
    s32 value;
} CounterTrigger;

extern u8 g_counters[]; /* counters, 0 to 99 */

/* What a scene keeps loaded. */
typedef struct {
    u8 unk0[2];
    s8 musicFile;
    s8 musicChannel;
    struct {
        s16 period; /* frames between two spawns, less one */
        s16 unk2;
        Object *source;
    } slots[3];
    PickupSlot pickups[6];
    struct {
        s16 kind; /* one more than the argument for LoadWeapon, 0 for none */
        s16 unk02;
        Weapon *weapon;
    } unk64[4];
    struct {
        s16 kind; /* one more than the argument for LoadSummon, 0 for none */
        s16 unk02;
        Summon *summon;
    } unk84[4];
    void *unkA4;
    void *unkA8;
    void *unkAC;
    void *unkB0;
} SceneData;

extern SceneData *g_sceneData;

/* Functions of other areas. */
void StepObjectAnim(Object *object, s32 direction);
s8 MatchEvents();

Object *CloneDisplayObject(Object *source);
void MakeRotationY(RotMatrix *matrix, s16 angle);
s32 ReadComputerInput(s32 port);
void func_80034748(void);
void func_80034750(void);
void func_8004020C(void);
void func_8004029C(void);
void func_800402C4(void);
void func_80040340(void);
void InitShotHandlers(void);
void InitSummonHandlers(void);
void InitFighterFiles(void);
void UnloadFighters(void);
void SetViewRect(s32 x, s32 y, s32 width, s32 height);

void StopAllSfx(void);
void ResumeSfx(void);
void SetSfxPitch(SfxBank *bank, s32 program, u32 voice, s32 ratio);
s32 StartBankSfx(SfxBank *bank, s32 program, s32 volume, s32 frequency);
void StopSfx(SfxBank *bank, s32 program, u32 voice);
s8 func_8005D2F0(Object *object, s32 arg1);
void UpdateEventObject();
void UpdateCounterObject();
void func_8005D8BC(void);
void func_8005DB14(void);
void FreeCommonFiles(void);
void DoNothingHandler(void);
void FadeOutObject(Object *object);
void func_8005DC6C();
void LoadSurfaceEffects(void);
void UpdateAttachedEffect(Object *object);
void DropSurfaceEffect(Object *object);
s32 ReturnZeroHandler(void);

#endif
