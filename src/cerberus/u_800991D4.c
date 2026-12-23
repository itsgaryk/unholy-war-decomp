#include "common.h"
#include "u_800991D4.h"
#include "system_scratch.h"
#include "u_8009A3DC.h"

u8 D_800DE84C; /* the buffer being drawn into */
u8 D_800DE850;
s32 D_800DE85C;
u32 *D_800DE860; /* the first packet of the list */
u32 *D_800DE864; /* the last packet of the list */
s32 D_800DE908;
DISPENV *D_800DE960;
s32 D_800DE964;
s32 D_800DE968;
s32 D_800DE96C;
u32 *D_800DE934;
s16 D_800DE95C;

void func_80099B34(void);

/* Shows the buffer that has just been drawn and sets the frame callbacks. */
void func_800991D4(s8 clear)
{
    FrameBuffer *frame;
    RECT rect;

    frame = &D_800E0B28[D_800DE84C];
    D_800DE908 = (s32)frame->primitives;
    if (clear) {
        rect.w = 0x400;
        rect.y = 0;
        rect.x = 0;
        rect.h = 0x200;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
    }
    PutDispEnv(&frame->disp);
    if (clear) {
        SetDispMask(1);
    }
    VSyncCallback(func_80099C0C);
    DrawSyncCallback(func_80099B34);
}

void func_800992B8(void)
{
    D_800DE84C = 0;
    D_800DE968 = 0;
    D_800DE960 = 0;
    ResetGraph(3);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_800992E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_800993E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099664);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_8009978C);
#else
/* What is left: one instruction scheduled differently. */
void func_8009978C(u32 *pixels)
{
    RECT rect;

    DrawSync(0);
    VSync(0);
    rect.x = 0;
    rect.y = D_800E0B28[1 - D_800DE84C].draw.clip.y;
    rect.w = 320;
    rect.h = 240;
    LoadImage(&rect, pixels);
    DrawSync(0);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099834);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099994);
#else
/* What is left: the colour mask is loaded after the packet pointer. */
/* Adds a filled rectangle to the list being drawn. */
void func_80099994(s32 position, s32 size, s32 color)
{
    u32 *packet;

    packet = (u32 *)SCRATCH->nextPrim;
    packet[0] = 0x03000000;
    packet[1] = (color & 0xFFFFFF) | 0x60000000;
    packet[2] = position;
    packet[3] = size;
    D_800DE864 = packet;
    D_800DE860 = packet;
    SCRATCH->nextPrim = (u8 *)(packet + 4);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_800999E0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099A84);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099B34);

void func_80099C0C(void)
{
    if (D_800DE960 != NULL) {
        PutDispEnv(D_800DE960);
        D_800DE960 = NULL;
    }
    func_8009A9D4();
}
