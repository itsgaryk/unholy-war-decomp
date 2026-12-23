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
    s32 unk10;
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

/* A BankImage as func_80040348 leaves it: as frame if one of the flags 0x1F400 is set, or as sprite. */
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
    u8 unk00[5];
    u8 last;
} BankFrames;

typedef struct {
    BankImage *image;
    u8 kind;
    u8 flags;
    u8 unk06[2];
    BankFrames *unk08;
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

void func_80040348(BankImage *image);
void func_8009B4E0(LoadedBank *bank, s32 base, s32 kind);

#endif
