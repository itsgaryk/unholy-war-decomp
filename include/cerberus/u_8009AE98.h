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

/* What func_8009B180 works on: an object as it is in a file, with offsets where Object, ObjectNode
 * and the others have addresses. They are replaced in place. */
typedef struct PackedNode {
    u8 unk00[4];
    s32 next;
    s32 child;
    u8 unk0C[0x44];
    u8 kind;
    u8 unk51[3];
    s32 sheet;
    s32 frames;
} PackedNode;
typedef struct { s32 sheet; u8 unk04[0x14]; } PackedSprite;
typedef struct { u8 unk00[0x20]; s32 data; } PackedChannel;
typedef struct { u8 unk00[0xC]; s32 data; } PackedPart;
typedef struct { s8 counts[6]; u8 unk06[6]; s32 groups[6]; } PackedModel;
typedef struct { u8 unk00[8]; s32 data; } PackedExtra;
typedef struct {
    s32 unk00;
    s32 unk04;
    s32 children;
    u8 unk0C[0x48];
    s16 spriteCount;
    s32 sprites;
    s32 unk5C;
    s32 frames;
    s32 flags;
    u8 unk68[0x14];
    s32 model;
    s32 unk80;
    u8 unk84[3];
    u8 channelCount;
    s32 sequences;
    s32 channels;
    u8 unk90;
    s8 kind;
    u8 unk92[0x12];
    s32 unkA4;
    u8 unkA8[8];
    s32 unkB0;
    s32 unkB4; /* to a PackedExtra */
    u8 unkB8[0xC];
    s32 unkC4;
    s32 unkC8;
} PackedObject;

/* The file that holds an object; its offsets count from base. */
typedef struct {
    u8 unk00[0x58];
    s32 base;
} Package;

void func_8009AFD4(PackedNode *node, s32 base, ImageBank *bank);
void func_8009BA04(PackedObject *object, Package *package, ImageBank *bank);
void func_8009B180(PackedObject *object, ImageBank *bank);
void func_8009AE98(AnimFile *file, s32 base, ImageBank *bank);

#endif
