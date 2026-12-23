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
        func_8009D514(bank); \
        (bank) = NULL;       \
    } while (0)

extern u32 D_800DE92C;
extern SfxVoice D_80118380[SFX_VOICES];

void func_800AC134(void); /* unnamed library function */
void func_8009D0BC(u32 bank);
void func_8009D164(void);
void func_8009D188(u16 voice, u16 pan);
void func_8009D278(u16 voice, u16 level);
void func_8009D330(u16 voice, s32 frequency);
void func_8009D384(u16 voice, SfxSample *sample, s32 arg2, s32 arg3, s32 arg4);
s32 func_8009D420(u16 channel);
void func_8009D450(u16 voice);
void func_8009D514(SfxBank *bank);
SfxBank *func_8009D5A0(SfxBank *bank);
void func_8009D5CC(u8 *addr, u32 size);
s8 func_8009D5EC(void);
void func_8009D60C(void);
void func_8009D65C(void);

#endif
