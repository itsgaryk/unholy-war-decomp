#include "common.h"
#include "u_8005CCB0.h"
#include "u_8005C068.h"
#include "u_8004D55C.h"
#include "scratch.h"
#include "u_80098270.h"
#include "u_80034748.h"
#include "u_80099C40.h"
#include "u_8009CC78.h"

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
        if (D_800E0594[voice].sample == sample) {
            playing = func_8009D420(voice) != 0;
        }
    }
    return playing;
}

void func_8005CCB0(void)
{
    s32 voice;

    for (voice = 0; voice < SFX_VOICES; voice++) {
        func_8009D450(voice);
    }
}

/* Starts again whatever the voices were playing. */
void func_8005CCEC(void)
{
    s32 voice;
    SfxSlot *slot;

    for (voice = 0; voice < SFX_VOICES; voice++) {
        slot = &D_800E0494[voice];
        if (slot->sample != NULL) {
            func_8009D278(voice, slot->level);
            func_8009D330(voice, slot->frequency);
            func_8009D384(voice, slot->sample, slot->sample->unk6, 0, slot->sample->unk6);
        }
    }
}

void func_8005CD84(SfxBank *bank, s32 program, u32 voice, s32 ratio)
{
    SfxSample *sample;
    s32 frequency;

    if (voice != -1) {
        sample = SfxBankSample(bank, program);
        if (IsSfxPlaying(sample, voice)) {
            frequency = (ratio * sample->frequency) >> 12;
            func_8009D330(voice, frequency);
            D_800E0494[voice].frequency = frequency;
        }
    }
}

void func_8005CE74(SfxBank *bank, s32 program, u32 voice, s32 volume)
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
            level = (D_800C9FB0 * volume) >> 16;
            func_8009D278(voice, level);
            D_800E0494[voice].level = level;
        }
    }
}

/* Starts a sound of a bank on any voice and returns the voice, or -1 if there is none. */
s32 func_8005CF68(SfxBank *bank, s32 program, s32 volume, s32 frequency)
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
    voice = func_8005C174(-1, sample, 3);
    if (voice != -1) {
        if (volume == -1) {
            volume = D_800C9FB0;
        }
        if (frequency == -1) {
            frequency = sample->frequency;
        }
        PlaySample(sample, voice, 0, sample->unk6, frequency, volume, 0);
        D_800E0494[voice].frequency = frequency;
        D_800E0494[voice].level = volume >> 4;
        D_800E0494[voice].sample = sample;
    }
    return voice;
}

/* Forgets a sample on a voice, stopping the voice if it is still playing it. */
void func_8005D0C8(SfxBank *bank, s32 program, u32 voice)
{
    SfxSample *sample;

    if (voice != -1) {
        sample = SfxBankSample(bank, program);
        if (IsSfxPlaying(sample, voice)) {
            func_8009D450(voice);
        }
        if (D_800E0494[voice].sample == sample) {
            D_800E0494[voice].sample = NULL;
        }
    }
}

/* Reads both controllers. */
void func_8005D1B4(void)
{
    s32 flags;

    D_800DDD24[0] = D_800DDD20[0];
    D_800DDD24[1] = D_800DDD20[1];
    D_800DDD18[0] = D_800DDD10[0];
    D_800DDD18[1] = D_800DDD10[1];
    D_800DDD10[0] = func_80099E18(0);
    D_800DDD10[1] = func_80099E18(1);
    D_800DDD08[0] = D_800DDD00[0];
    D_800DDD08[1] = D_800DDD00[1];
    flags = g_scratch.flags & 0xC;
    if (flags == 0) {
        D_800DDD00[1] = D_800DDD10[1];
        D_800DDD00[0] = D_800DDD10[0];
    } else if (flags == 0xC) {
        D_800DDD00[0] = func_8002CF00(0);
        D_800DDD00[1] = func_8002CF00(1);
    } else if (g_scratch.flags & 4) {
        D_800DDD00[0] = func_8002CF00(0);
        D_800DDD00[1] = D_800DDD10[0];
    } else {
        D_800DDD00[0] = D_800DDD10[0];
        D_800DDD00[1] = func_8002CF00(1);
    }
}

