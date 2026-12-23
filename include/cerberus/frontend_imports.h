#ifndef FRONTEND_IMPORTS_H
#define FRONTEND_IMPORTS_H

#include "types.h"
#include "object.h"
#include "strategy.h"
#include "u_8005CCB0.h"
#include "music_and_relocate.h"
#include "image_sheets.h"

/* What the menu and text code uses from other areas and no header declares yet. Remove a line
 * once the owning unit's header has it. */

extern s32 g_mapScrollRow;
extern s32 g_backgroundPicture;
extern s32 g_menuImageFiles[];
extern u8 g_commonMenuSheet[];
extern SfxBank *g_menuScreenSounds;

void SetAnimFrame(Object *object, u32 frame, s32 anim);
void RequestCharacter(s32 side, s32 character);
s8 StepFighterLoad(s32 side, s32 event);
void DrawImage(s32 xy, s32 a, s32 b, s32 c);
void BeginFrame(void);
void LoadBackground(s32 a);
void EndFrame(void);
void CopyShownFrame(s32 a);
s32 DrawString(s32 xy, s32 a, s32 b, s32 c);
u32 NextRandom(void);
#include "sfx_queue.h"
void EndScene(void);
void MoveCameraTo(View *view, s32 time);
s8 IsCellOnMap(MapPos *pos);
s32 ShowMessage(s32 a);
void StartScreenFade(s32 a);
void FlushSfxQueue(void);
void func_8005D8DC(void);
void UpdateLoadGameScreen(void);
void ShowMemoryCardWarning(void);
void LoadSavedGame(s8 merge);
#ifdef PORT
void SetScenarioId(s16 value);
#else
void SetScenarioId(); /* the match needs it without the parameter */
#endif
void OpenMusic(s32 header, s32 body, s32 a, MusicHandle *music);

#endif
