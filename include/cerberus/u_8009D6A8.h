#ifndef U_8009D6A8_H
#define U_8009D6A8_H

#include "types.h"


extern s32 g_timerEvent;


s32 NextTick(void);
void StartTimer(void);
void StopTimer(void);
void ResetOverlayList(void);

#endif