/* Lets a hidden object go once its last part is done. */
s8 func_8005D2F0(Object *object)
{
    if (object->nodeFlags & NODE_VISIBLE) {
        if (!(object->flags & 0x800)) {
            object->flags |= 0x1000;
            object->nodeFlags &= ~NODE_VISIBLE;
        }
    }
    return func_8005A444(&object->velocity.z);
}

#define EVENTS(object) ((EventTrigger *)&(object)->velocity.z)

/* Shows, hides or animates an object once the conditions of its events are met. */
void func_8005D34C(Object *object)
{
    s32 flags = object->flags;
    s32 i;

    object->flags = flags & 0xFF87EFFF;
    if ((object->nodeFlags & NODE_VISIBLE) && !(flags & 0x800)) {
        object->flags |= 0x1000;
        object->nodeFlags &= ~NODE_VISIBLE;
    }
    if (func_8005A444(&object->velocity.z, 3)) {
        for (i = 0; i < 3; i++) {
            if (EVENTS(object)[i].condition) {
                switch (EVENTS(object)[i].action) {
                case 3:
                    object->flags = (object->flags | 0x800) & ~0x420C;
                    object->nodeFlags |= NODE_VISIBLE;
                    break;
                case 4:
                    object->flags |= 0x1000;
                    object->nodeFlags &= ~NODE_VISIBLE;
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
        func_8003083C(object, (object->flags & 0x20000) ? -1 : 1);
    }
}

#define COUNTER(object) ((CounterTrigger *)&(object)->velocity.z)

/* Changes one of the counters when its condition is met, or shows and hides itself by one. */
void func_8005D5C8(Object *object)
{
    s32 flags = object->flags;
    s32 met;
    s32 count;

    object->flags = flags & 0xFFBFEFFF;
    if (COUNTER(object)->condition == 0) {
        if (COUNTER(object)->change == 0) {
            met = D_80123DD8[object->unk90] == COUNTER(object)->value;
        } else if (COUNTER(object)->change < 0) {
            met = D_80123DD8[object->unk90] < COUNTER(object)->value;
        } else {
            met = D_80123DD8[object->unk90] > COUNTER(object)->value;
        }
        if (met) {
            if (object->nodeFlags & NODE_VISIBLE) {
                object->flags |= 0x1000;
                object->nodeFlags &= ~NODE_VISIBLE;
            }
        } else if (!(object->nodeFlags & NODE_VISIBLE)) {
            object->flags = (object->flags | 0x800) & ~0x420C;
            object->nodeFlags |= NODE_VISIBLE;
        }
    } else {
        if ((object->nodeFlags & NODE_VISIBLE) && !(flags & 0x800)) {
            object->flags |= 0x1000;
            object->nodeFlags &= ~NODE_VISIBLE;
        }
        if (func_8005A444(&object->velocity.z, 1)) {
            if (COUNTER(object)->change == 0) {
                count = COUNTER(object)->value;
            } else {
                count = D_80123DD8[object->unk90] + COUNTER(object)->value;
                if (count < 0) {
                    count = 0;
                } else if (count > 99) {
                    count = 99;
                }
            }
            D_80123DD8[object->unk90] = count;
        }
    }
    if (object->flags & 0x84000) {
        if (object->flags & 0x4000) {
            object->flags |= 0x400000;
        }
        func_8003083C(object, (object->flags & 0x20000) ? -1 : 1);
    }
}

s32 func_8005D800(void)
{
    func_80034750();
    func_8005F1D0(0, 0, 320, 240);
    D_8011D668 = func_8005DC64;
    D_8011D658 = func_8005DC64;
    D_8011DCB0 = func_8005DB8C;
    D_8011B774 = func_8005DB8C;
    D_801246D8 = func_8005DB8C;
    D_80124704 = func_8005DB94;
    D_801246E8 = func_8005DC6C;
    D_801246EC = func_8005D34C;
    D_801246F4 = func_8005DCCC;
    D_801246F8 = func_8005D5C8;
    return 1;
}

void func_8005D8BC(void)
{
    func_80034748();
}

void func_8005D8DC(void)
{
    u8 *bank;

    D_800DE944 = func_8009CC78(28, D_800DE9A4 + 0x8F000, 1);
    func_8009CC78(29, D_800DE9A4, 1);
    func_80098E9C(D_800DE9A4 + func_8009CED0(0), 0, 1);
    func_8009D0BC(0);
    bank = D_800DE9A4 + func_8009CED0(1);
    func_8009D5CC(bank, func_8009CEB8(1));
    while (!func_8009D5EC()) {
    }
    D_800DE91C = 0;
    D_800DE8F8 = (PkgEntry *)(D_800DE9A4 + 0x8F000);
    func_8004020C();
    D_800DE8BC = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C)));
    func_80059338();
    func_80048250();
    func_80046A1C();
}

