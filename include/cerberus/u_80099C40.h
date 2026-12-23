#ifndef U_80099C40_H
#define U_80099C40_H

#include "types.h"

/* One controller port's receive buffer, filled by the pad driver. */
typedef struct {
    u8 status;
    u8 type;
    union {
        u16 halfword;
        u8 byte[2];
    } buttons;
    u8 rightX;
    u8 rightY;
    u8 leftX;
    u8 leftY;
    u8 unk8[26];
} PadBuffer;

extern PadBuffer g_padBuffers[2];
extern s8 g_padUnplugged[2]; /* no controller there */

void InitControllers(void);
void StopControllers(void);
s32 ReadPad(s32 port);
s32 IsPadUnplugged(s32 port);
s32 GetPadButtons(s32 port);

/* Bits of the buttons that GetPadButtons returns. */
#define PAD_TRIANGLE 0x10
#define PAD_CIRCLE 0x20
#define PAD_CROSS 0x40
#define PAD_SQUARE 0x80
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
u32 WaitTimedStep(u32 now, s32 *remaining);

#endif
