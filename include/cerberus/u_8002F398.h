#ifndef U_8002F398_H
#define U_8002F398_H

#include "u_8002B57C.h"

/* A list filled from the front; g_animEventCount counts the entries. */
extern s32 g_animEvents[];
extern s32 g_animEventCount;

void QueueAnimEvent(s32 value);

#endif
