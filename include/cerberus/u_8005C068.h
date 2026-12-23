#ifndef U_8005C068_H
#define U_8005C068_H

#include "object.h"
#include "types.h"
#include "u_8005CCB0.h"

#define SFX_QUEUE_LENGTH 8

/* A sound effect waiting to be started. */
typedef struct {
    SfxSample *sample;
    SfxSample *replaces; /* the queued sound this one takes the place of, if any */
    s32 unk8;
    u16 unkC;
    u16 unkE;
    s32 unk10;
} SfxRequest;

extern SfxRequest D_800E04F4[SFX_QUEUE_LENGTH];
extern u8 D_800DE78C;    /* number of requests waiting */
extern u32 D_800DE788;   /* counts up, to tell how old a voice is */
extern u8 D_800DDD28[8]; /* the voices, the least recently used first */
extern u8 D_800DDD2F;    /* the last element of D_800DDD28 */

void func_8005C068(SfxSample *sample, SfxSample *replaces, s32 arg2, u16 arg3, u16 arg4, s32 arg5);
s32 func_8005C174(u32 voice, SfxSample *sample, u32 priority);
s8 func_8005C384(Vec3 *position, s32 range, s32 *level, s32 *pan);
s32 func_8005C32C(SfxSample *sample, u32 voice);
void func_8005BFA4(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency, s32 level, u16 pan);
s32 func_8005C72C(SfxSample *sample, s32 volume, s32 pan, s32 frequency, Vec3 *position, s32 range,
                  u32 voice, s32 loop, u32 priority);
void func_8005C980(void);
void func_8005CA00(void);
void func_8005CBDC(SfxBank *bank, s32 program);

/* The same steps as func_8005BFA4. */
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
    func_8009D278(voice, level);
    func_8009D188(voice, pan);
    func_8009D330(voice, frequency);
    func_8009D384(voice, sample, sample->unk6, arg2, arg3);
}

#endif
