#ifndef SCENE_LOAD_H
#define SCENE_LOAD_H

#include "types.h"
#include "ui_common.h"
#include "level_load.h"

extern s8 g_sceneLoadStarted;

void ResetSceneLoad(void);
s32 LoadScene(s32 id);

#endif
