#include "common.h"
#include "u_8009D0BC.h"
#include "sdk.h"
#include "u_8005CCB0.h"
#include "u_8009A3DC.h"

u32 D_800DE92C;


/* Sets where in sound memory the next sample bank is written. */
void func_8009D0BC(u32 bank)
{
    switch (bank) {
    case 0:
        D_800DE92C = 0x4AB0;
        break;
    case 1:
        D_800DE92C = 0x1010;
        break;
    case 2:
        D_800DE92C = 0x8160;
        break;
    case 3:
        D_800DE92C = 0x5B180;
        break;
    case 4:
        D_800DE92C = 0x626B0;
        break;
    case 5:
        D_800DE92C = 0x192D0;
        break;
    case 6:
        D_800DE92C = 0x3B5B0;
        break;
    case 7:
        D_800DE92C = 0x4AB0;
        break;
    case 8:
        D_800DE92C = 0x37F00;
        break;
    }
    SpuSetTransferStartAddr(D_800DE92C);
}

void func_8009D164(void)
{
    SpuSetKey(0, 0xFF0000);
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D188);
#else
/* What is left: the 12-bit fixed-point multiply reads lo before hi, probably an assembly macro in the original. */
void func_8009D188(u16 voice, u16 pan)
{
    SpuVoiceAttr attr;
    SfxVoice *sfx;
    s32 offset;

    if (pan > 8) {
        pan = 8;
    }
    offset = (pan - 4) << 9;
    sfx = &D_80118380[voice];
    if (offset < 0) {
        sfx->left = -offset + 0x800;
    } else {
        sfx->left = 0x800 - offset;
    }
    sfx->right = 0x1000 - sfx->left;
    attr.voice = 1 << (voice + 16);
    attr.mask = 3;
    attr.volume.left = ((long long)sfx->level * sfx->left) >> 12;
    attr.volume.right = ((long long)sfx->level * sfx->right) >> 12;
    SpuSetVoiceAttr(&attr);
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D278);
#else
/* What is left: the 12-bit fixed-point multiply reads lo before hi, probably an assembly macro in the original. */
void func_8009D278(u16 voice, u16 level)
{
    SpuVoiceAttr attr;
    SfxVoice *sfx;

    sfx = &D_80118380[voice];
    sfx->level = (level * 0x3FFF) >> 8;
    attr.voice = 1 << (voice + 16);
    attr.mask = 3;
    attr.volume.left = ((long long)sfx->level * sfx->left) >> 12;
    attr.volume.right = ((long long)sfx->level * sfx->right) >> 12;
    SpuSetVoiceAttr(&attr);
}
#endif

void func_8009D330(u16 voice, s32 frequency)
{
    SpuVoiceAttr attr;

    attr.voice = 1 << (voice + 16);
    attr.mask = 0x10;
    attr.pitch = (u32)(frequency * 0x5F) >> 10;
    SpuSetVoiceAttr(&attr);
}

void func_8009D384(u16 voice, SfxSample *sample, s32 arg2, s32 arg3, s32 arg4)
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
s32 func_8009D420(u16 channel)
{
    return SpuGetKeyStatus(1 << (channel + 16)) == SPU_ON;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D0BC", func_8009D450);
#else
/* What is left: the 12-bit fixed-point multiply reads lo before hi, probably an assembly macro in the original. */
void func_8009D450(u16 voice)
{
    SpuVoiceAttr attr;
    SfxVoice *sfx;
    u32 bit;

    bit = 1 << (voice + 16);
    SpuSetKey(0, bit);
    sfx = &D_80118380[voice];
    sfx->level = 0;
    attr.voice = bit;
    attr.mask = 3;
    attr.volume.left = ((long long)sfx->level * sfx->left) >> 12;
    attr.volume.right = ((long long)sfx->level * sfx->right) >> 12;
    SpuSetVoiceAttr(&attr);
}
#endif

void func_8009D514(SfxBank *bank)
{
    s32 *count;
    s32 program;
    s32 tone;

    if (bank != NULL) {
        count = &bank->count;
        for (program = 0; program < *count; program++) {
            for (tone = 0; tone < 16; tone++) {
                func_8005D0C8(bank, program, tone);
            }
        }
    }
}

/* Turns a loaded bank's sample offsets into sound memory addresses. */
SfxBank *func_8009D5A0(SfxBank *bank)
{
    s32 count;
    SfxSample *sample;

    count = bank->count;
    sample = bank->samples;
    do {
        sample->addr += D_800DE92C;
        sample++;
    } while (--count != 0);
    return bank;
}

void func_8009D5CC(u8 *addr, u32 size)
{
    SpuRead(addr, size);
}

s8 func_8009D5EC(void)
{
    return SpuIsTransferCompleted(0) != 0;
}

void func_8009D60C(void)
{
    SpuReverbAttr reverb;

    _96_remove();
    func_800AC134();
    reverb.mode = 0x100;
    reverb.depth.left = 0;
    reverb.depth.right = 0;
    SpuSetReverbModeParam(&reverb);
    SpuSetTransferMode(0);
    func_8009AE1C(0x10);
}

void func_8009D65C(void)
{
    SpuReverbAttr reverb;

    reverb.mode = 0x100;
    reverb.depth.left = 0;
    reverb.depth.right = 0;
    SpuSetReverbModeParam(&reverb);
    SpuSetKey(0, 0xFF0000);
    func_8009AE70();
    SpuQuit();
}

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8009D0BC", D_8001C268);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8009D0BC", D_8001C26C);
