#include "common.h"
#include "u_80098128.h"

s16 D_800DE844;
s16 D_800DE846;
s16 D_800DE848;
s16 D_800DE84A;

/* Loads a texture's palette and points the texture at where it went. */
void LoadTexturePalette(Texture *texture)
{
    TextureInfo *info;

    if (texture->info->flags & 0x100) {
        D_800DE848 = 0x10;
    } else {
        D_800DE848 = 0x100;
    }
    if (D_800DE844 + D_800DE848 > D_800C910C + D_800C9110) {
        D_800DE844 = D_800C910C;
        D_800DE846++;
    }
    LoadImage((RECT *)&D_800DE844, texture->colors);
    info = texture->info;
    if (!(info->flags & 0x1F000)) {
        u32 *word = &info->unk8;

        *word &= 0xFFFF;
        *word |= ((D_800DE846 << 6) | (((u16)D_800DE844 >> 4) & 0x3F)) << 16;
    } else {
        info->clut = ((u16)D_800DE846 << 6) | (((u16)D_800DE844 >> 4) & 0x3F);
    }
    D_800DE844 += D_800DE848;
}

void ResetPaletteSlots(void)
{
    D_800DE84A = 1;
    D_800DE844 = D_800C910C;
    D_800DE846 = D_800C910E;
}
