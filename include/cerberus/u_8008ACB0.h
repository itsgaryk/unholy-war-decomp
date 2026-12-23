#ifndef U_8008ACB0_H
#define U_8008ACB0_H

#include "types.h"

/* Guess: a loaded sound bank. */
typedef struct {
    u8 unk00[4];
    u16 vab;
    s16 unk06;
    u8 unk08[0xC];
} SoundBank;

extern s8 D_800DE808;
extern s8 D_800DE800[4];
extern s8 D_800DE8B8;
extern SoundBank D_800E0AC0;
extern SoundBank D_800E0AD4;
extern s32 D_800DE63C;
extern s32 D_800DE80C;

void func_8008ACB0(s32 a);
void func_8008ADB0(void);
void func_8008BBB8(void);
void func_8008B5E4(u8 *choice, s32 count);
s32 func_8008DDAC(void);
void func_8008AE30(void);
u32 func_8008B52C(u32 previous);
void func_8008B80C(s32 value);

#endif
