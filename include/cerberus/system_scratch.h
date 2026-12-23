#ifndef SYSTEM_SCRATCH_H
#define SYSTEM_SCRATCH_H

#include "types.h"

/* The parts of the scratchpad that the system code uses. */
typedef struct {
    u8 unk0[0xB0];
    s32 cdStatus; /* the top bit is set while a background read is running */
    u8 unkB4[0x78];
    u8 *nextPrim; /* where the next drawing packet goes */
    volatile u32 timerTicks;    /* HW: counted up by the timer 2 event handler */
} SystemScratch;

#define SCRATCH ((SystemScratch *)0x1F800000)

#endif
