/* renderer.h for the Linux program, which has no window: never called. */
#include "renderer.h"

void Render_Open(void)
{
}

void Render_SetClip(s32 x, s32 y, s32 width, s32 height)
{
}

void Render_AddTriangles(const RenderVertex *vertices, s32 count)
{
}

void Render_Fill(s32 x, s32 y, s32 width, s32 height, u16 color)
{
}

void Render_Load(s32 x, s32 y, s32 width, s32 height, const u16 *pixels)
{
}

void Render_Move(s32 x, s32 y, s32 width, s32 height, s32 toX, s32 toY)
{
}

void Render_StartBetween(void)
{
}

void Render_EndBetween(void)
{
}

void Render_Show(s32 x, s32 y, s32 width, s32 height, s32 rgb24, s32 between)
{
}

void Render_ShowNothing(void)
{
}

u16 Render_GetPixel(s32 x, s32 y)
{
    return 0;
}
