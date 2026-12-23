#ifndef PALETTE_H
#define PALETTE_H

#include "sdk.h"
#include "types.h"

/* A texture or palette waiting to be given a place in video memory. */
typedef struct {
    u32 flags;
    s32 unk4;
    u32 unk8;
    u16 unkC;
    u16 clut;
} TextureInfo;

typedef struct {
    TextureInfo *info;
    u8 unk4;
    u8 flags;      /* 2: play the palettes forwards and backwards */
    u16 lastFrame; /* there are this many palettes behind the first */
    s32 unk8;
    u32 *colors;
} Texture;

/* Colours of a palette that move round, from `first` to `last` or the other way. */
typedef struct {
    s32 speed;
    u8 first;
    u8 last;
    u8 position;
    u8 unk07;
} ColorCycle;

extern s16 g_paletteAreaX; /* first column of the palettes in video memory */
extern s16 g_paletteAreaY;
extern s16 g_paletteAreaWidth; /* width of that area */
extern s16 g_nextPaletteX; /* where the next palette goes: the x, y, w and h of a RECT */
extern s16 g_nextPaletteY;
extern s16 g_nextPaletteWidth;
extern s16 D_800DE84A;

void LoadTexturePalette(Texture *texture);
void ResetPaletteSlots(void);

#endif
