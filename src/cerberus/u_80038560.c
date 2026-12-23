#include "common.h"
#include "u_80038560.h"

s8 D_800DE728;

void ResetSceneLoad(void)
{
    D_800DE728 = 0;
}

/* Loads the data for a scene, then reports whether it is still loading. */
/* Name guessed. */
s32 LoadScene(s32 id)
{
    s32 file;
    u32 i;

    if (D_800DE728 == 0) {
        file = *(s16 *)g_textTable[0].unk06;
        D_800DE728 = 1;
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
