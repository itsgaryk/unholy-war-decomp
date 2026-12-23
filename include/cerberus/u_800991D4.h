#ifndef U_800991D4_H
#define U_800991D4_H

#include "scratch.h"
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

/* The first word of a drawing packet: the packet after it and the number of words in this one. */
#define PACKET_TAG(next, words) (((u32)(next) & 0xFFFFFF) | ((words) << 24))

/* A packet that sets the drawing mode. */
#define SET_DRAW_MODE(packet, next, mode)       \
    do {                                        \
        (packet)[0] = PACKET_TAG(next, 1);      \
        (packet)[1] = 0xE1000000 | (mode);      \
    } while (0)

/* Remember the last packet of the list being built and where the next one goes. */
#define END_PACKETS(last, next)          \
    do {                                 \
        g_overlayLast = (last);             \
        SCRATCHPAD->nextPrim = (next);   \
    } while (0)

/* Has the packet followed by next instead. */
#define SET_NEXT(packet, next)                                                     \
    do {                                                                           \
        *(packet) = (*(packet) & 0xFF000000) | ((u32)(next) & 0xFFFFFF);           \
    } while (0)

/* The time in microseconds, about: from the ticks counted so far and the timer that makes them. */
#define GET_TIME()                                                        \
    ({                                                                    \
        s32 count_;                                                       \
                                                                          \
        do {                                                              \
            count_ = GetRCnt(RCntCNT2);                                   \
        } while (count_ < 0);                                             \
        ((u32)(count_ * 1000) >> 12) + ((SCRATCHPAD->ticks * 15625) >> 1); \
    })

extern FrameBuffer g_frameBuffers[2];
extern s16 g_overlayPage;
extern s32 D_800DE900;
extern s32 g_drawStartTimes[];
extern u32 *g_overlayLast;
extern u32 *g_lastDrawList;
extern s32 g_primitiveBuffer;
extern s32 g_overlayFirst;
extern u32 *g_backdropFirst;
extern u32 *g_backdropLast;

void BeginFrame(void);
void EndFrame(void);
void SwapAndDrawList(u32 *list);
void OnDrawDone(void);
void LoadBackground(u32 *pixels);
void ResetDisplay(void);
void AddBackdropRect(s32 position, s32 size, s32 color);
void AddBackdropBlendRect(s32 position, s32 size, s32 color);
void AddBackdropGradient(u32 position, u32 size, u32 top, u32 bottom);
void CopyShownFrame(s32 level);
void OnFrameSync(void);

#endif
