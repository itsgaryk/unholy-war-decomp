#include "common.h"
#include "u_80098270.h"
#include "scratch.h"
#include "u_80037384.h"
#include "u_80040028.h"
#include "u_800991D4.h"
#include "u_8009B4E0.h"

/* Draws an image. A size of 0 stands for that of the image; the bits of style are: 7 the blending mode
 * plus one, 8 mirrored, 0x20 and 0x40 the given width or height without stretching. */
void func_80098270(s32 position, s32 size, DrawnImage *image, s32 style)
{
    s32 width;
    s32 height;
    s32 *corner;
    u32 *packet;
    u32 *mode;
    u32 color;
    u32 shade;
    u32 page;
    u32 uv0;
    u32 uv1;
    u32 uv2;
    u32 uv3;
    u32 swap;
    s32 x;
    s32 y;
    s32 right;
    s32 bottom;

    if (D_800DE96C == 0) {
        D_800DE96C = (s32)SCRATCHPAD->nextPrim;
    }
    width = (s16)size;
    height = size >> 16;
    corner = (s32 *)&image->at.sprite;
    if (!(style & 0x18) && (size == 0 || (style & 0x60))) {
        page = image->at.sprite.page;
        if ((style & 7) != 0) {
            page &= 0xFF9F;
            page |= ((style & 7) - 1) << 5;
            color = 0x66000000;
        } else {
            color = (image->color & 0x2000000) | 0x64000000;
        }
        if (page != (u16)D_800DE95C) {
            mode = SCRATCHPAD->nextPrim;
            D_800DE95C = page;
            packet = mode + 2;
            SET_DRAW_MODE(mode, packet, page);
        } else {
            packet = SCRATCHPAD->nextPrim;
        }
        ((SPRT *)packet)->tag = PACKET_TAG(packet + 5, 4);
        packet[1] = color | (D_800DE994 < 0 ? D_800DE994 & 0xFFFFFF : 0x1000000);
        packet[2] = position;
        packet[3] = *corner;
        if (!(style & 0x20)) {
            width = IMAGE_WIDTH(image);
        }
        if (!(style & 0x40)) {
            height = IMAGE_HEIGHT(image);
        } else {
            /* how far down the image to begin */
            style >>= 16;
            if (style != 0) {
                ((SPRT *)packet)->v0 += style;
            }
        }
        *(s32 *)&((SPRT *)packet)->w = (width & 0xFFFF) | (height << 16);
        D_800DE934 = packet;
        SCRATCHPAD->nextPrim = packet + 5;
    } else {
        uv0 = corner[0];
        uv1 = corner[1];
        uv3 = corner[2];
        uv2 = corner[3];
        if (width < IMAGE_WIDTH(image)) {
            if (style & 8) {
                swap = uv0 & 0xFFFF;
                uv0 = (uv0 & 0xFFFF0000) | (uv1 & 0xFFFF);
                uv1 = (uv1 & 0xFFFF0000) | swap;
                swap = uv3;
                uv3 = uv2;
                uv2 = swap;
                if ((uv1 & 0xFF) != 0) {
                    uv1--;
                }
                if ((uv3 & 0xFF) != 0) {
                    uv3--;
                }
            } else {
                if ((uv1 & 0xFF) != 0xFF) {
                    uv1++;
                }
                if ((uv3 & 0xFF) != 0xFF) {
                    uv3++;
                }
            }
            if (width == 0) {
                width = IMAGE_WIDTH(image);
            }
        }
        if (height < IMAGE_HEIGHT(image)) {
            uv3 += 0x100;
            uv2 += 0x100;
            if (height == 0) {
                height = IMAGE_HEIGHT(image);
            }
        }
        packet = SCRATCHPAD->nextPrim;
        page = uv1 >> 16;
        D_800DE95C = page;
        packet[0] = PACKET_TAG(packet + 10, 9);
        if ((style & 7) != 0) {
            uv1 &= 0xFFFF;
            uv1 |= (page | ((((style & 7) - 1) & 3) << 5)) << 16;
            style = 0x2000000;
        } else {
            style = image->color & 0x2000000;
        }
        if (D_800DE994 < 0) {
            shade = (D_800DE994 & 0xFFFFFF) | 0x2C000000;
            packet[1] = style | shade;
        } else {
            shade = 0x2D000000;
            packet[1] = style | shade;
        }
        x = (s16)position;
        y = position >> 16;
        right = x + width;
        bottom = y + height;
        packet[2] = position;
        packet[3] = uv0;
        packet[4] = (right & 0xFFFF) | (y << 16);
        packet[5] = uv1;
        packet[6] = (x & 0xFFFF) | (bottom << 16);
        packet[7] = uv2;
        packet[8] = (right & 0xFFFF) | (bottom << 16);
        packet[9] = uv3;
        D_800DE934 = packet;
        SCRATCHPAD->nextPrim = packet + 10;
    }
}

