#ifndef TIMER_H
#define TIMER_H

#include "types.h"


extern s32 g_timerEvent;


s32 func_8009F800(void);
void StartTimer(void);
void StopTimer(void);
void ResetOverlayList(void);

#endif
