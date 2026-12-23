#include "common.h"
#include "u_8005CCB0.h"
#include "sfx_queue.h"
#include "object_update.h"
#include "scratch.h"
#include "draw_2d.h"
#include "u_80034748.h"
#include "pad.h"
#include "package_file.h"

static inline SfxSample *SfxBankSample(SfxBank *bank, s32 program)
{
    if (bank == NULL) {
        return NULL;
    }
    if (program < bank->count) {
        return &bank->samples[program];
    }
    return &bank->samples[0];
}

static inline s8 IsSfxPlaying(SfxSample *sample, u32 voice)
{
    s32 playing;

    playing = 0;
    if (voice < SFX_VOICES) {
        if (g_sfxVoices[voice].sample == sample) {
            playing = IsVoicePlaying(voice) != 0;
        }
    }
    return playing;
}

void StopAllSfx(void)
{
    s32 voice;

    for (voice = 0; voice < SFX_VOICES; voice++) {
        KeyOffVoice(voice);
    }
}

/* Starts again whatever the voices were playing. */
void ResumeSfx(void)
{
    s32 voice;
    SfxSlot *slot;

    for (voice = 0; voice < SFX_VOICES; voice++) {
        slot = &g_sfxSlots[voice];
        if (slot->sample != NULL) {
            SetVoiceLevel(voice, slot->level);
            SetVoiceFrequency(voice, slot->frequency);
            KeyOnVoice(voice, slot->sample, slot->sample->loops, 0, slot->sample->loops);
        }
    }
}

void SetSfxPitch(SfxBank *bank, s32 program, u32 voice, s32 ratio)
{
    SfxSample *sample;
    s32 frequency;

    if (voice != -1) {
        sample = SfxBankSample(bank, program);
        if (IsSfxPlaying(sample, voice)) {
            frequency = (ratio * sample->frequency) >> 12;
            SetVoiceFrequency(voice, frequency);
            g_sfxSlots[voice].frequency = frequency;
        }
    }
}

void SetSfxVolume(SfxBank *bank, s32 program, u32 voice, s32 volume)
{
    SfxSample *sample;
    s32 level;

    if (voice != -1) {
        if (bank != NULL) {
            if (program < bank->count) {
                sample = &bank->samples[program];
            } else {
                sample = &bank->samples[0];
            }
        } else {
            sample = NULL;
        }
        if (IsSfxPlaying(sample, voice)) {
            level = (g_sfxVolume * volume) >> 16;
            SetVoiceLevel(voice, level);
            g_sfxSlots[voice].level = level;
        }
    }
}

/* Starts a sound of a bank on any voice and returns the voice, or -1 if there is none. */
s32 StartBankSfx(SfxBank *bank, s32 program, s32 volume, s32 frequency)
{
    SfxSample *sample;
    s32 voice;

    if (bank != NULL) {
        if (program < bank->count) {
            sample = &bank->samples[program];
        } else {
            sample = &bank->samples[0];
        }
    } else {
        sample = NULL;
    }
    voice = ChooseSfxVoice(-1, sample, 3);
    if (voice != -1) {
        if (volume == -1) {
            volume = g_sfxVolume;
        }
        if (frequency == -1) {
            frequency = sample->frequency;
        }
        PlaySample(sample, voice, 0, sample->loops, frequency, volume, 0);
        g_sfxSlots[voice].frequency = frequency;
        g_sfxSlots[voice].level = volume >> 4;
        g_sfxSlots[voice].sample = sample;
    }
    return voice;
}

/* Forgets a sample on a voice, stopping the voice if it is still playing it. */
void StopSfx(SfxBank *bank, s32 program, u32 voice)
{
    SfxSample *sample;

    if (voice != -1) {
        sample = SfxBankSample(bank, program);
        if (IsSfxPlaying(sample, voice)) {
            KeyOffVoice(voice);
        }
        if (g_sfxSlots[voice].sample == sample) {
            g_sfxSlots[voice].sample = NULL;
        }
    }
}

