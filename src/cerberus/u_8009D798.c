#include "common.h"
#include "u_8009D798.h"
#include "frame.h"
#include "draw_2d.h"

s32 *D_800DE970;

void func_8009D798(void)
{
    s32 *tag;
    s32 value;

    tag = D_800DE970;
    if (tag != NULL) {
        value = *tag;
        D_800DE970 = NULL;
        *tag = value | 0xFFFFFF;
    }
    AnimateSheets(tag);
    SwapAndDrawList(g_overlayFirst);
}

void func_8009D7E8(void)
{
    if (g_overlayLast == NULL) {
        DrawRect(0xF00140, 0x10001, 0x1000, 0);
    }
    D_800DE970 = (s32 *)g_overlayLast;
}
