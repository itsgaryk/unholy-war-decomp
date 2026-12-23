#ifndef U_8005E2E4_H
#define U_8005E2E4_H

#include "strategy.h"
#include "image_sheets.h"
#include "u_8001D088.h"

/* A value that steps back and forth between two limits, waiting at each end. */
typedef struct {
    u8 minDelay;
    u8 maxDelay;
    u8 speed;
    u8 min;
    u8 max;
    u8 value;
    s8 step;
    u8 delay;
} PingPong;

s32 UpdatePauseMenu(void);
void InitPingPong(PingPong *p, s32 speed, u32 delays, u32 limits);
s32 StepPingPong(PingPong *p);
s32 HasNoneLeft(s32 index);
s32 IsCharacterOut(s32 index, s32 bit);
void RemoveChosenCharacter(s32 index);
typedef struct {
    s16 width;
    s16 height;
} ScreenSize;

extern SVECTOR
    g_lowerViewNormals[5]; /* the same as Camera.normals for a view that is 52 lines lower */

s32 CountCellSteps(MapPos *from, MapPos *to);
s32 GetCellRefusal(CellRef *to, PieceInfo *info, s32 a);
s32 GetBarrierTurns(CellRef *cell, s32 side);
s32 ComputerMoveCost(CellRef *from, CellRef *to, Mover *mover); /* Name guessed. */
s32 ThinkTransporter(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleTransporterEvent(Object *object, s32 event, void *arg);
PowerCost *BeginPowerUse(s32 side, TeamUnit *unit);
s32 GetCellUnit(s32 side, MapPos *pos);
void SpreadCellDistances(MapPos *from, u32 (*cost)(), s32 arg);
void FindPlans(Mover *mover);
s32 GetPieceMoveCost(CellRef *from, CellRef *to, Mover *mover);

/* The pause menu. */
typedef struct {
    s8 player; /* the one who paused the game */
    s8 choice; /* 0 or 1, the upper or the lower word */
    PingPong pulse;
} PauseMenu;

extern PauseMenu g_pauseMenu;
extern char g_pauseYesText[]; /* "Yes" */
extern char g_pauseNoText[]; /* "No" */
extern char g_pauseQuitText[]; /* "Quit" */
extern char g_pausedText[]; /* "Paused" */


void BuildViewPlanes(SVECTOR *normals, ScreenSize *size, s32 distance);
void SetCameraScreenDistance(Camera *camera, s32 screen);
s32 GetScreenDistanceForAngle(Camera *camera, s16 angle);
s32 GetDefaultScreenDistance(Camera *camera);
void SetViewRect(s32 x, s32 y, s32 width, s32 height);

#endif
