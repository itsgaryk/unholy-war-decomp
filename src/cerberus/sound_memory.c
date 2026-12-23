#include "common.h"
#include "sound_memory.h"
#include "sdk.h"
#include "u_8005CCB0.h"
#include "fixed.h"
#include "music_and_relocate.h"

u32 g_soundMemoryNext;


/* Sets where in sound memory the next sample bank is written. */
void SetSoundBankSlot(u32 bank)
{
    switch (bank) {
    case 0:
        g_soundMemoryNext = 0x4AB0;
        break;
    case 1:
        g_soundMemoryNext = 0x1010;
        break;
    case 2:
        g_soundMemoryNext = 0x8160;
        break;
    case 3:
        g_soundMemoryNext = 0x5B180;
        break;
    case 4:
        g_soundMemoryNext = 0x626B0;
        break;
    case 5:
        g_soundMemoryNext = 0x192D0;
        break;
    case 6:
        g_soundMemoryNext = 0x3B5B0;
        break;
    case 7:
        g_soundMemoryNext = 0x4AB0;
        break;
    case 8:
        g_soundMemoryNext = 0x37F00;
        break;
    }
    SpuSetTransferStartAddr(g_soundMemoryNext);
}

void KeyOffSfxVoices(void)
{
    SpuSetKey(0, 0xFF0000);
}

void SetVoicePan(u16 voice, u16 pan)
{
    SpuVoiceAttr attr;
    SfxVoice *sfx;
    s32 offset;

    if (pan > 8) {
        pan = 8;
    }
    offset = (pan - 4) << 9;
    sfx = &g_voiceVolumes[voice];
    if (offset < 0) {
        sfx->left = -offset + 0x800;
    } else {
        sfx->left = 0x800 - offset;
    }
    sfx->right = 0x1000 - sfx->left;
    attr.voice = 1 << (voice + 16);
    attr.mask = 3;
    attr.volume.left = FixedMul(sfx->level, sfx->left, 12);
    attr.volume.right = FixedMul(sfx->level, sfx->right, 12);
    SpuSetVoiceAttr(&attr);
}

void SetVoiceLevel(u16 voice, u16 level)
{
    SpuVoiceAttr attr;
    SfxVoice *sfx;

    sfx = &g_voiceVolumes[voice];
    sfx->level = (level * 0x3FFF) >> 8;
    attr.voice = 1 << (voice + 16);
    attr.mask = 3;
    attr.volume.left = FixedMul(sfx->level, sfx->left, 12);
    attr.volume.right = FixedMul(sfx->level, sfx->right, 12);
    SpuSetVoiceAttr(&attr);
}

void SetVoiceFrequency(u16 voice, s32 frequency)
{
    SpuVoiceAttr attr;

    attr.voice = 1 << (voice + 16);
    attr.mask = 0x10;
    attr.pitch = (u32)(frequency * 0x5F) >> 10;
    SpuSetVoiceAttr(&attr);
}

void KeyOnVoice(u16 voice, SfxSample *sample, s32 arg2, s32 arg3, s32 arg4)
{
    SpuVoiceAttr attr;
    u32 bit;

    if (sample != NULL) {
        bit = 1 << (voice + 16);
        SpuSetKey(0, bit);
        attr.mask = 0xFF80;
        attr.voice = bit;
        attr.addr = sample->addr;
        attr.r_mode = 3;
        attr.a_mode = 1;
        attr.s_mode = 1;
        attr.ar = 0;
        attr.dr = 0;
        attr.sr = 0;
        attr.rr = 0;
        attr.sl = 0xF;
        SpuSetKeyOnWithAttr(&attr);
    }
}

/* Tells whether one of the eight sound effect voices (16 to 23) is playing. */
s32 IsVoicePlaying(u16 channel)
{
    return SpuGetKeyStatus(1 << (channel + 16)) == SPU_ON;
}

void KeyOffVoice(u16 voice)
{
    SpuVoiceAttr attr;
    SfxVoice *sfx;
    u32 bit;

    bit = 1 << (voice + 16);
    SpuSetKey(0, bit);
    sfx = &g_voiceVolumes[voice];
    sfx->level = 0;
    attr.voice = bit;
    attr.mask = 3;
    attr.volume.left = FixedMul(sfx->level, sfx->left, 12);
    attr.volume.right = FixedMul(sfx->level, sfx->right, 12);
    SpuSetVoiceAttr(&attr);
}

void StopBankSfx(SfxBank *bank)
{
    s32 *count;
    s32 program;
    s32 tone;

    if (bank != NULL) {
        count = &bank->count;
        for (program = 0; program < *count; program++) {
            for (tone = 0; tone < 16; tone++) {
                StopSfx(bank, program, tone);
            }
        }
    }
}

/* Turns a loaded bank's sample offsets into sound memory addresses. */
SfxBank *RelocateSfxBank(SfxBank *bank)
{
    s32 count;
    SfxSample *sample;

    count = bank->count;
    sample = bank->samples;
    do {
        sample->addr += g_soundMemoryNext;
        sample++;
    } while (--count != 0);
    return bank;
}

/* Name guessed. */
void TransferSamples(u8 *addr, u32 size)
{
    SpuWrite(addr, size);
}

s8 IsSampleTransferDone(void)
{
    return SpuIsTransferCompleted(0) != 0;
}

void InitSound(void)
{
    SpuReverbAttr reverb;

    _96_remove();
    SpuInit();
    reverb.mode = 0x100;
    reverb.depth.left = 0;
    reverb.depth.right = 0;
    SpuSetReverbModeParam(&reverb);
    SpuSetTransferMode(0);
    InitSequencer(0x10);
}

void ShutdownSound(void)
{
    SpuReverbAttr reverb;

    reverb.mode = 0x100;
    reverb.depth.left = 0;
    reverb.depth.right = 0;
    SpuSetReverbModeParam(&reverb);
    SpuSetKey(0, 0xFF0000);
    ShutdownSequencer();
    SpuQuit();
}

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/sound_memory", D_8001C268);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/sound_memory", D_8001C26C);
