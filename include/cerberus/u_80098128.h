#ifndef U_80098128_H
#define U_80098128_H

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
    s32 unk4;
    s32 unk8;
    u32 *colors;
} Texture;

extern s16 D_800C910C; /* first column of the palettes in video memory */
extern s16 D_800C910E;
extern s16 D_800C9110; /* width of that area */
extern s16 D_800DE844; /* where the next palette goes: the x, y, w and h of a RECT */
extern s16 D_800DE846;
extern s16 D_800DE848;
extern s16 D_800DE84A;

void func_80098128(Texture *texture);
void func_80098248(void);

#endif
