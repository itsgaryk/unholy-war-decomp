#include "common.h"
#include "u_8005A098.h"
#include "card_screens.h"
#include "frame.h"
#include "scratch.h"
#include "music_and_relocate.h"
#include "main_loop.h"
#include "package_file.h"

u8 g_drawBuffer; /* the buffer being drawn into */
u8 g_frameDepth;
s32 g_drawDuration;
u32 *g_backdropFirst; /* the first packet of the list */
u32 *g_backdropLast; /* the last packet of the list */
s32 g_primitiveBuffer;
DISPENV *g_pendingDisplay;
u32 *g_lastDrawList;
s32 g_drawPending;
s32 g_overlayFirst;
u32 *g_overlayLast;
s16 g_overlayPage;

/* Shows the buffer that has just been drawn and sets the frame callbacks. */
void StartDisplay(s8 clear)
{
    FrameBuffer *frame;
    RECT rect;

    frame = &g_frameBuffers[g_drawBuffer];
    g_primitiveBuffer = (s32)frame->primitives;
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
    VSyncCallback(OnFrameSync);
    DrawSyncCallback(OnDrawDone);
}

void ResetDisplay(void)
{
    g_drawBuffer = 0;
    g_drawPending = 0;
    g_pendingDisplay = 0;
    ResetGraph(3);
}

/* The first caller in a frame clears the other buffer's ordering table and starts its packet list. */
void BeginFrame(void)
{
    FrameBuffer *frame;

    if (g_frameDepth++ == 0) {
        frame = &g_frameBuffers[1 - g_drawBuffer];
        ClearOTagR(frame->orderTable, ORDER_TABLE_LENGTH);
        SCRATCHPAD->orderingTable = &frame->orderTable[1];
        SCRATCHPAD->nextPrim = frame->primitives;
        g_overlayLast = NULL;
        g_overlayFirst = 0;
        g_overlayPage = 0;
        g_backdropLast = NULL;
        g_backdropFirst = NULL;
        g_primitiveBuffer = (s32)g_frameBuffers[g_drawBuffer].primitives;
    }
}

/* The last caller in a frame ends its packet list and has the buffer drawn. */
void EndFrame(void)
{
    FrameBuffer *frame;
    u32 *first;
    u32 *last;
    u32 *table;

    if (g_frameDepth == 0 || --g_frameDepth != 0) {
        return;
    }
    if (g_drawPending != 0) {
        DrawSync(0);
    }
    if (g_pendingDisplay != NULL) {
        VSync(0);
    }
    frame = &g_frameBuffers[1 - g_drawBuffer];
    if (g_backdropFirst != NULL) {
        last = g_backdropLast;
        first = g_backdropFirst;
    } else {
        last = NULL;
        first = NULL;
    }
    if (first == NULL) {
        first = &SCRATCHPAD->orderingTable[0x7FF];
    }
    if (last != NULL) {
        *last &= 0xFF000000;
        *last |= (u32)&SCRATCHPAD->orderingTable[0x7FF] & 0xFFFFFF;
    }
    table = SCRATCHPAD->orderingTable;
    last = &table[-1];
    if (g_showDrawStats < 0) {
        char text[24];

        sprintf(text, "%u %u %u", g_updateDuration, g_drawDuration,
                (u8 *)SCRATCHPAD->nextPrim - frame->primitives);
        DrawString(0xD20014, text, 0, g_fontSheets);
    }
    if (g_overlayFirst != 0) {
        SET_NEXT(last, g_overlayFirst);
        last = g_overlayLast;
    }
    *last |= 0xFFFFFF;
    g_lastDrawList = first;
    PutDrawEnv(&frame->draw);
    g_drawPending = 1;
    g_drawStartTimes[1 - g_drawBuffer] = GET_TIME();
    DrawOTag(first);
    g_drawBuffer = 1 - g_drawBuffer;
}

/* Swaps buffers and draws the finished list, with another one linked in front of it if given. */
/* Name guessed. */
void SwapAndDrawList(u32 *list)
{
    if (g_drawPending != 0) {
        DrawSync(0);
    }
    if (g_pendingDisplay != NULL) {
        VSync(0);
    }
    g_drawBuffer = 1 - g_drawBuffer;
    PutDrawEnv(&g_frameBuffers[g_drawBuffer].draw);
    DrawOTag(g_lastDrawList);
    if (list != NULL) {
        *g_overlayLast |= 0xFFFFFF;
        DrawOTag(list);
    }
    DrawSync(0);
    VSync(0);
    PutDispEnv(&g_frameBuffers[g_drawBuffer].disp);
}

