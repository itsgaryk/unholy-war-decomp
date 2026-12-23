#include "common.h"
#include "u_80038560.h"

s8 D_800DE728;

void func_80038560(void)
{
    D_800DE728 = 0;
}

/* Loads the data for a scene, then reports whether it is still loading. */
s32 func_8003856C(s32 id)
{
    s32 file;
    u32 i;

    if (D_800DE728 == 0) {
        file = *(s16 *)D_800C5E14[0].unk06;
        D_800DE728 = 1;
        for (i = 1; i < 0x1C; i++) {
            if (id == D_800C5E14[i].key) {
                file = *(s16 *)D_800C5E14[i].unk06;
                break;
            }
        }
        func_8009CA70(file);
    } else if (!func_8009C568()) {
        return 1;
    }
    return 0;
}
