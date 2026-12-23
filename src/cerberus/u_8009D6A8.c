#include "common.h"
#include "u_8009D6A8.h"
#include "system_scratch.h"
#include "system_sdk.h"
#include "u_800991D4.h"

s32 D_800DE88C;

void func_8009D6A8(void)
{
    EnterCriticalSection();
    D_800DE88C = OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, func_8009F800);
    EnableEvent(D_800DE88C);
    SetRCnt(RCntCNT2, 0x8126, RCntMdINTR);
    StartRCnt(RCntCNT2);
    ExitCriticalSection();
    SCRATCH->timerTicks = 0;
}

void func_8009D724(void)
{
    EnterCriticalSection();
    StopRCnt(RCntCNT2);
    DisableEvent(D_800DE88C);
    CloseEvent(D_800DE88C);
    ExitCriticalSection();
}

void func_8009D770(void)
{
    D_800DE96C = 0;
    D_800DE95C = 0;
    SCRATCH->timerDeadline = D_800DE908;
}
