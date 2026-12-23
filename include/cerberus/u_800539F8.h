#ifndef U_800539F8_H
#define U_800539F8_H

#include "object.h"
#include "u_8001D088.h"
#include "computer_fighter.h"

extern s32 g_darkness;
extern Side g_sides[2];

/* State of a fight, straight after the two sides. */
extern s8 D_800E03E4;
extern s8 g_loadingSide[]; /* [0]: the side whose turn it is? -1 for neither */
extern s8 g_loadPartStep[];  /* step of LoadFighterSounds, which also names it g_loadingSide[1] */
extern s8 g_fighterLoadStep[2]; /* step of LoadCharacterFiles for each side, 0 when there is nothing to load */
extern RECT g_portraitRects[2]; /* where the picture of a fighter goes in video memory */
extern s8 g_sideCharacters[2];
extern s8 g_loadKind[2];
extern s8 g_unloadNeeded[2];
extern s8 D_800E03EF[2];
extern u16 g_characterFileStarts[]; /* by character: the first of its files in the package */
extern u8 g_sideCount;
extern Object *D_800DE948;
extern u8 g_fadeFrames; /* also in game_turn.h */
extern u8 *g_actionButtons; /* the input bit of each weapon */

/* Handlers filled in by InitFighterFiles. */
extern void (*D_801246E4)();
extern void (*D_8011B778)();
extern s32 (*D_8011D65C)();
extern s32 (*D_8011B790)();

/* Scratch objects, indexed through g_fileData. */
extern u8 *D_800DE774;
extern u8 *D_800DE778;
extern Side *g_characters;

/* What is shown of one fighter. */
typedef struct {
    s8 side;
    u8 character;
    u8 flags; /* 1, and more for low health and what lasts for a while */
    u8 unk03;
    s16 health;
    s16 maxHealth;
    s16 energy;
    s16 maxEnergy;
    s32 unk0C; /* copied from Side.unkC0, all bits set if there is no fighter */
    s16 unk10;
} FighterInfo;

void GetFighterInfo(s32 side, FighterInfo *info);

s32 CanReachObject(Object *object, Object *other, s32 arg2);
s32 SenseNearby(Object *object, Object *other, s32 distance);
s32 CollideWarriors(Object *object, Object *other, s32 distance, WarriorData *data);
s32 ReactToNearby(Object *object, Object *other, s32 distance);
void SteerEnteringWarrior(Object *object);
void SetUpFighter(s32 side, s32 character);
s8 LoadCharacterFiles(s32 side, s32 character);
void ReadyFighter(s32 side, s32 kind);
s32 LoadFighterSounds(s32 side, s32 second);
void UpdateDyingWarrior();
void ChangeFighterModel(s32 side, s16 event);
void InitFighterFiles(void);
void PutAwayFighters(void);
s32 func_800582E4(Object **fighters, s32 arg);
void ChooseWarriorAnim(Object *object, WarriorData *data);
s32 CatchShot(Object *object, WarriorData *data, s8 held);
void ReadAttackButtons(Object *object, WarriorData *data);
void SteerWarrior(Object *object);
void ApplyInput(Object *object, WarriorData *data);
void UpdateWarriorInput(Object *object, WarriorData *data);
/* The handler of each character, called with an event number. */
extern s32 (*g_characterHandlers[])(Object *object, s32 event, s32 arg);
void SetIntroCamera(Object *object, s32 event);

void SetDarkness(s32 value);
void LowerDarkness(s32 amount);
void UpdateWarriorState(Object *object, WarriorData *data);
void UpdateWarriorEnergy(Object *object, WarriorData *data);
void UpdateWarriorWeapons(Object *object, WarriorData *data);
void StepWarrior(Object *object);
Object *GetSideObject(s32 side);
void BindAnimTracks(void *data, ObjectNode *root, ObjectNode *parent, s32 mode);
void RequestCharacter(s32 side, s32 character);
s8 AimVictoryCamera(Object *object);
void RemoveWarriorExtras(Object *object);
void FreeFighter(s32 side);
s32 LoadNextFighter(void);
s8 StepFighterLoad(s32 side, s32 event);
s32 IsSideDefeated(s32 side);
void ClearFighterSlot(Object **slots, s32 index);
void UnloadSide(s32 side);
void RemoveWarrior(Object *object);

#endif
