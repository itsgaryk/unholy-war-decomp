#ifndef GROUND_MARKS_H
#define GROUND_MARKS_H

#include "types.h"
#include "strategy.h"
#include "u_8005E2E4.h"

extern PingPong g_markPulse;

void ClearGroundCellMarks(void);
void PulseGroundCellMarks(void);

extern s32 g_fadingMarkColour; /* colours of marked cells, which pulse */
extern s32 g_pulsingMarkColour;

#endif
