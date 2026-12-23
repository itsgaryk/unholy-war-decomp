#ifndef U_8009AE98_H
#define U_8009AE98_H

#include "types.h"
#include "u_80040028.h"

/* One sequence of an animation file: offsets in the file, turned into addresses in place. */
typedef struct {
    u8 unk0[0xC];
    s32 sheet;    /* index of the sheet, becomes an address in the bank */
    s32 frames;   /* 0 if none */
    u8 unk14[4];
    s32 unk18;
} AnimSequence;

typedef struct {
    u8 unk0[0x86];
    u8 sequenceCount;
    u8 unk87;
    s32 sequences;
} AnimFile;

void func_8009AE98(AnimFile *file, s32 base, ImageBank *bank);

#endif