/* Reads both controllers. */
void ReadControllers(void)
{
    s32 flags;

    g_lastPadUnplugged[0] = g_padUnplugged[0];
    g_lastPadUnplugged[1] = g_padUnplugged[1];
    g_lastPadButtons[0] = g_padButtons[0];
    g_lastPadButtons[1] = g_padButtons[1];
    g_padButtons[0] = GetPadButtons(0);
    g_padButtons[1] = GetPadButtons(1);
    g_lastPlayerButtons[0] = g_playerButtons[0];
    g_lastPlayerButtons[1] = g_playerButtons[1];
    flags = g_flags & 0xC;
    if (flags == 0) {
        g_playerButtons[1] = g_padButtons[1];
        g_playerButtons[0] = g_padButtons[0];
    } else if (flags == 0xC) {
        g_playerButtons[0] = ReadComputerInput(0);
        g_playerButtons[1] = ReadComputerInput(1);
    } else if (g_flags & 4) {
        g_playerButtons[0] = ReadComputerInput(0);
        g_playerButtons[1] = g_padButtons[0];
    } else {
        g_playerButtons[0] = g_padButtons[0];
        g_playerButtons[1] = ReadComputerInput(1);
    }
}

/* Lets a hidden object go once its last part is done. */
s8 func_8005D2F0(Object *object, s32 arg1)
{
    if (object->nodeFlags & NODE_HIDDEN) {
        if (!(object->flags & 0x800)) {
            object->flags |= 0x1000;
            object->nodeFlags &= ~NODE_HIDDEN;
        }
    }
#ifdef PORT
    /* BUG: without the count. On the console, the register still holds arg1. */
    return MatchEvents(&object->velocity.z, arg1);
#else
    return MatchEvents(&object->velocity.z);
#endif
}

#define EVENTS(object) ((EventTrigger *)&(object)->velocity.z)

/* Shows, hides or animates an object once the conditions of its events are met. */
void UpdateEventObject(Object *object)
{
    s32 flags = object->flags;
    s32 i;

    object->flags = flags & 0xFF87EFFF;
    if ((object->nodeFlags & NODE_HIDDEN) && !(flags & 0x800)) {
        object->flags |= 0x1000;
        object->nodeFlags &= ~NODE_HIDDEN;
    }
    if (MatchEvents(&object->velocity.z, 3)) {
        for (i = 0; i < 3; i++) {
            if (EVENTS(object)[i].condition) {
                switch (EVENTS(object)[i].action) {
                case 3:
                    object->flags = (object->flags | 0x800) & ~0x420C;
                    object->nodeFlags |= NODE_HIDDEN;
                    break;
                case 4:
                    object->flags |= 0x1000;
                    object->nodeFlags &= ~NODE_HIDDEN;
                    break;
                case 1:
                    if ((object->flags & 0x24000) != 0x4000) {
                    if (object->flags & 0x44000) {
                        object->flags &= ~0x40000;
                    } else {
                        object->flags |= 0x100004;
                    }
                    object->flags = (object->flags & ~0x20000) | 0x4000;
                    }
                    break;
                case 2:
                    if ((object->flags & 0x24000) != 0x24000) {
                    if (object->flags & 0x44000) {
                        object->flags &= ~0x40000;
                    } else {
                        object->flags |= 0x200200;
                    }
                    object->flags |= 0x24000;
                    }
                    break;
                case 5:
                    if (object->flags & 0x4000) {
                        object->flags = (object->flags & ~0x4000) | 0x40000;
                    }
                    break;
                case 6:
                    object->flags = (object->flags | 0x4000) & ~0x40000;
                    break;
                case 9:
                    object->flags |= 0xA0000;
                    break;
                case 7:
                    object->flags = (object->flags & ~0x20000) | 0x80000;
                    break;
                case 8:
                    object->flags = (object->flags | 0x400) & 0xFFC1BFFF;
                    return;
                case 10:
                    return;
                }
            }
        }
    }
    if (object->flags & 0x84000) {
        if (object->flags & 0x4000) {
            object->flags |= 0x400000;
        }
        StepObjectAnim(object, (object->flags & 0x20000) ? -1 : 1);
    }
}

