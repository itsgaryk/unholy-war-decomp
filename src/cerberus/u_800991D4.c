#include "common.h"
#include "u_800991D4.h"
#include "scratch.h"
#include "u_8009A3DC.h"
#include "u_8009CC78.h"

u8 D_800DE84C; /* the buffer being drawn into */
u8 D_800DE850;
s32 D_800DE85C;
u32 *D_800DE860; /* the first packet of the list */
u32 *D_800DE864; /* the last packet of the list */
s32 D_800DE908;
DISPENV *D_800DE960;
u32 *D_800DE964;
s32 D_800DE968;
s32 D_800DE96C;
u32 *D_800DE934;
s16 D_800DE95C;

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_800992E4);
#else
/* What is left: the lui of the ordering table offset is scheduled before the buffer index load. */
/* The first caller in a frame clears the other buffer's ordering table and starts its packet list. */
void func_800992E4(void)
{
    FrameBuffer *frame;

    if (D_800DE850++ == 0) {
        frame = &D_800E0B28[1 - D_800DE84C];
        ClearOTagR(frame->orderTable, ORDER_TABLE_LENGTH);
        SCRATCHPAD->orderingTable = &frame->orderTable[1];
        SCRATCHPAD->nextPrim = frame->primitives;
        D_800DE934 = NULL;
        D_800DE96C = 0;
        D_800DE95C = 0;
        D_800DE864 = NULL;
        D_800DE860 = NULL;
        D_800DE908 = (s32)D_800E0B28[D_800DE84C].primitives;
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_800993E4);

/* Swaps buffers and draws the finished list, with another one linked in front of it if given. */
void func_80099664(u32 *list)
{
    if (D_800DE968 != 0) {
        DrawSync(0);
    }
    if (D_800DE960 != NULL) {
        VSync(0);
    }
    D_800DE84C = 1 - D_800DE84C;
    PutDrawEnv(&D_800E0B28[D_800DE84C].draw);
    DrawOTag(D_800DE964);
    if (list != NULL) {
        *D_800DE934 |= 0xFFFFFF;
        DrawOTag(list);
    }
    DrawSync(0);
    VSync(0);
    PutDispEnv(&D_800E0B28[D_800DE84C].disp);
}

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099834);
#else
/* What is left: the original loads its packet pointer before the constants and leaves the load slot
 * empty, unlike cc1; probably assembly macros in the original. */
/* Copies the shown picture into the buffer being drawn, darkened by how far level is below 1.0. */
void func_80099834(s32 level)
{
    RECT rect;
    u32 *mode;
    u32 *tile;
    s32 shade;
    u8 gray;

    rect.x = 0;
    rect.y = D_800E0B28[D_800DE84C].draw.clip.y;
    rect.w = 320;
    rect.h = 240;
    MoveImage(&rect, 0, D_800E0B28[1 - D_800DE84C].draw.clip.y);
    if (level != 0x1000) {
        shade = ((0x1000 - level) * 255) >> 12;
        gray = shade;
        shade |= (gray << 16) | (gray << 8);
        mode = (u32 *)SCRATCHPAD->nextPrim;
        tile = mode + 2;
        mode[0] = ((u32)tile & 0xFFFFFF) | 0x01000000;
        mode[1] = 0xE1000040;
        tile[0] = 0x03000000;
        tile[1] = shade | 0x62000000;
        tile[2] = 0;
        tile[3] = 0x00F00140;
        D_800DE860 = mode;
        D_800DE864 = tile;
        SCRATCHPAD->nextPrim = tile + 4;
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099994);
#else
/* What is left: the colour mask is loaded after the packet pointer. */
/* Adds a filled rectangle to the list being drawn. */
void func_80099994(s32 position, s32 size, s32 color)
{
    u32 *packet;

    packet = (u32 *)SCRATCHPAD->nextPrim;
    packet[0] = 0x03000000;
    packet[1] = (color & 0xFFFFFF) | 0x60000000;
    packet[2] = position;
    packet[3] = size;
    D_800DE864 = packet;
    D_800DE860 = packet;
    SCRATCHPAD->nextPrim = (u8 *)(packet + 4);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_800999E0);
#else
/* What is left: the original loads its packet pointer before the constants and leaves the load slot
 * empty, unlike cc1; probably assembly macros in the original. */
/* Adds a half-transparent rectangle, after its drawing mode, to the list being built. */
void func_800999E0(s32 position, s32 size, s32 color)
{
    u32 *mode = (u32 *)SCRATCHPAD->nextPrim;
    u32 *rect = mode + 2;

    mode[0] = ((u32)rect & 0xFFFFFF) | 0x01000000;
    mode[1] = 0xE1000040;
    rect[0] = 0x03000000;
    rect[1] = color | 0x62000000;
    rect[2] = position;
    rect[3] = size;
    if (D_800DE864 != NULL) {
        *D_800DE864 &= 0xFF000000;
        *D_800DE864 |= (u32)mode & 0xFFFFFF;
    } else {
        D_800DE860 = mode;
    }
    D_800DE864 = rect;
    SCRATCHPAD->nextPrim = rect + 4;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099A84);
#else
/* What is left: the original loads its packet pointer before the constants and leaves the load slot
 * empty, unlike cc1; probably assembly macros in the original. */
/* Starts a list with a rectangle shaded from one colour at the top to another at the bottom. */
void func_80099A84(u32 position, u32 size, u32 top, u32 bottom)
{
    u32 *first = (u32 *)SCRATCHPAD->nextPrim;
    u32 *last = first + 2;
    u32 *quad = first + 4;

    first[0] = ((u32)quad & 0xFFFFFF) | 0x01000000;
    first[1] = 0xE1000200;
    last[0] = 0x01000000;
    last[1] = 0xE1000000;
    quad[0] = ((u32)last & 0xFFFFFF) | 0x08000000;
    quad[1] = top | 0x38000000;
    quad[2] = position;
    quad[3] = top;
    quad[4] = position + (size & 0xFFFF);
    quad[5] = bottom;
    quad[6] = position + (size & 0xFFFF0000);
    quad[7] = bottom;
    quad[8] = position + size;
    D_800DE860 = first;
    D_800DE864 = last;
    SCRATCHPAD->nextPrim = quad + 9;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800991D4", func_80099B34);
#else
/* What is left: one add is scheduled before the table load (same as func_8009A070). */
/* Run when drawing ends: has the finished buffer shown at the next frame and times it. */
void func_80099B34(void)
{
    s32 count;

    if (D_800DE968 != 0) {
        D_800DE968 = 0;
        do {
            count = GetRCnt(RCntCNT2);
        } while (count < 0);
        {
            u32 ticks = SCRATCHPAD->ticks;

        D_800DE960 = &D_800E0B28[D_800DE84C].disp;
        D_800DE85C = ((u32)(count * 1000) >> 12) + ((ticks * 15625) >> 1) - D_800DE854[D_800DE84C];
        }
    }
}
#endif

void func_80099C0C(void)
{
    if (D_800DE960 != NULL) {
        PutDispEnv(D_800DE960);
        D_800DE960 = NULL;
    }
    func_8009A9D4();
}
