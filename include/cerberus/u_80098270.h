#ifndef U_80098270_H
#define U_80098270_H

#include "sdk.h"
#include "types.h"

extern RECT g_vramAreas[];

void DrawRect(s32 position, s32 size, u32 level, u32 color);
void FillScreen(s32 color);
void DrawViewportGradient(s32 arg0, s32 arg1);
void LoadVramArea(u8 *pixels, s32 index, s8 wait);
s32 MoveData(u8 *dst, u8 *src, s32 size);
s32 FillData(u8 *dst, s32 value, s32 size);
s32 CopyData(u8 *dst, u8 *src, s32 size);
void CopyDataFrom(u8 *src, u8 *dst, s32 size);
void InitFrameBuffers(s32 mode);

#endif
