#include "common.h"
#include "u_8005C068.h"
#include "u_80098270.h"

u8 D_800DE78C;
u32 D_800DE788;
u8 D_800DDD2F;

/* Queues a sound effect. */
inline void func_8005C068(SfxSample *sample, SfxSample *replaces, s32 arg2, u16 arg3, u16 arg4, s32 arg5)
{
    s32 i;

    if (replaces == NULL) {
        i = D_800DE78C;
    } else {
        for (i = 0; i < D_800DE78C; i++) {
            if (D_800E04F4[i].sample == replaces) {
                if (sample == replaces) {
                    return;
                }
                break;
            }
        }
    }
    if (i < SFX_QUEUE_LENGTH) {
        if (i == D_800DE78C) {
            D_800DE78C++;
        }
        D_800E04F4[i].sample = sample;
        D_800E04F4[i].replaces = replaces;
        D_800E04F4[i].unk8 = arg2;
        D_800E04F4[i].unkC = arg3;
        D_800E04F4[i].unkE = arg4;
        D_800E04F4[i].unk10 = arg5;
    }
}

/* Picks the voice for a new sound: the one asked for, a free one, or the oldest of no higher
 * priority. Returns -1 if there is none. */
s32 func_8005C174(u32 voice, SfxSample *sample, u32 priority)
{
    s32 i;

    if (voice >= SFX_VOICES) {
        for (voice = 0; (s32)voice < SFX_VOICES; voice++) {
            if (D_800E0594[voice].started < D_800DE788 && !func_8009D420(voice)
                && D_800E0494[voice].sample == NULL) {
                goto found;
            }
        }
        for (i = 0; i < SFX_VOICES; i++) {
            voice = D_800DDD28[i];
            if (priority >= D_800E0594[voice].priority) {
                break;
            }
        }
        if (i == SFX_VOICES) {
            return -1;
        }
    }
found:
    {
        u32 now = D_800DE788;

    D_800E0594[voice].sample = sample;
    D_800E0594[voice].priority = priority;
    D_800E0594[voice].started = now;
    }
    for (i = 0; i < SFX_VOICES - 1; i++) {
        if (D_800DDD28[i] == voice) {
            func_80098EF0(&D_800DDD28[i], &D_800DDD28[i + 1], SFX_VOICES - 1 - i);
            break;
        }
    }
    D_800DDD2F = voice;
    return voice;
}

/* Tells whether the voice is still playing the sample. */
s32 func_8005C32C(SfxSample *sample, u32 voice)
{
    s32 playing = 0;

    if (voice < SFX_VOICES && D_800E0594[voice].sample == sample) {
        playing = func_8009D420(voice) != 0;
    }
    return playing;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005C068", func_8005C384);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005C068", func_8005C72C);

/* Silences all voices and empties the queue. */
void func_8005C980(void)
{
    s32 voice;

    D_800DE78C = 0;
    func_80098F48((u8 *)D_800E0594, 0, sizeof(D_800E0594));
    for (voice = 0; voice < SFX_VOICES; voice++) {
        func_8009D450(voice);
        D_800E0494[voice].sample = NULL;
        D_800DDD28[voice] = voice;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005C068", func_8005CA00);
#else
/* The same steps as func_8005BFA4. */
static inline void PlaySample(SfxSample *sample, u16 voice, s32 arg2, s32 arg3, s32 frequency, u16 level, u16 pan)
{
    u16 side = pan;

    level >>= 4;
    if (frequency == 0) {
        frequency = sample->frequency;
    }
    if (side != 0) {
        side = pan - 1;
    } else {
        side = 4;
    }
    func_8009D278(voice, level);
    func_8009D188(voice, side);
    func_8009D330(voice, frequency);
    func_8009D384(voice, sample, sample->unk6, arg2, arg3);
}

/* What is left: close; the loop end pointer and the inlined sample start use other registers. */
/* Starts the queued sound effects, the last queued first. */
void func_8005CA00(void)
{
    s32 count = D_800DE78C;
    s32 voice;
    s32 loop;
    SfxRequest *request;
    SfxSample *replaces;

    D_800DE78C = 0;
    D_800DE788++;
    request = &D_800E04F4[count];
    while (--request != D_800E04F4 - 1) {
        replaces = request->replaces;
        voice = SFX_VOICES;
        loop = 0;
        if (replaces != NULL) {
            if (replaces == (SfxSample *)-1) {
                loop = request->sample->unk6;
            } else {
                for (voice = 0; voice < SFX_VOICES; voice++) {
                    if (D_800E0594[voice].sample == request->replaces) {
                        if (D_800E0594[voice].sample == request->sample
                            && D_800DE788 - D_800E0594[voice].started < 60 && func_8009D420(voice)) {
                            goto next;
                        }
                        break;
                    }
                }
            }
        }
        voice = func_8005C174(voice, request->sample, request->unk10);
        if (voice >= 0) {
            PlaySample(request->sample, voice, 0, loop, request->unk8, request->unkC, request->unkE);
        }
    next:;
    }
}
#endif

/* A bank's sample for a program, or its first one if the program is out of range. */
static inline SfxSample *BankSample(SfxBank *bank, s32 program)
{
    if (bank == NULL) {
        return NULL;
    }
    if (program < bank->count) {
        return &bank->samples[program];
    }
    return &bank->samples[0];
}

/* Queues one of a bank's samples at the effect volume. */
void func_8005CBDC(SfxBank *bank, s32 program)
{
    func_8005C068(BankSample(bank, program), NULL, 0, D_800C9FB0, 0, 3);
}
