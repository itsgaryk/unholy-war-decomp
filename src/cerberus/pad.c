#include "common.h"
#include "pad.h"
#include "scratch.h"
#include "sdk.h"
#include "timer.h"

void InitControllers(void)
{
    InitPAD((char *)&g_padBuffers[0], sizeof(PadBuffer), (char *)&g_padBuffers[1], sizeof(PadBuffer));
    StartPAD();
    ChangeClearPAD(0);
}

void StopControllers(void)
{
    StopPAD();
}

/* Returns the buttons held on a controller, with analog stick directions in the top half. */
s32 ReadPad(s32 port)
{
    PadBuffer *pad;
    s32 leftX;
    s32 leftY;

    pad = &g_padBuffers[port];
    if (pad->status != 0xFF) {
        g_padUnplugged[port] = 0;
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
    g_padUnplugged[port] = 1;
    return 0;
}

s32 IsPadUnplugged(s32 port)
{
    return g_padBuffers[port].status == 0xFF;
}

s32 GetPadButtons(s32 port)
{
    return ReadPad(port);
}

/* Waits for a time and returns the time it is then. */
static __inline__ u32 WaitUntil(u32 time)
{
    while (SCRATCHPAD->ticks < time) {
        WAIT_TICK();
    }
    return SCRATCHPAD->ticks;
}

/* Waits for the next step of a timed sequence. */
u32 WaitTimedStep(u32 now, s32 *remaining)
{
    s32 step;

    step = 4;
    *remaining -= 8;
    if (*remaining <= 0) {
        step = 5;
        *remaining += 0x1E;
    }
    WaitUntil(now + step);
    return SCRATCHPAD->ticks;
}
