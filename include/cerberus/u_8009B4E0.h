#ifndef U_8009B4E0_H
#define U_8009B4E0_H

#include "types.h"

/* One image of a bank: its colour and where it is in video memory. */

typedef struct {
    s32 flags;
    u8 red;
    u8 green;
    u8 blue;
    u8 unk07;
    u8 u0;
    u8 v0;
    u8 u1;
    u8 v1;
    u16 page; /* with flag 0x800, the index of the image that has it, and the coordinates */
    u16 clut; /* with flag 0x20000, the index of the image that has it */
    u32 scroll; /* how far it has moved, u and v, and how fast each does. A byte for each */
    s32 unk14;
} BankImage;

typedef struct {
    u8 u0;
    u8 v0;
    u8 u1;
    u8 v1;
    u16 page;
    u16 clut;
} BankFrame;

/* A BankImage as MakeImageSprite leaves it: as frame if one of the flags 0x1F400 is set, or as sprite. */
typedef struct {
    s32 flags;
    u32 color;
    union {
        BankFrame frame;
        struct { u8 u0; u8 v0; u16 clut; u16 unk4; u16 page; } sprite;
    } at;
    u16 unk10;
    u16 width;
    u16 unk14;
    u16 height;
} DrawnImage;

#define HAS_FRAME(image) ((image)->flags & 0x1F400)
#define IMAGE_WIDTH(image)                                                                         \
    (HAS_FRAME(image) ? (image)->at.frame.u1 - (image)->at.frame.u0 + 1 : (image)->width)
#define IMAGE_HEIGHT(image)                                                                        \
    (HAS_FRAME(image) ? (image)->at.frame.v1 - (image)->at.frame.v0 + 1 : (image)->height)

typedef struct {
    s32 speed;
    u8 unk04;
    u8 last;
} BankFrames;

/* Two of them follow each other: a color, and how long the fade from it takes. */
typedef struct {
    u8 red;
    u8 green;
    u8 blue;
    u8 time;
} FadeColor;

/* BankPart.kind, how it is animated (AnimateTexture) */
enum {
    PART_PALETTE = 0, /* data is a ColorCycle or NULL, and the part is a Texture */
    PART_SCROLL = 1,
    PART_FADE = 2,   /* data is a FadeColor[2] */
    PART_FRAMES = 3  /* data is a BankFrames */
};

typedef struct {
    BankImage *image;
    u8 kind;
    u8 flags;
    u8 unk06[2];
    void *data;
    BankFrame *frames;
} BankPart;

typedef struct {
    s32 count;
    BankPart *parts;
    u8 unk08[4];
    s32 unk0C;
    u8 unk10[4];
    s32 unk14;
    s32 imageCount;
    BankImage *images;
} LoadedBank;

typedef struct {
    s8 red;
    s8 green;
    s8 blue;
} Tint;

extern Tint *D_800DE8DC;  /* added to the colour of every image, unless NULL */
extern s16 D_800C90FE;    /* first row of the banks of kind 3 */

void MakeImageSprite(BankImage *image);
void RelocateImageBank(LoadedBank *bank, s32 base, s32 kind);

#endif
