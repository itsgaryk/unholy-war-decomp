#include "common.h"
#include "frontend_imports.h"
#include "scratch.h"
#include "u_80082498.h"
#include "u_80098270.h"
#include "u_80099C40.h"
#include "u_8009CC78.h"
#include "u_80037384.h"

s32 D_800DE994;
s32 D_800DE998;
s32 D_800DE9A8;

/* The colour of a shadow under text or a picture: 0.8 times a colour of its own, or else grey. */
static __inline__ void SetShadowColour(s32 colour)
{
    s32 opaque = 0x80000000;

    if (colour & opaque) {
        D_800DE994 = ((((((colour >> 16) & 0xFF) * 0xCCC) >> 12) & 0xFF) << 16) |
                     (((((colour >> 8) & 0xFF) * 0xCCC >> 12) & 0xFF) << 8) |
                     (((colour & 0xFF) * 0xCCC) >> 12) | opaque;
    } else {
        D_800DE994 = 0x80404040;
    }
}

/* Draws text with a shadow one pixel to the lower left. Returns the x where the text ends. */
__inline__ s32 func_80037384(s32 xy, s32 text, s32 style, s32 sheet)
{
    s32 colour = D_800DE994;

    SetShadowColour(colour);
    func_800986F0(SHADOW_POSITION(xy), text, (style & 3) | 0xC, sheet);
    D_800DE994 = colour;
    return func_800986F0(xy, text, style, sheet);
}

/* The same for a picture. */
__inline__ void func_800374C0(s32 xy, s32 size, s32 picture, s32 mode)
{
    s32 colour = D_800DE994;

    SetShadowColour(colour);
    func_80098270(SHADOW_POSITION(xy), size, picture, (mode & ~7) | 3);
    D_800DE994 = colour;
    func_80098270(xy, size, picture, mode);
}

void func_80037600(s32 a, s32 value)
{
    D_800DE998 = value;
    func_8009CC78(a, (void *)value, 0);
}

void func_80037624(void)
{
    if (D_800DE998 != 0) {
        D_800DE998 = 0;
    }
    D_800DE9A8 = 0;
}

/* Fades the picture out in 15 steps, to white or to black. The loop is written with goto because
 * the compiler moves none of its constants out of it. */
void func_80037644(s32 a, s32 toWhite)
{
    u32 now = SCRATCHPAD->ticks;
    s32 remaining = 15;
    s32 i = 14;
    s32 grey = 0xEEE;

again:
    func_800992E4();
    func_8009978C(a);
    if (i != 0) {
        if (!toWhite) {
            func_80098B2C(0, 0xF00140, grey | 0x30000, 0xFFFFFF);
        } else {
            func_80098B2C(0, 0xF00140, grey | 0x20000, 0xFFFFFF);
        }
    }
    func_800993E4();
    grey -= 0x111;
    now = func_80099E38(now, &remaining);
    if (--i >= 0) {
        goto again;
    }
}

void func_80037710(s32 colour)
{
    u32 now = SCRATCHPAD->ticks;
    s32 remaining = 15;
    s32 i = 15;
    s32 grey = 0x111;

    func_8005CA00();
    for (; i != 0; i--) {
        func_800992E4();
        if (colour == 0) {
            goto whole;
        }
        if (colour == 0xFFFFFF) {
        whole:
            func_80099834(0x1000);
            if (colour == 0) {
                func_80098B2C(0, 0xF00140, grey | 0x30000, 0xFFFFFF);
            } else {
                func_80098B2C(0, 0xF00140, grey | 0x20000, 0xFFFFFF);
            }
        } else {
            func_80098B2C(0, 0xF00140, grey | 0x30000, ~colour | 0xFFFFFF);
            func_80098B2C(0, 0xF00140, grey | 0x20000, colour);
        }
        grey += 0x111;
        func_800993E4();
        if (grey > 0x1000) {
            grey = 0x1000;
        }
        now = func_80099E38(now, &remaining);
    }
}

void func_80037848(s32 x)
{
    Picture *button;

    func_8004045C(&D_8011BF60, 0, &button);
    func_800374C0(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    func_80037384(POSITION(x, 215), (s32)D_800DDCA8, 8, (s32)D_8011BF38);
}

s32 func_80037AD8(s32 x)
{
    Picture *button;

    func_8004045C(&D_8011BF70, 0, &button);
    func_800374C0(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    x = func_80037384(POSITION(x, 215), (s32)D_800DDCB0, 8, (s32)D_8011BF38) + 2;
    func_8004045C(&D_8011BF78, 0, &button);
    func_800374C0(POSITION(x, 213), 0, (s32)button, 0);
    return x + PICTURE_WIDTH(button);
}

s32 func_80037EBC(s32 x)
{
    Picture *button;

    func_8004045C(D_8011BF50, 0, &button);
    func_800374C0(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    return func_80037384(POSITION(x, 215), (s32)D_800DDCB8, 8, (s32)D_8011BF38);
}

void func_8003814C(s32 x)
{
    Picture *button = (Picture *)D_8011BF50[0].id;

    func_800374C0(POSITION(x, 213), 0, (s32)button, 0);
    x += PICTURE_WIDTH(button) + 2;
    func_80037384(POSITION(x, 215), (s32) "Continue", 8, (s32)D_8011BF38);
}

/* The names of the battlefields. */
INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80037384", D_8001884C);

/* Turns ASCII into the two-byte codes of the console's font, high byte first. */
void func_800383C4(u8 *in, u16 *out, s32 length)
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

                code = D_800C5DD0[c - first];
            } else {
                code = D_800C5DC4[range].code + c - D_800C5DC4[range].first;
            }
        }
        *out++ = ((u32)(code & 0xFF00) >> 8) | ((code & 0xFF) << 8);
    }
    while (length-- != 0) {
        *out++ = 0;
    }
}

s32 func_80038504(s32 key)
{
    u32 i;

    for (i = 0; i < 28; i++) {
        if (key == D_800C5E14[i].key) {
            return D_800C5E14[i].value;
        }
    }
    return D_800C5E14[0].value;
}