/* Has the image of a font show a character, the first one for those the font doesn't have. */
#define SET_CHARACTER(image, characters, c)                 \
    if ((c) - ' ' < 0x5BU) {                                \
        (image)->at.frame = (characters)[(c) - ' '];        \
    } else {                                                \
        (image)->at.frame = (characters)[0];                \
    }                                                       \
    func_80040348((BankImage *)(image))

/* Finds the image that a sheet draws with and the frames of its last part. The do-while is needed
 * to match func_800986F0; the original was probably a macro here. */
static inline void GetFont(SheetRef *sheet, DrawnImage **image, BankFrame **frames)
{
    s32 part;

    do {
        *image = (DrawnImage *)sheet->id;
        part = sheet->parts[*(u8 *)&sheet->parts[-1] - 1];
        *frames = D_8011DDB4[part & 7]->entries[(part >> 3) & 0x1FF].frames;
    } while (0);
}

/* Writes a line of text and returns where it ends. The bits of style are: 1 centred on the position,
 * 2 ending there, 0x1C the blending mode plus one. */
s32 func_800986F0(s32 position, char *text, u32 style, SheetRef *sheet)
{
    DrawnImage *font;
    BankFrame *characters;
    DrawnImage *image;
    SPRT *sprite;
    u32 *mode;
    s32 *corner; /* of the image: two coordinates and the palette */
    u8 *cursor;
    s32 width;
    u32 color;
    u32 blend;
    u32 page;
    u32 c;

    GetFont(sheet, &font, &characters);
    if (style & 3) {
        cursor = (u8 *)text;
        width = -1;
        while ((c = *cursor++) != 0) {
            SET_CHARACTER(font, characters, c);
            width += 1 + IMAGE_WIDTH(font);
        }
        if ((style & 3) == 1) {
            width >>= 1;
        }
        position -= width;
    }
    blend = (style & 0x1C) >> 2;
    color = 0x66000000;
    if (blend == 0) {
        color = (font->color & 0x2000000) | 0x64000000;
    }
    color |= D_800DE994 < 0 ? D_800DE994 & 0xFFFFFF : 0x1000000;
    while ((c = (u8)*text++) != 0) {
        SET_CHARACTER(font, characters, c);
        image = font;
        if (D_800DE96C == 0) {
            D_800DE96C = (s32)SCRATCHPAD->nextPrim;
        }
        page = image->at.sprite.page;
        corner = (s32 *)&image->at.sprite;
        if (blend != 0) {
            page &= 0xFF9F;
            page |= (blend - 1) << 5;
        }
        if (page != (u16)D_800DE95C) {
            mode = SCRATCHPAD->nextPrim;
            D_800DE95C = page;
            sprite = (SPRT *)(mode + 2);
            SET_DRAW_MODE(mode, sprite, page);
        } else {
            sprite = SCRATCHPAD->nextPrim;
        }
        sprite->tag = PACKET_TAG(sprite + 1, 4);
        *(u32 *)&sprite->r0 = color;
        *(s32 *)&sprite->x0 = position;
        *(s32 *)&sprite->u0 = *corner;
        *(s32 *)&sprite->w = (IMAGE_WIDTH(image) & 0xFFFF) | (IMAGE_HEIGHT(image) << 16);
        D_800DE934 = (u32 *)sprite;
        *(SPRT **)&SCRATCHPAD->nextPrim = sprite + 1;
        position += 1 + IMAGE_WIDTH(font);
    }
    return (s16)position;
}

