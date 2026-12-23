#ifndef U_800991D4_H
#define U_800991D4_H

#include "sdk.h"
#include "types.h"

#define ORDER_TABLE_LENGTH 0x801

/* One of the two screen buffers, with what is drawn into it. */
typedef struct {
    DRAWENV draw;
    DISPENV disp;
    u8 primitives[0x19640];
    u32 orderTable[ORDER_TABLE_LENGTH];
} FrameBuffer;

extern FrameBuffer D_800E0B28[2];
extern s16 D_800DE95C;
extern s32 D_800DE854[];
extern u32 *D_800DE934;
extern u32 *D_800DE964;
extern s32 D_800DE908;
extern s32 D_800DE96C;
extern u32 *D_800DE860;
extern u32 *D_800DE864;

void func_800992E4(void);
void func_80099664(u32 *list);
void func_80099B34(void);
void func_8009978C(u32 *pixels);
void func_800992B8(void);
void func_80099994(s32 position, s32 size, s32 color);
void func_800999E0(s32 position, s32 size, s32 color);
void func_80099A84(u32 position, u32 size, u32 top, u32 bottom);
void func_80099834(s32 level);
void func_80099C0C(void);

#endif
