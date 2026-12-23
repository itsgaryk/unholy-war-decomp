#include "common.h"
#include "ui_common.h"
#include "u_80038610.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"

SceneData *g_sceneData;

void FreeSceneData(void)
{
    if (g_sceneData != NULL) {
        if (g_flags & 2) {
            UnloadMapAssets();
        } else {
            UnloadSelectAssets();
            PutAwayFighters();
        }
        g_sceneData = NULL;
    }
}

/* Name guessed. */
s32 IsTextKey(s32 key)
{
    u32 i;

    for (i = 0; i < 28; i++) {
        if (key == g_textTable[i].key) {
            return 1;
        }
    }
    return 0;
}