/* Scales the three parts of a colour by a level, 0x1000 being full brightness. */
#define SCALE_COLOR(level, color)                                                   \
    if ((level) < 0x1000) {                                                         \
        if ((level) == 0) {                                                         \
            (color) = 0;                                                            \
        } else {                                                                    \
            s32 blue_ = (s32)((level) * ((color) & 0xFF) + 0x800) >> 12;            \
            s32 green_ = (s32)((level) * (((color) >> 8) & 0xFF) + 0x800) >> 12;    \
            s32 red_ = (s32)((level) * (((color) >> 16) & 0xFF) + 0x800) >> 12;     \
                                                                                    \
            (color) = ((red_ & 0xFF) << 16) | ((green_ & 0xFF) << 8) | blue_;       \
        }                                                                           \
    }

/* Adds a rectangle to the list being built. The low half of level is the brightness; a high half that
 * isn't 0 makes it half-transparent, in the blending mode one below it. */
void func_80098B2C(s32 position, s32 size, u32 level, u32 color)
{
    u32 *mode;
    u32 *rect;
    u32 *next;

    SCALE_COLOR(level & 0xFFFF, color);
    if (D_800DE96C == 0) {
        D_800DE96C = (s32)SCRATCHPAD->nextPrim;
    }
    level = (level >> 16) & 7;
    if (level != 0) {
        mode = SCRATCHPAD->nextPrim;
        rect = mode + 2;
        SET_DRAW_MODE(mode, rect, (level - 1) << 5);
        D_800DE95C = 0;
        rect[1] = color | 0x62000000;
    } else {
        rect = SCRATCHPAD->nextPrim;
        rect[1] = color | 0x60000000;
    }
    next = rect + 4;
    rect[0] = PACKET_TAG(next, 3);
    rect[2] = position;
    rect[3] = size;
    END_PACKETS(rect, next);
}

/* Adds the outline of a rectangle to the list being built. */
void func_80098C78(s32 position, s32 size, s32 color)
{
    u32 *line;
    u32 *last;
    u32 *next;
    s32 x;
    s32 y;

    if (D_800DE96C == 0) {
        D_800DE96C = (s32)SCRATCHPAD->nextPrim;
    }
    line = SCRATCHPAD->nextPrim;
    x = (s16)position;
    y = position >> 16;
    last = line + 7;
    line[0] = PACKET_TAG(last, 6);
    line[2] = x | (y << 16);
    line[3] = (x + (s16)size) | (y << 16);
    line[4] = (x + (s16)size) | ((y + (size >> 16)) << 16);
    line[5] = x | ((y + (size >> 16)) << 16);
    line[6] = 0x55555555;
    line[1] = color | 0x4C000000;
    next = last + 4;
    last[0] = PACKET_TAG(next, 3);
    last[1] = color | 0x40000000;
    last[2] = line[5];
    last[3] = line[2];
    END_PACKETS(last, next);
}

void func_80098D6C(s32 color)
{
    func_80099994(0, 0xF00140, color);
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098D98);
#else
/* What is left: only one register: the third product is taken from $lo into $t0, not $v0. SCALE_COLOR itself is exact in func_80098B2C. */
/* Adds a rectangle, darkened by a level, to the list being drawn, over the text window. */
void func_80098D98(s32 level, u32 color)
{
    SCALE_COLOR(level, color);
    func_800999E0(D_800DDD58->x | (D_800DDD58->y << 16),
                  D_800DDD58->width | (D_800DDD58->height << 16), color);
}
#endif

void func_80098E50(s32 arg0, s32 arg1)
{
    func_80099A84(D_800DDD58->x | (D_800DDD58->y << 16),
                  D_800DDD58->width | (D_800DDD58->height << 16), arg0, arg1);
}