#define COUNTER(object) ((CounterTrigger *)&(object)->velocity.z)

/* Changes one of the counters when its condition is met, or shows and hides itself by one. */
void UpdateCounterObject(Object *object)
{
    s32 flags = object->flags;
    s32 met;
    s32 count;

    object->flags = flags & 0xFFBFEFFF;
    if (COUNTER(object)->condition == 0) {
        if (COUNTER(object)->change == 0) {
            met = g_counters[object->controlIndex] == COUNTER(object)->value;
        } else if (COUNTER(object)->change < 0) {
            met = g_counters[object->controlIndex] < COUNTER(object)->value;
        } else {
            met = g_counters[object->controlIndex] > COUNTER(object)->value;
        }
        if (met) {
            if (object->nodeFlags & NODE_HIDDEN) {
                object->flags |= 0x1000;
                object->nodeFlags &= ~NODE_HIDDEN;
            }
        } else if (!(object->nodeFlags & NODE_HIDDEN)) {
            object->flags = (object->flags | 0x800) & ~0x420C;
            object->nodeFlags |= NODE_HIDDEN;
        }
    } else {
        if ((object->nodeFlags & NODE_HIDDEN) && !(flags & 0x800)) {
            object->flags |= 0x1000;
            object->nodeFlags &= ~NODE_HIDDEN;
        }
        if (MatchEvents(&object->velocity.z, 1)) {
            if (COUNTER(object)->change == 0) {
                count = COUNTER(object)->value;
            } else {
                count = g_counters[object->controlIndex] + COUNTER(object)->value;
                if (count < 0) {
                    count = 0;
                } else if (count > 99) {
                    count = 99;
                }
            }
            g_counters[object->controlIndex] = count;
        }
    }
    if (object->flags & 0x84000) {
        if (object->flags & 0x4000) {
            object->flags |= 0x400000;
        }
        StepObjectAnim(object, (object->flags & 0x20000) ? -1 : 1);
    }
}

s32 InstallObjectHandlers(void)
{
    func_80034750();
    SetViewRect(0, 0, 320, 240);
    D_8011D668 = ReturnZeroHandler;
    g_hitHandlers[0] = ReturnZeroHandler;
    g_controlHandlers = DoNothingHandler;
    g_overrideHandlers[0] = DoNothingHandler;
    g_updateHandlers[0] = DoNothingHandler;
    D_80124704 = FadeOutObject;
    D_801246E8 = func_8005DC6C;
    D_801246EC = UpdateEventObject;
    D_801246F4 = UpdateAttachedEffect;
    D_801246F8 = UpdateCounterObject;
    return 1;
}

void func_8005D8BC(void)
{
    func_80034748();
}

void func_8005D8DC(void)
{
    u8 *bank;

    g_fileData = ReadPackageFile(28, g_loadBuffer + 0x8F000, 1);
    ReadPackageFile(29, g_loadBuffer, 1);
    LoadVramArea(g_loadBuffer + GetFileOffset(0), 0, 1);
    SetSoundBankSlot(0);
    bank = g_loadBuffer + GetFileOffset(1);
    TransferSamples(bank, GetFileSize(1));
    while (!IsSampleTransferDone()) {
    }
    g_nextFile = 0;
    g_fileTable = (PkgEntry *)(g_loadBuffer + 0x8F000);
    func_8004020C();
    g_titleSounds = RelocateSfxBank((SfxBank *)(g_fileData + GetFileOffset(g_nextFile)));
    InitFighterFiles();
    InitSummonHandlers();
    InitShotHandlers();
}