void func_8005DA04(void)
{
    u8 *bank;

    D_800DE944 = func_8009CC78(0, D_800DE9A4 + 0x90800, 1);
    func_8009CC78(1, D_800DE9A4, 1);
    func_80098E9C(D_800DE9A4 + func_8009CED0(0), 1, 1);
    func_8009D0BC(1);
    bank = D_800DE9A4 + func_8009CED0(1);
    func_8009D5CC(bank, func_8009CEB8(1));
    while (!func_8009D5EC()) {
    }
    D_800DE91C = 0;
    D_800DE8F8 = (PkgEntry *)(D_800DE9A4 + 0x90800);
    func_800402C4();
    D_800DE8E4 = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C)));
}

/* Free a sound effect bank and forget it. */
#define FREE_SOUNDS(bank)    \
    do {                     \
        func_8009D514(bank); \
        (bank) = NULL;       \
    } while (0)

void func_8005DB14(void)
{
    func_8005944C();
    FREE_SOUNDS(D_800DE8BC);
    func_8004029C();
}

void func_8005DB54(void)
{
    FREE_SOUNDS(D_800DE8E4);
    func_80040340();
}

void func_8005DB8C(void)
{
}

/* Fades an object's colour towards black and removes it when its timer runs out. */
void func_8005DB94(Object *object)
{
    s32 level;

    if (object->flags & 0x1000000) {
        func_800522EC(object, 0);
        return;
    }
    if (--object->timer == 0) {
        object->unk91 = 0;
        object->nodeFlags |= NODE_DELETE;
        return;
    }
    level = ((object->red << 12) - (object->red << 12) / object->timer) >> 12;
    *(u32 *)&object->red = ((level & 0xFF) << 16) | ((level & 0xFF) << 8) | level;
}

s32 func_8005DC64(void)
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
            func_8003083C(object, -1);
        } else {
            func_8003083C(object, 1);
        }
    }
}

/* Keeps an effect's state in step with the object it belongs to. */
void func_8005DCCC(Object *object)
{
    Object *owner = *(Object **)&object->velocity.z;

    if ((object->nodeFlags & NODE_VISIBLE) && !(owner->flags & 0x800)) {
        object->flags |= 0x1000;
        object->nodeFlags &= ~NODE_VISIBLE;
        return;
    }
    if (owner->flags & 0x480000) {
        if (owner->flags & 0x100000) {
            object->flags |= 4;
        } else if (owner->flags & 0x200000) {
            object->flags |= 0x200;
        }
        object->flags |= 0x4000;
        func_8003083C(object, (owner->flags & 0x20000) ? -1 : 1);
        if ((owner->flags & 0x404000) == 0x400000 && (object->flags & 0x4000)) {
            owner->flags |= 0x4000;
        }
    }
}

void func_8005DDEC(void)
{
    s32 i;
    Object *object;

    for (i = 0; i < 3; i++) {
        if (D_800DE904->slots[i].source != NULL) {
            object = func_8009CBC0();
            D_800DE904->slots[i].source = object;
            object->flags |= 0x2000000;
        }
    }
}

/* Now and then drops a new object where this one is, facing backwards. */
void func_8005DE80(Object *object)
{
    s32 surface;
    Object *drop;

    if (object->ground != NULL) {
        surface = func_800363F8(object->ground, object->groundIndex) - 1;
        if (surface >= 0
            && ((object->flags & 0x40)
                || SCRATCHPAD->time % (D_800DE904->slots[surface].period + 1) == 0)) {
            drop = func_80035204(D_800DE904->slots[surface].source);
            if (drop != NULL) {
                drop->position = object->position;
                func_8009EB70(&drop->rotation, object->heading + 0x800);
                drop->lastPosition = drop->position;
                drop->unk74 = drop->unk76 = drop->unk78 = drop->unk7A = 0x180;
            }
        }
    }
}
