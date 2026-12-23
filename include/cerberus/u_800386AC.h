#ifndef U_800386AC_H
#define U_800386AC_H

#include "world.h"

extern s8 g_stageListIndex; /* how far the list is, -1 without one */
extern s8 g_stageList[]; /* the stages in a random order, ended by -1 */

void ResetStageList(s8 shuffle);
void ClearStageList(void);
s16 TakeNextStage(void);
s32 HasStageList(void);
void MarkLitByLight(Light *light);

#endif
