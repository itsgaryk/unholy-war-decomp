#include "common.h"
#include "fixed.h"
#include "scratch.h"
#include "computer_fighter.h"
#include "map_board.h"
#include "object_update.h"
#include "u_800539F8.h"
#include "random_trig.h"
#include "sfx_queue.h"
#include "draw_2d.h"

u8 g_sfxQueueCount;
u32 g_sfxFrame;
u8 g_lastSfxVoice;

/* Queues a sound effect. */
inline void QueueSfx(SfxSample *sample, SfxSample *replaces, s32 arg2, u16 arg3, u16 arg4, s32 arg5)
{
    s32 i;

    if (replaces == NULL) {
        i = g_sfxQueueCount;
    } else {
        for (i = 0; i < g_sfxQueueCount; i++) {
            if (g_sfxQueue[i].sample == replaces) {
                if (sample == replaces) {
                    return;
                }
                break;
            }
        }
    }
    if (i < SFX_QUEUE_LENGTH) {
        if (i == g_sfxQueueCount) {
            g_sfxQueueCount++;
        }
        g_sfxQueue[i].sample = sample;
        g_sfxQueue[i].replaces = replaces;
        g_sfxQueue[i].frequency = arg2;
        g_sfxQueue[i].level = arg3;
        g_sfxQueue[i].pan = arg4;
        g_sfxQueue[i].priority = arg5;
    }
}

/* Picks the voice for a new sound: the one asked for, a free one, or the oldest of no higher
 * priority. Returns -1 if there is none. */
s32 ChooseSfxVoice(u32 voice, SfxSample *sample, u32 priority)
{
    s32 i;

    if (voice >= SFX_VOICES) {
        for (voice = 0; (s32)voice < SFX_VOICES; voice++) {
            if (g_sfxVoices[voice].started < g_sfxFrame && !IsVoicePlaying(voice)
                && g_sfxSlots[voice].sample == NULL) {
                goto found;
            }
        }
        for (i = 0; i < SFX_VOICES; i++) {
            voice = g_sfxVoiceOrder[i];
            if (priority >= g_sfxVoices[voice].priority) {
                break;
            }
        }
        if (i == SFX_VOICES) {
            return -1;
        }
    }
found:
    g_sfxVoices[voice].sample = sample;
    g_sfxVoices[voice].priority = priority;
    g_sfxVoices[voice].started = g_sfxFrame;
    for (i = 0; i < SFX_VOICES - 1; i++) {
        if (g_sfxVoiceOrder[i] == voice) {
            MoveData(&g_sfxVoiceOrder[i], &g_sfxVoiceOrder[i + 1], SFX_VOICES - 1 - i);
            break;
        }
    }
    g_lastSfxVoice = voice;
    return voice;
}

/* Tells whether the voice is still playing the sample. */
s32 IsSamplePlaying(SfxSample *sample, u32 voice)
{
    s32 playing = 0;

    if (voice < SFX_VOICES && g_sfxVoices[voice].sample == sample) {
        playing = IsVoicePlaying(voice) != 0;
    }
    return playing;
}

/* How loud a sound at the position is, and its place in the stereo field (5 is the middle), both
 * for one camera or, in split screen, for the two warriors. Returns 0 if it can't be heard. */
s8 GetSfxVolumeAndPan(Vec3 *position, s32 range, s32 *level, s32 *pan)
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
        delta.x = g_cameras[0].view.to.x - position->x;
        delta.y = g_cameras[0].view.to.y - position->y;
        delta.z = g_cameras[0].view.to.z - position->z;
        delta.y = value = EstimateLength(delta.x, delta.y, delta.z);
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
        warrior = GetSideObject(side);
        if (warrior == NULL) {
            distances[side] = range + 1;
        } else {
            delta.x = warrior->position.x - position->x;
            delta.y = warrior->position.y - position->y;
            delta.z = warrior->position.z - position->z;
            distances[side] = EstimateLength(delta.x, delta.y, delta.z);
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
        angle = (g_cameras[0].view.heading - (s16)VectorAngle(-delta.z, -delta.x) + 0x400)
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
s32 PlaySfxAt(SfxSample *sample, s32 volume, s32 pan, s32 frequency, Vec3 *position, s32 range,
                  u32 voice, s32 loop, u32 priority)
{
    s32 level;
    s32 scale = volume;

    if (pan == 0) {
        if (!GetSfxVolumeAndPan(position, range, volume > 0x1000 ? &level : NULL, &pan)) {
            goto stop;
        }
        if (volume > 0x1000) {
            scale = (level * (((volume - 1) & 0xFFF) + 1)) >> 12;
            if (scale == 0) {
                goto stop;
            }
        }
    }
    level = (scale * g_sfxVolume) >> 12;
    if (level == 0) {
    stop:
        if (voice < SFX_VOICES && g_sfxVoices[voice].sample == sample) {
            KeyOffVoice(voice);
        }
        voice = -1;
        goto done;
    }
    if (volume > 0x2000) {
        pan = 5;
    }
    if (voice < SFX_VOICES && g_sfxVoices[voice].sample == sample) {
        if (IsVoicePlaying(voice)) {
            SetVoiceLevel(voice, level >> 4);
            SetVoicePan(voice, pan);
            SetVoiceFrequency(voice, frequency);
            return voice;
        }
        if (loop == 0) {
            return -1;
        }
        loop = sample->loops;
    } else if (loop != 0) {
        loop = sample->loops;
    }
    voice = ChooseSfxVoice(-1, sample, priority);
    if ((s32)voice >= 0) {
        PlaySample(sample, voice, 0, loop, frequency, level, pan);
    }
done:
    return voice;
}

/* Silences all voices and empties the queue. */
void ResetSfx(void)
{
    s32 voice;

    g_sfxQueueCount = 0;
    FillData((u8 *)g_sfxVoices, 0, sizeof(g_sfxVoices));
    for (voice = 0; voice < SFX_VOICES; voice++) {
        KeyOffVoice(voice);
        g_sfxSlots[voice].sample = NULL;
        g_sfxVoiceOrder[voice] = voice;
    }
}

/* Starts the queued sound effects, the last queued first. */
void FlushSfxQueue(void)
{
    s32 count = g_sfxQueueCount;
    s32 voice;
    s32 loop;
    SfxRequest *request;
    SfxSample *replaces;

    g_sfxQueueCount = 0;
    g_sfxFrame++;
    request = &g_sfxQueue[count];
again:
    while (--request != g_sfxQueue - 1) {
        replaces = request->replaces;
        voice = SFX_VOICES;
        loop = 0;
        if (replaces != NULL) {
            if (replaces == (SfxSample *)-1) {
                loop = request->sample->loops;
            } else {
                for (voice = 0; voice < SFX_VOICES; voice++) {
                    if (g_sfxVoices[voice].sample == request->replaces) {
                        if (g_sfxVoices[voice].sample == request->sample
                            && g_sfxFrame - g_sfxVoices[voice].started < 60 && IsVoicePlaying(voice)) {
                            goto again;
                        }
                        break;
                    }
                }
            }
        }
        voice = ChooseSfxVoice(voice, request->sample, request->priority);
        if (voice >= 0) {
            PlaySample(request->sample, voice, 0, loop, request->frequency, request->level, request->pan);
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
void QueueBankSfx(SfxBank *bank, s32 program)
{
    QueueSfx(BankSample(bank, program), NULL, 0, g_sfxVolume, 0, 3);
}
