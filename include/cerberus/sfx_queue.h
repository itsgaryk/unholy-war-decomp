#ifndef SFX_QUEUE_H
#define SFX_QUEUE_H

#include "object.h"
#include "types.h"
#include "u_8005CCB0.h"

#define SFX_QUEUE_LENGTH 8

/* A sound effect waiting to be started. */
typedef struct {
    SfxSample *sample;
    SfxSample *replaces; /* the queued sound this one takes the place of, if any */
    s32 frequency;
    u16 level;
    u16 pan;
    s32 priority;
} SfxRequest;

extern SfxRequest g_sfxQueue[SFX_QUEUE_LENGTH];
extern u8 g_sfxQueueCount;    /* number of requests waiting */
extern u32 g_sfxFrame;   /* counts up, to tell how old a voice is */
extern u8 g_sfxVoiceOrder[8]; /* the voices, the least recently used first */
extern u8 g_lastSfxVoice;    /* the last element of g_sfxVoiceOrder */

void QueueSfx(SfxSample *sample, SfxSample *replaces, s32 arg2, u16 arg3, u16 arg4, s32 arg5);
s32 ChooseSfxVoice(u32 voice, SfxSample *sample, u32 priority);
s8 GetSfxVolumeAndPan(Vec3 *position, s32 range, s32 *level, s32 *pan);
s32 IsSamplePlaying(SfxSample *sample, u32 voice);
void StartSample(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency, s32 level, u16 pan);
s32 PlaySfxAt(SfxSample *sample, s32 volume, s32 pan, s32 frequency, Vec3 *position, s32 range,
                  u32 voice, s32 loop, u32 priority);
void ResetSfx(void);
void FlushSfxQueue(void);
void QueueBankSfx(SfxBank *bank, s32 program);

/* The same steps as StartSample. */
static __inline__ void PlaySample(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency,
                                  s32 level, u16 pan)
{
    level >>= 4;
    if (frequency == 0) {
        frequency = sample->frequency;
    }
    if (pan-- == 0) {
        pan = 4;
    }
    SetVoiceLevel(voice, level);
    SetVoicePan(voice, pan);
    SetVoiceFrequency(voice, frequency);
    KeyOnVoice(voice, sample, sample->loops, arg2, arg3);
}

#endif
