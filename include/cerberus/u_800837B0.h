#ifndef U_800837B0_H
#define U_800837B0_H

#include "scratch.h"
#include "settings.h"

void ChangeSfxVolume(s32 steps);
void ChangeMusicVolume(s32 steps);
void ToggleMono(void);
void UpdateUnlockedLevels(void);
void ApplySettings(Settings *settings);
void CopySettings(Settings *settings);

#endif
