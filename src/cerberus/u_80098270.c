#include "common.h"
#include "u_80098270.h"
#include "scratch.h"
#include "u_800991D4.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098270);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_800986F0);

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
