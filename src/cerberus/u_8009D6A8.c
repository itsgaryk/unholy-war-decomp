#include "common.h"
#include "u_8009D6A8.h"
#include "scratch.h"
#include "sdk.h"
#include "u_800991D4.h"

s32 g_timerEvent;

void StartTimer(void)
{
    EnterCriticalSection();
    g_timerEvent = OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, func_8009F800);
    EnableEvent(g_timerEvent);
    SetRCnt(RCntCNT2, 0x8126, RCntMdINTR);
    StartRCnt(RCntCNT2);
    ExitCriticalSection();
    g_scratch.ticks = 0;
}

void StopTimer(void)
{
    EnterCriticalSection();
    StopRCnt(RCntCNT2);
    DisableEvent(g_timerEvent);
    CloseEvent(g_timerEvent);
    ExitCriticalSection();
}

void ResetOverlayList(void)
{
    g_overlayFirst = 0;
    g_overlayPage = 0;
    g_scratch.nextPrim = (u8 *)g_primitiveBuffer;
}
