#ifndef LEVEL_LOAD_H
#define LEVEL_LOAD_H

#include "types.h"
#include "world.h"
#include "u_8009AE98.h"
#include "sound_memory.h"

extern s8 g_loadStep; /* loading state, 0 when idle */
extern s8 g_loadSubStep; /* step within a loading state */

extern s32 g_musicHeaderChannel; /* size of the first file */
extern World *g_levelPackage;
extern SfxBank *g_levelSounds; /* the sound samples of the level, NULL if it has none */

/* Functions of other areas that no header declares yet. */
void LoadSceneWeapons(void);
void LoadSceneSummons(void);
void LoadPickups(void);

s32 IsLevelLoaded(void);
s8 UpdateLevelLoad(void);
void StartLevelLoad(s32 index);

#endif
