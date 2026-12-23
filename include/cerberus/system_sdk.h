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

/* libspu */
typedef struct {
    s16 left;
    s16 right;
} SpuVolume;

typedef struct {
    u32 voice;
    u32 mask;
    SpuVolume volume;
    SpuVolume volmode;
    SpuVolume volumex;
    u16 pitch;
    u16 note;
    u16 sample_note;
    s16 envx;
    u32 addr;
    u32 loop_addr;
    s32 a_mode;
    s32 s_mode;
    s32 r_mode;
    u16 ar;
    u16 dr;
    u16 sr;
    u16 rr;
    u16 sl;
    u16 adsr1;
    u16 adsr2;
} SpuVoiceAttr;

typedef struct {
    u32 mask;
    s32 mode;
    SpuVolume depth;
    s32 delay;
    s32 feedback;
} SpuReverbAttr;

void SpuQuit(void);
void SpuSetKey(s32 on_off, u32 voice_bit);
void SpuSetVoiceAttr(SpuVoiceAttr *attr);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
s32 SpuSetReverbModeParam(SpuReverbAttr *attr);
s32 SpuSetTransferMode(s32 mode);
u32 SpuSetTransferStartAddr(u32 addr);
u32 SpuRead(u8 *addr, u32 size);
s32 SpuIsTransferCompleted(s32 flag);

/* libsnd */
void SsInit(void);
void SsStart(void);
void SsEnd(void);
void SsSetTableSize(char *table, s16 s_max, s16 t_max);
void SsSetTickMode(s32 tick_mode);
char SsSetReservedVoice(char voices);
void SsSetMono(void);
void SsSetStereo(void);
s16 SsSeqOpen(u32 *addr, s16 vab_id);
void SsSeqClose(s16 access_num);
void SsVabClose(s16 vab_id);
void SsSeqPlay(s16 access_num, char play_mode, s16 l_count);
void SsSeqSetVol(s16 access_num, s16 voll, s16 volr);
void SsSeqStop(s16 access_num);
void SsSeqReplay(s16 access_num);
void SsUtSetReverbDepth(s16 ldepth, s16 rdepth);
s16 SsUtSetReverbType(s16 type);
void SpuInit(void);
void SpuInitHot(void);
s32 SpuClearReverbWorkArea(s32 mode);

/* libapi */
s32 CdControlF(u8 com, u8 *param);
void GsSetProjection(void);
void _96_remove(void);
void func_800AC134(void); /* unnamed library call */

/* libpad */
void InitPAD(u8 *buf1, s32 len1, u8 *buf2, s32 len2);
s32 StartPAD(void);
void StopPAD(void);

#endif
