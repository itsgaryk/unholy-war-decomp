#include "common.h"
#include "u_80098270.h"
#include "u_800991D4.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098270);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_800986F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098B2C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098C78);

void func_80098D6C(s32 color)
{
    func_80099994(0, 0xF00140, color);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098D98);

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
