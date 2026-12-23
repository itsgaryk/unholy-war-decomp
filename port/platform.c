/*
 * libetc and libapi: time, controllers, callbacks, events. DECOMP-301 owns this file with host_*.c
 * and disc.c.
 *
 * The console counted ticks and blanks in interrupts. Here they are counted only when the game waits
 * or asks for something, so nothing changes under its hands.
 */
#include "port.h"
#include "host.h"
#include "sdk.h"
#include "scratch.h"

#define SECOND 1000000
/* Timer 2 counts at an eighth of the processor's clock of 33.8688 MHz. */
#define TIMER_RATE 4233600
/* 59.94 pictures a second */
#define BLANK_TIME 16683

/* After a longer stop, as when the window is dragged, the time that is lost is not made up. */
#define MOST_TICKS_DUE 64
#define MOST_BLANKS_DUE 30

/* What the fixed clock adds: a whole tick where the game only waits, little where it works. */
#define FIXED_WAIT 7810
#define FIXED_UPDATE 50

static u64 g_fixedTime;

static s32 (*g_timerHandler)();
static s32 g_timerRunning;
static u32 g_timerTarget = 0xFFFF;
static u64 g_timerStart;
static u64 g_timerTicks; /* already counted since then */
static u32 g_totalTicks; /* for --stop-after */

static void (*g_blankHandler)(void);
static u32 g_blanks;

static char *g_padBuffer[2];
static s32 g_padRunning;

u64 Port_GetTime(void)
{
    return g_options.fixedClock ? g_fixedTime : Host_GetTime();
}

/* Fills the buffers as the console's driver did: see PadBuffer in pad.h. */
static void UpdatePads(void)
{
    s32 port;

    for (port = 0; port < 2; port++) {
        u8 *buffer = (u8 *)g_padBuffer[port];
        HostPad pad;

        if (buffer == NULL) {
            continue;
        }
        if (!g_padRunning || !Host_GetPad(port, &pad)) {
            buffer[0] = 0xFF;
            continue;
        }
        buffer[0] = 0;
        buffer[1] = pad.analog ? 0x73 : 0x41; /* with sticks, or buttons only */
        buffer[2] = ~(pad.buttons >> 8);
        buffer[3] = ~pad.buttons;
        if (pad.analog) {
            buffer[4] = pad.rightX;
            buffer[5] = pad.rightY;
            buffer[6] = pad.leftX;
            buffer[7] = pad.leftY;
        }
    }
}

/* Does what is due. Handlers of the game may call back into here, which then does nothing. */
static void RunDueEvents(void)
{
    static s32 busy;
    u64 now = Port_GetTime();

    if (busy) {
        return;
    }
    busy = 1;
    Host_PollEvents();
    if (g_timerRunning) {
        u64 ticks = (now - g_timerStart) * TIMER_RATE / SECOND / g_timerTarget;

        if (ticks - g_timerTicks > MOST_TICKS_DUE) {
            g_timerTicks = ticks - MOST_TICKS_DUE;
        }
        while (g_timerTicks < ticks) {
            g_timerTicks++;
            if (g_timerHandler != NULL) {
                g_timerHandler();
            }
            if (++g_totalTicks == g_options.stopAfter) {
                Port_Log("stopped after %u ticks, memory %08x", g_totalTicks, Memory_GetChecksum());
                Port_Exit();
            }
        }
    }
    Gpu_Update();
    if (now / BLANK_TIME - g_blanks > MOST_BLANKS_DUE) {
        g_blanks = now / BLANK_TIME - MOST_BLANKS_DUE;
    }
    while (g_blanks < now / BLANK_TIME) {
        g_blanks++;
        UpdatePads();
        if (g_blankHandler != NULL) {
            g_blankHandler();
        }
    }
    Disc_Update();
    Mixer_Update();
    busy = 0;
}

void Port_Wait(void)
{
    if (g_options.fixedClock) {
        g_fixedTime += FIXED_WAIT;
    } else {
        Host_Sleep(500);
    }
    RunDueEvents();
}

void Port_Update(void)
{
    if (g_options.fixedClock) {
        g_fixedTime += FIXED_UPDATE;
    }
    RunDueEvents();
}

/* Events: the game has only the one of timer 2. */

s32 OpenEvent(u32 desc, s32 spec, s32 mode, s32 (*func)())
{
    if (desc == RCntCNT2) {
        g_timerHandler = func;
    }
    return 1;
}

s32 CloseEvent(s32 event)
{
    g_timerHandler = NULL;
    return 1;
}

s32 EnableEvent(s32 event)
{
    return 1;
}

s32 DisableEvent(s32 event)
{
    return 1;
}

s32 SetRCnt(u32 spec, u16 target, s32 mode)
{
    if (spec == RCntCNT2) {
        g_timerTarget = target;
    }
    return 1;
}

s32 StartRCnt(u32 spec)
{
    if (spec == RCntCNT2) {
        g_timerRunning = 1;
        g_timerStart = Port_GetTime();
        g_timerTicks = 0;
    }
    return 1;
}

s32 StopRCnt(u32 spec)
{
    if (spec == RCntCNT2) {
        g_timerRunning = 0;
    }
    return 1;
}

s32 GetRCnt(u32 spec)
{
    if (spec != RCntCNT2 || !g_timerRunning) {
        return 0;
    }
    return (Port_GetTime() - g_timerStart) * TIMER_RATE / SECOND % g_timerTarget;
}

/* The blank between two pictures */

s32 VSync(s32 mode)
{
    static u32 last;
    u32 until;

    if (mode < 0) {
        Port_Update();
        return g_blanks;
    }
    if (mode != 1) {
        until = mode == 0 ? g_blanks + 1 : last + mode;
        while ((s32)(g_blanks - until) < 0) {
            Port_Wait();
        }
        last = g_blanks;
    }
    return 0; /* the lines since the last call, which the game doesn't use */
}

s32 VSyncCallback(void (*func)(void))
{
    g_blankHandler = func;
    return 0;
}

s32 ResetCallback(void)
{
    g_blankHandler = NULL;
    return 0;
}

s32 StopCallback(void)
{
    g_blankHandler = NULL;
    return 0;
}

/* Controllers */

s32 InitPAD(char *bufA, s32 lenA, char *bufB, s32 lenB)
{
    g_padBuffer[0] = bufA;
    g_padBuffer[1] = bufB;
    return 1;
}

s32 StartPAD(void)
{
    g_padRunning = 1;
    UpdatePads();
    return 1;
}

void StopPAD(void)
{
    g_padRunning = 0;
}

/* These have nothing to do here. */

void ChangeClearPAD(s32 val)
{
}

void _96_remove(void)
{
}

s32 EnterCriticalSection(void)
{
    return 1;
}

void ExitCriticalSection(void)
{
}

void FlushCache(void)
{
}
