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
extern u8 D_800DDD20[2];

void func_80099C40(void);
void func_80099C80(void);
s32 func_80099CA0(s32 port);
s32 func_80099DEC(s32 port);
void func_80099E18(s32 port);
u32 func_80099E38(u32 now, s32 *remaining);

#endif
