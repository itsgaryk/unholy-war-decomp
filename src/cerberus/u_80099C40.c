#include "common.h"
#include "u_80099C40.h"
#include "system_scratch.h"
#include "sdk.h"
#include "u_8009D6A8.h"

void func_80099C40(void)
{
    InitPAD((char *)&D_80117890[0], sizeof(PadBuffer), (char *)&D_80117890[1], sizeof(PadBuffer));
    StartPAD();
    ChangeClearPAD(0);
}

void func_80099C80(void)
{
    StopPAD();
}

/* Returns the buttons held on a controller, with analog stick directions in the top half. */
s32 func_80099CA0(s32 port)
{
    PadBuffer *pad;
    s32 leftX;
    s32 leftY;

    pad = &D_80117890[port];
    if (pad->status != 0xFF) {
        D_800DDD20[port] = 0;
        switch (pad->type & 0xF0) {
        case 0x40:
            return ((pad->buttons.byte[0] << 8) | pad->buttons.byte[1]) ^ 0xFFFF;
        case 0x50:
        case 0x70:
            leftX = pad->leftX;
            leftX -= 0x80;
            if (leftX < -0x20) {
                leftX = (leftX << 16) | 0x8000;
            } else if (leftX > 0x20) {
                leftX = (leftX << 16) | 0x2000;
            } else {
                leftX = 0;
            }
            leftY = pad->leftY;
            leftY -= 0x80;
            if (leftY < -0x20) {
                leftY = (leftY << 24) | 0x1000;
            } else if (leftY > 0x20) {
                leftY = (leftY << 24) | 0x4000;
            } else {
                leftY = 0;
            }
            return ((((pad->buttons.halfword & 0xFF) << 8) | (pad->buttons.halfword >> 8))
                    ^ 0xFFFF) | leftX | leftY;
        default:
            return 0;
        }
    }
    D_800DDD20[port] = 1;
    return 0;
}

s32 func_80099DEC(s32 port)
{
    return D_80117890[port].status == 0xFF;
}

s32 func_80099E18(s32 port)
{
    return func_80099CA0(port);
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80099C40", func_80099E38);
#else
/* What is left: register choice for now/step, and one more read of the timer before returning. */
/* Waits for the next step of a timed sequence. */
u32 func_80099E38(u32 now, s32 *remaining)
{
    s32 step;

    step = 4;
    *remaining -= 8;
    if (*remaining <= 0) {
        step = 5;
        *remaining += 0x1E;
    }
    step += now;
    while (SCRATCH->timerTicks < step) {
    }
    return SCRATCH->timerTicks;
}
#endif
