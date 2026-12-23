#ifndef SYSTEM_SDK_H
#define SYSTEM_SDK_H

#include "sdk.h"

/* PSY-Q 4.2 declarations used by the system code that are not in sdk.h yet. */

/* libapi */
#define RCntCNT2 0xF2000002
#define EvSpINT 0x0002
#define EvMdINTR 0x1000
#define RCntMdINTR 0x1000

s32 OpenEvent(u32 desc, s32 spec, s32 mode, s32 (*func)(void));
s32 CloseEvent(s32 event);
s32 EnableEvent(s32 event);
s32 DisableEvent(s32 event);
s32 SetRCnt(u32 spec, u16 target, s32 mode);
s32 StartRCnt(u32 spec);
s32 StopRCnt(u32 spec);
void ChangeClearPAD(s32 value);

/* libpad */
void InitPAD(u8 *buf1, s32 len1, u8 *buf2, s32 len2);
s32 StartPAD(void);
void StopPAD(void);

#endif
