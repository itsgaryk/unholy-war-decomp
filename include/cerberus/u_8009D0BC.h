#ifndef U_8009D0BC_H
#define U_8009D0BC_H

#include "types.h"

/* The addresses in sound memory of a bank's samples. */
typedef struct {
    u32 addr;
    u16 frequency;
    u16 unk6;
} SfxSample;

typedef struct {
    s32 count;
    SfxSample samples[1];
} SfxBank;

/* Stereo balance and level of one sound effect voice, 0x1000 being full scale. */
typedef struct {
    s32 left;
    s32 right;
    s32 level;
} SfxVoice;

#define SFX_VOICES 8

/* Free a sound effect bank and forget it. */
#define FREE_SOUNDS(bank)    \
    do {                     \
        StopBankSfx(bank); \
        (bank) = NULL;       \
    } while (0)

extern u32 g_soundMemoryNext;
extern SfxVoice g_voiceVolumes[SFX_VOICES];

void func_800AC134(void); /* unnamed library function */
void SetSoundBankSlot(u32 bank);
void KeyOffSfxVoices(void);
void SetVoicePan(u16 voice, u16 pan);
void SetVoiceLevel(u16 voice, u16 level);
void SetVoiceFrequency(u16 voice, s32 frequency);
void KeyOnVoice(u16 voice, SfxSample *sample, s32 arg2, s32 arg3, s32 arg4);
s32 IsVoicePlaying(u16 channel);
void KeyOffVoice(u16 voice);
void StopBankSfx(SfxBank *bank);
SfxBank *RelocateSfxBank(SfxBank *bank);
void TransferSamples(u8 *addr, u32 size);
s8 IsSampleTransferDone(void);
void InitSound(void);
void ShutdownSound(void);

#endif
