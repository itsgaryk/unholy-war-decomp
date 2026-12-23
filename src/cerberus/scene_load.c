#include "common.h"
#include "scene_load.h"

s8 g_sceneLoadStarted;

void ResetSceneLoad(void)
{
    g_sceneLoadStarted = 0;
}

/* Loads the data for a scene, then reports whether it is still loading. */
/* Name guessed. */
s32 LoadScene(s32 id)
{
    s32 file;
    u32 i;

    if (g_sceneLoadStarted == 0) {
        file = *(s16 *)g_textTable[0].unk06;
        g_sceneLoadStarted = 1;
        for (i = 1; i < 0x1C; i++) {
            if (id == g_textTable[i].key) {
                file = *(s16 *)g_textTable[i].unk06;
                break;
            }
        }
        StartLevelLoad(file);
    } else if (!UpdateLevelLoad()) {
        return 1;
    }
    return 0;
}
