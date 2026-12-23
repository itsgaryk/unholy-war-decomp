#ifndef FIGHT_FRAME_H
#define FIGHT_FRAME_H

#include "types.h"
#include "u_80040028.h"

extern s8 g_choiceLoopVoice; /* the voice of the sound that loops while a choice is open, or -1 */
extern char g_demoText[]; /* "Demo" */

s8 UpdateCharacterSelect(s32 open);
s8 UpdateFightAftermath(void);
void func_8006D6F8(void);
void UpdateMessageBox(void);
s32 DrawShadowedText(s32 xy, char *text, s32 style, SheetRef *sheet);

void UpdateFightFrame(void);

#endif
