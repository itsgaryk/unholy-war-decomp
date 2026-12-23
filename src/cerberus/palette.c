#include "common.h"
#include "palette.h"

s16 g_nextPaletteX;
s16 g_nextPaletteY;
s16 g_nextPaletteWidth;
s16 D_800DE84A;

/* Loads a texture's palette and points the texture at where it went. */
void LoadTexturePalette(Texture *texture)
{
    TextureInfo *info;

    if (texture->info->flags & 0x100) {
        g_nextPaletteWidth = 0x10;
    } else {
        g_nextPaletteWidth = 0x100;
    }
    if (g_nextPaletteX + g_nextPaletteWidth > g_paletteAreaX + g_paletteAreaWidth) {
        g_nextPaletteX = g_paletteAreaX;
        g_nextPaletteY++;
    }
    LoadImage((RECT *)&g_nextPaletteX, texture->colors);
    info = texture->info;
    if (!(info->flags & 0x1F000)) {
        u32 *word = &info->unk8;

        *word &= 0xFFFF;
        *word |= ((g_nextPaletteY << 6) | (((u16)g_nextPaletteX >> 4) & 0x3F)) << 16;
    } else {
        info->clut = ((u16)g_nextPaletteY << 6) | (((u16)g_nextPaletteX >> 4) & 0x3F);
    }
    g_nextPaletteX += g_nextPaletteWidth;
}

void ResetPaletteSlots(void)
{
    D_800DE84A = 1;
    g_nextPaletteX = g_paletteAreaX;
    g_nextPaletteY = g_paletteAreaY;
}
