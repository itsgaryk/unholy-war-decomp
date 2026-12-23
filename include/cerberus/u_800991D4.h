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
        D_800DE934 = (last);             \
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

extern FrameBuffer D_800E0B28[2];
extern s16 D_800DE95C;
extern s32 D_800DE900;
extern s32 D_800DE854[];
extern u32 *D_800DE934;
extern u32 *D_800DE964;
extern s32 D_800DE908;
extern s32 D_800DE96C;
extern u32 *D_800DE860;
extern u32 *D_800DE864;

void func_800992E4(void);
void func_800993E4(void);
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
