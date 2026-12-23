#ifndef ANIMATION_H
#define ANIMATION_H

#include "computer_fighter.h"

/* A list filled from the front; g_animEventCount counts the entries. */
extern s32 g_animEvents[];
extern s32 g_animEventCount;

void QueueAnimEvent(s32 value);

#endif