void LoadBackground(u32 *pixels)
{
    RECT rect;

    DrawSync(0);
    VSync(0);
    rect.x = 0;
    rect.y = g_frameBuffers[1 - g_drawBuffer].draw.clip.y;
    rect.w = 320;
    rect.h = 240;
    LoadImage(&rect, pixels);
    DrawSync(0);
}

/* Copies the shown picture into the buffer being drawn, darkened by how far level is below 1.0. */
void CopyShownFrame(s32 level)
{
    RECT rect;
    u32 *mode;
    u32 *tile;

    rect.x = 0;
    rect.y = g_frameBuffers[g_drawBuffer].draw.clip.y;
    rect.w = 320;
    rect.h = 240;
    MoveImage(&rect, 0, g_frameBuffers[1 - g_drawBuffer].draw.clip.y);
    if (level != 0x1000) {
        level = ((0x1000 - level) * 255) >> 12;
        level |= ((level & 0xFF) << 16) | ((level & 0xFF) << 8);
        mode = (u32 *)SCRATCHPAD->nextPrim;
        tile = mode + 2;
        SET_DRAW_MODE(mode, tile, 0x40);
        tile[0] = 0x03000000;
        tile[1] = level | 0x62000000;
        tile[2] = 0;
        tile[3] = 0x00F00140;
        g_backdropFirst = mode;
        g_backdropLast = tile;
        SCRATCHPAD->nextPrim = tile + 4;
    }
}

/* Adds a filled rectangle to the list being drawn. */
void AddBackdropRect(s32 position, s32 size, s32 color)
{
    u32 *packet;

    packet = (u32 *)SCRATCHPAD->nextPrim;
    packet[0] = 0x03000000;
    packet[1] = (color & 0xFFFFFF) | 0x60000000;
    packet[2] = position;
    packet[3] = size;
    g_backdropLast = packet;
    g_backdropFirst = packet;
    SCRATCHPAD->nextPrim = (u8 *)(packet + 4);
}

/* All but the first word of a packet that draws a filled rectangle. */
#define SET_RECT_BODY(packet, color, position, size) \
    do {                                             \
        (packet)[1] = (color);                       \
        (packet)[2] = (position);                    \
        (packet)[3] = (size);                        \
    } while (0)

/* Adds a half-transparent rectangle, after its drawing mode, to the list being built. */
void AddBackdropBlendRect(s32 position, s32 size, s32 color)
{
    u32 *mode = (u32 *)SCRATCHPAD->nextPrim;
    u32 *rect = mode + 2;
    u32 *last;
    u32 tag;

    SET_DRAW_MODE(mode, rect, 0x40);
    tag = 0x03000000;
    SET_RECT_BODY(rect, color | 0x62000000, position, size);
    last = g_backdropLast;
    rect[0] = tag;
    if (last != NULL) {
        *last &= 0xFF000000;
        *g_backdropLast |= (u32)mode & 0xFFFFFF;
    } else {
        g_backdropFirst = mode;
    }
    g_backdropLast = rect;
    SCRATCHPAD->nextPrim = rect + 4;
}

/* Starts a list with a rectangle shaded from one colour at the top to another at the bottom. */
void AddBackdropGradient(u32 position, u32 size, u32 top, u32 bottom)
{
    u32 *first = (u32 *)SCRATCHPAD->nextPrim;
    u32 *last = first + 2;
    u32 *quad = first + 4;

    SET_DRAW_MODE(first, quad, 0x200);
    SET_DRAW_MODE(last, 0, 0);
    quad[0] = PACKET_TAG(last, 8);
    quad[1] = top | 0x38000000;
    quad[2] = position;
    quad[3] = top;
    quad[4] = position + (size & 0xFFFF);
    quad[5] = bottom;
    quad[6] = position + (size & 0xFFFF0000);
    quad[7] = bottom;
    quad[8] = position + size;
    g_backdropFirst = first;
    g_backdropLast = last;
    SCRATCHPAD->nextPrim = quad + 9;
}

/* Run when drawing ends: has the finished buffer shown at the next frame and times it. */
void OnDrawDone(void)
{
    u32 now;

    if (g_drawPending != 0) {
        g_drawPending = 0;
        now = GET_TIME();
        g_pendingDisplay = &g_frameBuffers[g_drawBuffer].disp;
        g_drawDuration = now - g_drawStartTimes[g_drawBuffer];
    }
}

void OnFrameSync(void)
{
    if (g_pendingDisplay != NULL) {
        PutDispEnv(g_pendingDisplay);
        g_pendingDisplay = NULL;
    }
    UpdateMusic();
}
