#ifndef MENU_SCREEN_H
#define MENU_SCREEN_H

#include "types.h"
#include "u_8009B4E0.h"
#include "object.h"
#include "world.h"
#include "frontend_imports.h"
#include "u_8001D088.h"
#include "u_8005E2E4.h"
#include "strategy.h"
#include "u_8005CCB0.h"
#include "object_load.h"

/* Guess: one move of a character shown on the select screen. */
typedef struct {
    s32 from;
    s32 to;
    s32 anim;
    s32 startX;
    s32 x;
    s32 startZ;
    s32 z;
    s32 loop;
} Move;

extern Object *g_shownModels[2];
extern s32 g_menuLoaded;
extern s32 g_menuState;
extern s32 g_menuLine;
extern s32 g_menuScreen;
extern s32 g_warLevel; /* the level of strategy mode */
extern s32 g_lockedNoticeShown; /* the question whether to play that level is shown */
extern s32 g_lastMapLine;
extern s32 g_playerSetup; /* who plays: 0 to 8 */
extern s32 g_actionDelay;
extern s32 g_lineMoveFrames;
extern s32 g_valueStep;
extern Move g_modelMoves[][15];
extern s32 g_moveStartZ;
extern s32 g_moveEndZ;
extern s32 g_moveStartX;
extern s32 g_moveEndX;
extern Move *g_modelMove;
extern Object *g_movingModel;
extern s32 g_modelMoveState;
/* Guess: one picture of a menu sprite sheet. */
typedef struct {
    s32 image;
    s32 unk04;
} SheetEntry;

extern SheetEntry *g_menuSheets[];
extern SheetEntry g_levelsMenuSheet[];
extern SheetEntry g_mapsMenuSheet[];
extern SheetEntry g_playersMenuSheet[];
extern SheetEntry g_optionsMenuSheet[];
extern Model *g_modelParts[2][10];
extern PingPong g_linePulse;
extern s32 g_menuClock;
extern char g_allText[]; /* "All" */
extern char g_levelTitleFormat[]; /* "%d: %s" */
extern s8 g_cyclePreviousPicture;
extern s8 g_cyclePicture;
extern s8 g_randomPicture;
extern s8 g_menuItemCount;
extern s8 g_allPlayersCheat;
extern s8 g_allLevelsCheat;
extern s8 g_allMapsCheat;
extern s32 g_menuTransition;
extern s32 g_selectAnimTime;
extern s32 g_currentAnim;
extern s32 g_appearAnimTime;
extern s32 g_menuAppeared;

extern s32 D_80124818;
extern void (*g_drawPromptsCallback)();
extern void (*g_drawMenuCallback)();

void ResetWorld(void);
void ResetSceneLighting(void);
void ScaleLighting(s32 a, s32 b);
s32 GetFlatLitColor(CVECTOR *color);
s32 SetLightLevels(Vec3 *position, s32 radius, s32 brightness, s32 ambient, CVECTOR *color);
void MakeRotationYX(RotMatrix *rotation, s16 a, s16 b);
void DrawMenu(void);
void DrawMenuPrompts(void);
void SetUpMenuScene(void);
s32 EaseInOut(s32 t, s32 from, s32 to);
void FreeMenuSheets(s32 id);
void CloseMenuScreens(void);
void StartModelMove(s32 to, s32 from);
void LoadMenuSheets(s32 menu);
void UpdateMenuModel(void);
void StartModelGesture(void);
void StepModelMove(void);
void StopModelMove(void);
void DrawMenuMarker(s32 menu);
void ContinueModelGesture(void);
s32 AnimateMenuImage(s32 frame, s32 kind, s32 speed, BankImage *image);

#endif
