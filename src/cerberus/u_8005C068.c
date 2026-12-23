#include "common.h"
#include "fixed.h"
#include "scratch.h"
#include "u_8002B57C.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_800539F8.h"
#include "u_8005BAE0.h"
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
    D_800E0594[voice].sample = sample;
    D_800E0594[voice].priority = priority;
    D_800E0594[voice].started = D_800DE788;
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

/* How loud a sound at the position is, and its place in the stereo field (5 is the middle), both
 * for one camera or, in split screen, for the two warriors. Returns 0 if it can't be heard. */
s8 func_8005C384(Vec3 *position, s32 range, s32 *level, s32 *pan)
{
    Vec3 delta;
    s32 distances[2];
    Object *warrior;
    s32 limit;
    s32 scale;
    s32 value;
    s32 side;
    u32 angle;

    if (g_flags & 2) {
        delta.x = D_80124764[0].view.to.x - position->x;
        delta.y = D_80124764[0].view.to.y - position->y;
        delta.z = D_80124764[0].view.to.z - position->z;
        delta.y = value = func_8003524C(delta.x, delta.y, delta.z);
        if (value < range) {
            goto inRange;
        }
        if (level == NULL) {
            goto findPan;
        }
        *level = 0;
        return 0;
    }
    for (side = 0; side < 2; side++) {
        warrior = func_800572CC(side);
        if (warrior == NULL) {
            distances[side] = range + 1;
        } else {
            delta.x = warrior->position.x - position->x;
            delta.y = warrior->position.y - position->y;
            delta.z = warrior->position.z - position->z;
            distances[side] = func_8003524C(delta.x, delta.y, delta.z);
        }
    }
    if (distances[0] > range && distances[1] > range) {
        if (level != NULL) {
            *level = 0;
            return 0;
        }
    } else {
        limit = range >> 2;
        if (level != NULL) {
            value = 0;
            for (side = 0; side < 2; side++) {
                if (distances[side] <= limit) {
                    value += 0x1000;
                } else if (distances[side] <= range) {
                    value += FixedMul(range - distances[side], 0x40000000 / (range - limit),
                                      18);
                }
            }
            *level = value >> 1;
            if (*level == 0) {
                return 0;
            }
        }
    }
    *pan = 5;
    return 1;
inRange:
    limit = range >> 2;
    if (level != NULL) {
        if (value <= limit) {
            value = 0x1000;
        } else {
            scale = 0x40000000 / (range - limit);
            value = FixedMul(range - value, scale, 18);
        }
        *level = value;
        if (value == 0) {
            return 0;
        }
    }
findPan:
    if ((u32)(delta.x + 0x20) <= 0x40 && (u32)(delta.z + 0x20) <= 0x40) {
        angle = 0x400;
    } else {
        limit = range; /* a second use of limit, which the original's registers need */
        angle = (D_80124764[0].view.heading - (s16)func_8005BD64(-delta.z, -delta.x) + 0x400)
                & 0xFFF;
        if (angle > 0x800) {
            angle = 0x1000 - angle;
        }
        if (delta.y < limit) {
            angle = ((s32)((angle - 0x400) * FixedMul(delta.y, 0x40000000 / limit, 18)) >> 12) +
                    0x400;
        }
        if (angle == 0x800) {
            angle = 0x7FF;
        }
    }
    angle = ((angle * 9) >> 11) + 1;
    *pan = angle;
    return 1;
}

/* Plays a sound that has a place, or moves on the one a voice is playing already. With no pan given,
 * the volume and pan come from the place. Returns the voice, or -1. */
s32 func_8005C72C(SfxSample *sample, s32 volume, s32 pan, s32 frequency, Vec3 *position, s32 range,
                  u32 voice, s32 loop, u32 priority)
{
    s32 level;
    s32 scale = volume;

    if (pan == 0) {
        if (!func_8005C384(position, range, volume > 0x1000 ? &level : NULL, &pan)) {
            goto stop;
        }
        if (volume > 0x1000) {
            scale = (level * (((volume - 1) & 0xFFF) + 1)) >> 12;
            if (scale == 0) {
                goto stop;
            }
        }
    }
    level = (scale * D_800C9FB0) >> 12;
    if (level == 0) {
    stop:
        if (voice < SFX_VOICES && D_800E0594[voice].sample == sample) {
            func_8009D450(voice);
        }
        voice = -1;
        goto done;
    }
    if (volume > 0x2000) {
        pan = 5;
    }
    if (voice < SFX_VOICES && D_800E0594[voice].sample == sample) {
        if (func_8009D420(voice)) {
            func_8009D278(voice, level >> 4);
            func_8009D188(voice, pan);
            func_8009D330(voice, frequency);
            return voice;
        }
        if (loop == 0) {
            return -1;
        }
        loop = sample->unk6;
    } else if (loop != 0) {
        loop = sample->unk6;
    }
    voice = func_8005C174(-1, sample, priority);
    if ((s32)voice >= 0) {
        PlaySample(sample, voice, 0, loop, frequency, level, pan);
    }
done:
    return voice;
}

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
again:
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
                            goto again;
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
    }
}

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
