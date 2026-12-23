#ifndef SETTINGS_H
#define SETTINGS_H

#include "types.h"

/* What the player can change and unlock. It is saved on the memory card. */
typedef struct {
    u8 unk00;
    u8 unk01[2];
    s8 unk03;
    s8 levels[7]; /* progress: the best of all, then twice the best of two and the two */
    s8 mono;
    s16 unk0C;       /* 0 to 0x1000, in steps of 455 */
    s16 musicVolume; /* 0 to 0x1000, in steps of 455 */
} Settings;

extern Settings D_800C9FA4;

#endif
