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

extern PadBuffer D_80117890[2];
extern s8 D_800DDD20[2]; /* no controller there */

void func_80099C40(void);
void func_80099C80(void);
s32 func_80099CA0(s32 port);
s32 func_80099DEC(s32 port);
s32 func_80099E18(s32 port);

/* Bits of the buttons that func_80099E18 returns. */
#define PAD_TRIANGLE 0x10
#define PAD_CIRCLE 0x20
#define PAD_CROSS 0x40
#define PAD_SQUARE 0x80
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
u32 func_80099E38(u32 now, s32 *remaining);

#endif
