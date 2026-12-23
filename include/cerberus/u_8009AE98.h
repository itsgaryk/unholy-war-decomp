#ifndef U_8009AE98_H
#define U_8009AE98_H

#include "scratch.h"
#include "types.h"
#include "image_sheets.h"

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

/* What RelocateObject works on: an object as it is in a file, with offsets where Object, ObjectNode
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

/* The lists of a level, each kind of node starting with the same links. */
typedef struct {
    s32 next;
    s32 unk04;
    s32 child;
    u8 unk0C[0x40];
    s32 path; /* -1 for none */
    u8 unk50[2];
    u16 flags;
    s32 image; /* index in the bank, becomes an address */
    s32 unk58;
} PackedItem;

typedef struct {
    s32 next;
    s32 unk04;
    s32 child;
    u8 unk0C[0x47];
    s8 kind;
    u8 unk54[8];
    s32 unk5C;
    u8 unk60[8];
    s32 unk68;
} PackedEmitter;

typedef struct {
    s32 next;
    s32 unk04;
    s32 child;
    u8 unk0C[0x48];
    s16 spriteCount;
    s16 unk56;
    s32 sprites;
    s32 unk5C;
    s32 unk60;
    s32 flags;
} PackedGround;

typedef struct { u8 unk00[0xC]; s32 data; } PackedPath;
typedef struct { u8 unk00[4]; s32 unk04; s32 unk08; s32 unk0C; s32 unk10; } PackedSector;

typedef struct {
    u8 count;
    u8 unk01[3];
    s32 unk04;
    s32 unk08;
    s32 heads;   /* 16 bytes each, with what the middles point to behind them */
    s32 middles; /* index of a half word, with what the lasts point to behind them */
    s32 lasts;
    s32 headCount;
    s32 middleCount;
    u8 unk20[4];
    s32 lastCount;
    u8 unk28[4];
    PackedSector sectors[1];
} PackedLevel;

/* A World as it is in a file; its offsets count from base. */
typedef struct {
    u8 unk00[8];
    s32 child;
    u8 unk0C[0x14];
    RotMatrix rotation;
    s32 x;
    s32 y;
    s32 z;
    u8 unk40[0x18];
    s32 base;
    u8 unk5C[4];
    s32 objects;
    s32 ground;
    s32 emitters[7];
    s32 boxes;
    s32 images;
    s32 unk8C;
    s32 unk90;
    s32 unk94;
    s32 unk98;
    s32 unk9C;
    u8 unkA0[0x2C];
    s32 level;
} Package;

void RelocateNode(PackedNode *node, s32 base, ImageBank *bank);
void RelocatePackage(Package *package, ImageBank *bank);
void RelocatePackageObject(PackedObject *object, Package *package, ImageBank *bank);
void RelocateObject(PackedObject *object, ImageBank *bank);
void RelocateAnimFile(AnimFile *file, s32 base, ImageBank *bank);

#endif