void func_80098E9C(u8 *pixels, s32 index, s8 wait)
{
    LoadImage(&D_800C90E4[index], (u32 *)pixels);
    if (wait) {
        DrawSync(0);
    }
}

/* Copies bytes, coping with a destination that overlaps the source from above. */
/* BUG: like the two functions below, it can end without a return value. */
s32 func_80098EF0(u8 *dst, u8 *src, s32 size)
{
    if (size != 0) {
        if (src >= dst) {
            return func_80098FE8(dst, src, size);
        }
        src += size - 1;
        dst += size - 1;
        do {
            *dst-- = *src--;
        } while (--size != 0);
    }
}

/* Fills memory with a byte, a word or a half at a time when it can. */
s32 func_80098F48(u8 *dst, s32 value, s32 size)
{
    s32 *words;
    s16 *halves;

    if (size == 0) {
        return 0;
    }
    if (!((s32)dst & 3) && !(size & 3)) {
        words = (s32 *)dst;
        size >>= 2;
        value |= value << 8;
        value |= value << 16;
        do {
            *words++ = value;
        } while (--size != 0);
    } else if (!((s32)dst & 1) && !(size & 1)) {
        halves = (s16 *)dst;
        size >>= 1;
        value |= value << 8;
        do {
            *halves++ = value;
        } while (--size != 0);
    } else {
        do {
            *dst++ = value;
        } while (--size != 0);
    }
}

s32 func_80098FE8(u8 *dst, u8 *src, s32 size)
{
    s32 *dstWords;
    s32 *srcWords;
    u16 *dstHalves;
    u16 *srcHalves;

    if (size == 0) {
        return 0;
    }
    if (!((s32)dst & 3) && !((s32)src & 3) && !(size & 3)) {
        dstWords = (s32 *)dst;
        srcWords = (s32 *)src;
        size >>= 2;
        do {
            *dstWords++ = *srcWords++;
        } while (--size != 0);
    } else if (!((s32)dst & 1) && !((s32)src & 1) && !(size & 1)) {
        dstHalves = (u16 *)dst;
        srcHalves = (u16 *)src;
        size >>= 1;
        do {
            *dstHalves++ = *srcHalves++;
        } while (--size != 0);
    } else {
        do {
            *dst++ = *src++;
        } while (--size != 0);
    }
}

void func_80099098(u8 *src, u8 *dst, s32 size)
{
    s32 *dstWords;
    s32 *srcWords;
    u16 *dstHalves;
    u16 *srcHalves;

    if (size != 0) {
        if (!((s32)dst & 3) && !((s32)src & 3) && !(size & 3)) {
            srcWords = (s32 *)src;
            dstWords = (s32 *)dst;
            size >>= 2;
            do {
                *dstWords++ = *srcWords++;
            } while (--size != 0);
        } else if (!((s32)dst & 1) && !((s32)src & 1) && !(size & 1)) {
            srcHalves = (u16 *)src;
            dstHalves = (u16 *)dst;
            size >>= 1;
            do {
                *dstHalves++ = *srcHalves++;
            } while (--size != 0);
        } else {
            do {
                *dst++ = *src++;
            } while (--size != 0);
        }
    }
}

/* Set up the drawing and display areas of one of the two frames, stacked in video memory. */
#define SET_FRAME(frame, top)            \
    do {                                 \
        (frame)->draw.clip.x = 0;        \
        (frame)->draw.clip.y = (top);    \
        (frame)->draw.clip.w = 320;      \
        (frame)->draw.clip.h = 240;      \
        (frame)->draw.ofs[0] = 0;        \
        (frame)->draw.ofs[1] = (top);    \
        (frame)->draw.dfe = 1;           \
        (frame)->draw.dtd = 0;           \
        (frame)->disp.disp.x = 0;        \
        (frame)->disp.disp.y = (top);    \
        (frame)->disp.disp.w = 320;      \
        (frame)->disp.disp.h = 240;      \
    } while (0)

void func_80099140(s32 mode)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        SET_FRAME(&D_800E0B28[i], i * 240);
    }
    ResetGraph(mode != 1 ? 3 : 0);
}
