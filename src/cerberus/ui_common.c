#include "common.h"
#include "frontend_imports.h"
#include "scratch.h"
#include "u_80082498.h"
#include "u_80098270.h"
#include "u_80099C40.h"
#include "u_8009CC78.h"
#include "ui_common.h"

s32 g_drawColor;
s32 g_loadedFile;
s32 g_backgroundPicture;

/* The colour of a shadow under text or a picture: 0.8 times a colour of its own, or else grey. */
static __inline__ void SetShadowColour(s32 colour)
{
    s32 opaque = 0x80000000; /* a local: needed to match */

    if (colour & opaque) {
        g_drawColor = ((((((colour >> 16) & 0xFF) * 0xCCC) >> 12) & 0xFF) << 16) |
                     (((((colour >> 8) & 0xFF) * 0xCCC >> 12) & 0xFF) << 8) |
                     (((colour & 0xFF) * 0xCCC) >> 12) | opaque;
    } else {
        g_drawColor = 0x80404040;
    }
}

/* Draws text with a shadow one pixel to the lower left. Returns the x where the text ends. */
__inline__ s32 DrawShadowedText(s32 xy, s32 text, s32 style, s32 sheet)
{
    s32 colour = g_drawColor;

    SetShadowColour(colour);
    DrawString(SHADOW_POSITION(xy), text, (style & 3) | 0xC, sheet);
    g_drawColor = colour;
    return DrawString(xy, text, style, sheet);
}

/* The same for a picture. */
__inline__ void DrawShadowedImage(s32 xy, s32 size, s32 picture, s32 mode)
{
    s32 colour = g_drawColor;

    SetShadowColour(colour);
    DrawImage(SHADOW_POSITION(xy), size, picture, (mode & ~7) | 3);
    g_drawColor = colour;
    DrawImage(xy, size, picture, mode);
}

void StartFileLoad(s32 a, s32 value)
{
    g_loadedFile = value;
    ReadPackageFile(a, (void *)value, 0);
}

void ForgetLoadedFile(void)
{
    if (g_loadedFile != 0) {
        g_loadedFile = 0;
    }
    g_backgroundPicture = 0;
}

/* Fades the picture out in 15 steps, to white or to black. The loop is written with goto because
 * the compiler moves none of its constants out of it. */
void FadeOutPicture(s32 a, s32 toWhite)
{
    u32 now = SCRATCHPAD->ticks;
    s32 remaining = 15;
    s32 i = 14;
    s32 grey = 0xEEE;

again:
    BeginFrame();
    LoadBackground(a);
    if (i != 0) {
        if (!toWhite) {
            DrawRect(0, 0xF00140, grey | 0x30000, 0xFFFFFF);
        } else {
            DrawRect(0, 0xF00140, grey | 0x20000, 0xFFFFFF);
        }
    }
    EndFrame();
    grey -= 0x111;
    now = WaitTimedStep(now, &remaining);
    if (--i >= 0) {
        goto again;
    }
}

void FadeOutScreen(s32 colour)
{
    u32 now = SCRATCHPAD->ticks;
    s32 remaining = 15;
    s32 i = 15;
    s32 grey = 0x111;

    FlushSfxQueue();
    for (; i != 0; i--) {
        BeginFrame();
        if (colour == 0 || colour == 0xFFFFFF) {
            CopyShownFrame(0x1000);
            if (colour == 0) {
                DrawRect(0, 0xF00140, grey | 0x30000, 0xFFFFFF);
            } else {
                DrawRect(0, 0xF00140, grey | 0x20000, 0xFFFFFF);
            }
        } else {
            DrawRect(0, 0xF00140, grey | 0x30000, ~colour | 0xFFFFFF);
            DrawRect(0, 0xF00140, grey | 0x20000, colour);
        }
        grey += 0x111;
        EndFrame();
        if (grey > 0x1000) {
            grey = 0x1000;
        }
        now = WaitTimedStep(now, &remaining);
    }
}

void DrawExitPrompt(s32 x)
{
    Picture *button;

    func_8004045C(&g_exitButton, 0, &button);
    DrawShadowedImage(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    DrawShadowedText(POSITION(x, 215), (s32)g_exitText, 8, (s32)g_fontSheets);
}

s32 DrawSelectPrompt(s32 x)
{
    Picture *button;

    func_8004045C(&g_selectButton, 0, &button);
    DrawShadowedImage(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    x = DrawShadowedText(POSITION(x, 215), (s32)g_selectText, 8, (s32)g_fontSheets) + 2;
    func_8004045C(&D_8011BF78, 0, &button);
    DrawShadowedImage(POSITION(x, 213), 0, (s32)button, 0);
    return x + PICTURE_WIDTH(button);
}

s32 DrawAcceptPrompt(s32 x)
{
    Picture *button;

    func_8004045C(D_8011BF50, 0, &button);
    DrawShadowedImage(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    return DrawShadowedText(POSITION(x, 215), (s32)g_acceptText, 8, (s32)g_fontSheets);
}

void DrawContinuePrompt(s32 x)
{
    Picture *button = (Picture *)D_8011BF50[0].id;

    DrawShadowedImage(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    DrawShadowedText(POSITION(x, 215), (s32) "Continue", 8, (s32)g_fontSheets);
}

/* The names of the battlefields. */
INCLUDE_RODATA("build/cerberus/asm/nonmatchings/ui_common", D_8001884C);

/* Turns ASCII into the two-byte codes of the console's font, high byte first. */
void AsciiToFontCodes(u8 *in, u16 *out, s32 length)
{
    s32 code;
    s32 c;
    s32 base;
    s32 range;

    while ((code = *in++) != 0) {
        length--;
        c = code;
        if ((u32)(code - 0x20) >= 0x5F) {
            code = 0;
        } else {
            base = 0;
            if (code < 0x30) {
                base = 1;
            } else if (code < 0x3A) {
                range = 0;
            } else if (code < 0x41) {
                base = 0xB;
            } else if (code < 0x5B) {
                range = 1;
            } else if (code < 0x61) {
                base = 0x25;
            } else if (code < 0x7B) {
                range = 2;
            } else if (code < 0x7F) {
                base = 0x3F;
            }
            if (base != 0) {
                s32 first = base + 0x1F;

                code = g_punctuationCodes[c - first];
            } else {
                code = g_fontCodeRanges[range].code + c - g_fontCodeRanges[range].first;
            }
        }
        *out++ = ((u32)(code & 0xFF00) >> 8) | ((code & 0xFF) << 8);
    }
    while (length-- != 0) {
        *out++ = 0;
    }
}

s32 FindText(s32 key)
{
    u32 i;

    for (i = 0; i < 28; i++) {
        if (key == g_textTable[i].key) {
            return g_textTable[i].value;
        }
    }
    return g_textTable[0].value;
}
