#ifndef MAP_POWERS_H
#define MAP_POWERS_H

#include "strategy.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_8005E2E4.h"
#include "music_and_relocate.h"

extern Vec3 g_basePosition;

/* The answer to event 0 of a power: what it does, with a number in the high half. */
enum {
    POWER_CHECK, /* can it be used there? */
    POWER_USE,
    POWER_SHOW /* 1 when it has been shown */
};

/* The special power of a character in strategy mode. */
typedef struct {
    s8 target; /* 1 an opponent, 2 one's own piece, 3 an empty cell */
    s32 (*handler)(s32 event, MapPos *pos);
} Power;

/* The power that is being used. */
typedef struct {
    s8 index; /* which of the three that a character has */
    s8 unit;
    s8 target;
    s8 step;
    s8 reversed;
    s16 text; /* the message that says what happened, or why it can't be used. NO_TEXT for none */
    s16 frame;
    u8 unk0A[6];
    s32 side;
    MapPos pos; /* of the unit */
    Power *power;
    PieceInfo *info;
    PowerCost *cost;
} PowerUse;

#define NO_TEXT 10000

#define SET_POWER_TEXT(number)                                                \
    do {                                                                      \
        g_powerUse.text = (number);                                           \
    } while (0)

/* The power can't be used on this cell, and the text says why. */
#define REFUSE_POWER(number)                                                  \
    do {                                                                      \
        g_targetCellCount = 0;                                                       \
        g_powerUse.text = (number);                                           \
    } while (0)

/* What a slot of the memory card has in it. */
typedef struct {
    s16 unk00; /* -1 for nothing */
    s16 round;
    s16 unk04;
} SaveLabel;

/* The clock of an animation that shows a power. */
typedef struct {
    s16 time; /* -1 before it starts */
    Vec3 position;
} PowerClock;

/* The results at the end of a match. They come in one after another. */
typedef struct {
    char *titles[3];
    s16 starts[3]; /* when each one comes in, in frames */
    s16 largest[3];
    s32 totals[2][3];
    u16 step; /* added to time each frame: a button makes it faster */
    u16 time;
    s16 score; /* 300 at most */
    PingPong pulse; /* the colour of the last line */
} Results;

/* A piece that a side has at the start. */
typedef struct {
    s16 character; /* 1 more than that, 0 for none */
    MapPos pos;
} SetupPiece;

/* A match that a map file sets up. There is one for each kind of match (func_8003B394). */
typedef struct {
    struct {
        s32 unk00;
        MapPos pos;
    } sources[TEAM_UNITS];
    struct {
        SetupPiece pieces[10];
        MapPos home; /* x is -1 when the side has none */
        s32 characters; /* a bit for each one that the side can place */
        s32 aur; /* to start with */
    } sides[2];
} MapSetup;

extern Results g_results;
extern MapSetup *g_mapSetup;
extern MusicHandle g_mapMusic;
extern char g_fractionFormat[]; /* "%d/%d" */
extern char g_numberFormat[]; /* "%d" */
extern char g_pyrrhicText[]; /* "PYRRHIC" */
extern char g_shoddyText[]; /* "SHODDY" */
extern char g_meagerText[]; /* "MEAGER" */
extern char g_augustText[]; /* "AUGUST" */
extern char g_superbText[]; /* "SUPERB" */
extern char g_exaltedText[]; /* "EXALTED" */
extern Power g_powers[][3]; /* by character */
extern PowerUse g_powerUse;
extern PowerClock g_powerAnim;
extern s32 g_unitNames[][20]; /* by character and number */
extern MapPos D_800DE924;

void DestroyInvadedBase(s32 side);
s8 GetBaseCell(MapPos *pos, s32 side);
Vec3 *GetBasePosition(s32 side);
s32 AddUnit(MapPos *pos, s32 side, s32 character);
s8 CheckBaseVictory(s32 side);
void SaveMatch(SavedMatch *slots, s32 index);
void GetSaveLabels(SaveLabel *labels, SavedMatch *slots);
s32 ShowMatchResults(s32 side);
void BeginTurn(ViewGoal *goal);
s8 FindSummonCells(s32 side);
void ChangeCellHealth(MapPos *pos, s32 amount, s32 around);
s32 IsBaseCell(MapPos *pos);
s32 MadnessPower(s32 event, MapPos *pos);
s32 BlastPower(s32 event, MapPos *pos);
s32 OverloadPower(s32 event, MapPos *pos);
s32 BarrierPower(s32 event, MapPos *pos);
s32 DrainPower(s32 event, MapPos *pos);
s32 HealPower(s32 event, MapPos *pos);
s32 PowerRangeStep(MapPos *from, MapPos *to, s32 range);
PowerCost *BeginPowerUse(s32 side, TeamUnit *unit);
s8 CheckPowerTarget(MapPos *pos);
s32 TryPowerOnCell(MapPos *pos, s32 *cost);

/* The use of a power, step by step. */
extern s8 g_promptAnswer;
extern TeamUnit *g_targetUnit;
extern char g_costFormat[]; /* the format of the cost */
extern s32 g_powerPromptTexts[];  /* by Power.target: the text that says what to choose */
extern char g_costText[];
extern MapPos g_cursorCell; /* where the power is used */

s32 StepPowerUse(s32 step);
s32 RunPower(s32 arg);
s32 GetPowerPrompt(s32 *out);
s32 TransportPickPower(s32 player);
void ShowPowerModel(s32 index);
void HidePowerModel(s32 index);

/* Functions of other areas that no header declares yet. */
void func_80031220(View *view, s32 time);
void func_8003BCD0(s32 side);
void func_8003DF18(TeamUnit *unit, s32 side, s32 index, s8 taken);
Object *FireWeaponShots(Object *object, Object *owner, WeaponSlot *slot);

#endif
