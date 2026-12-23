#include "common.h"
#include "u_80037384.h"
#include "u_80038610.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"

SceneData *D_800DE904;

void func_80038610(void)
{
    if (D_800DE904 != NULL) {
        if (g_flags & 2) {
            func_80078AB0();
        } else {
            func_80064870();
            func_80059208();
        }
        D_800DE904 = NULL;
    }
}

s32 func_8003866C(s32 key)
{
    u32 i;

    for (i = 0; i < 28; i++) {
        if (key == D_800C5E14[i].key) {
            return 1;
        }
    }
    return 0;
}