/* Name guessed. */
void LoadCommonFiles(void)
{
    u8 *bank;

    g_fileData = ReadPackageFile(0, g_loadBuffer + 0x90800, 1);
    ReadPackageFile(1, g_loadBuffer, 1);
    LoadVramArea(g_loadBuffer + GetFileOffset(0), 1, 1);
    SetSoundBankSlot(1);
    bank = g_loadBuffer + GetFileOffset(1);
    TransferSamples(bank, GetFileSize(1));
    while (!IsSampleTransferDone()) {
    }
    g_nextFile = 0;
    g_fileTable = (PkgEntry *)(g_loadBuffer + 0x90800);
    func_800402C4();
    g_menuSounds = RelocateSfxBank((SfxBank *)(g_fileData + GetFileOffset(g_nextFile)));
}

void func_8005DB14(void)
{
    UnloadFighters();
    FREE_SOUNDS(g_titleSounds);
    func_8004029C();
}

/* Name guessed. */
void FreeCommonFiles(void)
{
    FREE_SOUNDS(g_menuSounds);
    func_80040340();
}

void DoNothingHandler(void)
{
}

/* Fades an object's colour towards black and removes it when its timer runs out. */
void FadeOutObject(Object *object)
{
    s32 level;

    if (object->flags & 0x1000000) {
        FadeAwayObject(object, 0);
        return;
    }
    if (--object->timer == 0) {
        object->updateIndex = 0;
        object->nodeFlags |= NODE_DELETE;
        return;
    }
    level = ((object->red << 12) - (object->red << 12) / object->timer) >> 12;
    *(u32 *)&object->red = ((level & 0xFF) << 16) | ((level & 0xFF) << 8) | level;
}

s32 ReturnZeroHandler(void)
{
    return 0;
}

void func_8005DC6C(Object *object)
{
    s32 flags = object->flags;

    if (flags & 0x84000) {
        if (flags & 0x4000) {
            object->flags = flags | 0x400000;
        }
        if (object->flags & 0x20000) {
            StepObjectAnim(object, -1);
        } else {
            StepObjectAnim(object, 1);
        }
    }
}

/* Keeps an effect's state in step with the object it belongs to. */
void UpdateAttachedEffect(Object *object)
{
    Object *owner = *(Object **)&object->velocity.z;

    if ((object->nodeFlags & NODE_HIDDEN) && !(owner->flags & 0x800)) {
        object->flags |= 0x1000;
        object->nodeFlags &= ~NODE_HIDDEN;
        return;
    }
    if (owner->flags & 0x480000) {
        if (owner->flags & 0x100000) {
            object->flags |= 4;
        } else if (owner->flags & 0x200000) {
            object->flags |= 0x200;
        }
        object->flags |= 0x4000;
        StepObjectAnim(object, (owner->flags & 0x20000) ? -1 : 1);
        if ((owner->flags & 0x404000) == 0x400000 && (object->flags & 0x4000)) {
            owner->flags |= 0x4000;
        }
    }
}

/* Name guessed. */
void LoadSurfaceEffects(void)
{
    s32 i;
    Object *object;

    for (i = 0; i < 3; i++) {
        if (g_sceneData->slots[i].source != NULL) {
            object = LoadNextObject();
            g_sceneData->slots[i].source = object;
            object->flags |= 0x2000000;
        }
    }
}

/* Now and then drops a new object where this one is, facing backwards. */
/* Name guessed. */
void DropSurfaceEffect(Object *object)
{
    s32 surface;
    Object *drop;

    if (object->ground != NULL) {
        surface = func_800363F8(object->ground, object->groundIndex) - 1;
        if (surface >= 0
            && ((object->flags & 0x40)
                || g_time % (g_sceneData->slots[surface].period + 1) == 0)) {
            drop = CloneDisplayObject(g_sceneData->slots[surface].source);
            if (drop != NULL) {
                drop->position = object->position;
                MakeRotationY(&drop->rotation, object->heading + 0x800);
                drop->lastPosition = drop->position;
                drop->unk74 = drop->unk76 = drop->unk78 = drop->unk7A = 0x180;
            }
        }
    }
}
