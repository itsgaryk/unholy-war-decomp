/*
 * libgpu: the game's drawing packets. DECOMP-302 owns this file with render_gl.c and renderer.h.
 *
 * The game links packets into a list, from the back of the picture to the front, and gives the list
 * to DrawOTag. Nothing is drawn yet; the lists are only counted as done.
 */
#include "port.h"
#include "host.h"
#include "renderer.h"
#include "sdk.h"

static void (*g_drawnHandler)(void);
static s32 g_drawing; /* a list was given and the game hasn't been told that it is done */

/* Links the table from its last entry to its first, which ends the list. */
u32 *ClearOTagR(u32 *ot, s32 n)
{
    s32 i;

    ot[0] = 0xFFFFFF;
    for (i = 1; i < n; i++) {
        ot[i] = (u32)&ot[i - 1] & 0xFFFFFF;
    }
    return ot;
}

void DrawOTag(u32 *p)
{
    PORT_TODO();
    g_drawing = 1;
}

void Gpu_Update(void)
{
    if (g_drawing) {
        g_drawing = 0;
        if (g_drawnHandler != NULL) {
            g_drawnHandler();
        }
    }
}

s32 DrawSync(s32 mode)
{
    Gpu_Update();
    return 0;
}

u32 DrawSyncCallback(void (*func)(void))
{
    g_drawnHandler = func;
    return 0;
}

/* Shows the picture that the game has finished. */
DISPENV *PutDispEnv(DISPENV *env)
{
    if (Host_HasWindow()) {
        Render_Show(env->disp.x, env->disp.y, env->disp.w, env->disp.h);
    }
    return env;
}

DRAWENV *PutDrawEnv(DRAWENV *env)
{
    PORT_TODO();
    return env;
}

s32 ResetGraph(s32 mode)
{
    PORT_TODO();
    return 0;
}

void SetDispMask(s32 mask)
{
    PORT_TODO();
}

s32 ClearImage(RECT *rect, u8 r, u8 g, u8 b)
{
    PORT_TODO();
    return 0;
}

s32 LoadImage(RECT *rect, u32 *p)
{
    PORT_TODO();
    return 0;
}

s32 MoveImage(RECT *rect, s32 x, s32 y)
{
    PORT_TODO();
    return 0;
}
