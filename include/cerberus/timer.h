#ifndef TIMER_H
#define TIMER_H

#include "types.h"


extern s32 g_timerEvent;


s32 NextTick(void);
void StartTimer(void);
void StopTimer(void);
void ResetOverlayList(void);

#endif
