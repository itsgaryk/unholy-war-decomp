#include "common.h"
#include "u_80098270.h"
#include "u_800991D4.h"

void func_80099A84(s32 position, s32 size, s32 arg2, s32 arg3);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098270);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_800986F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098B2C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098C78);

void func_80098D6C(s32 color)
{
    func_80099994(0, 0xF00140, color);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098D98);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098E50);
#else
/* What is left: load order of the window fields. */
void func_80098E50(s32 arg0, s32 arg1)
{
    func_80099A84((D_800DDD58->y << 16) | D_800DDD58->x,
                  (D_800DDD58->height << 16) | D_800DDD58->width, arg0, arg1);
}
#endif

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80098F48);
#else
/* What is left: register use in the fill loops. */
/* Fills memory with a byte, a word or a half at a time when it can. */
s32 func_80098F48(u8 *dst, s8 value, s32 size)
{
    s32 *words;
    s16 *halves;
    s32 word;
    s16 half;

    if (size == 0) {
        return 0;
    }
    if (!((s32)dst & 3) && !(size & 3)) {
        words = (s32 *)dst;
        size >>= 2;
        word = value | (value << 8);
        word |= word << 16;
        do {
            *words++ = word;
        } while (--size != 0);
    } else if (!((s32)dst & 1) && !(size & 1)) {
        halves = (s16 *)dst;
        size >>= 1;
        half = value | (value << 8);
        do {
            *halves++ = half;
        } while (--size != 0);
    } else {
        do {
            *dst++ = value;
        } while (--size != 0);
    }
}
#endif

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80098270", func_80099140);
#else
/* What is left: where the loop constants are loaded. */
/* Sets up both screen buffers, 320 by 240, one above the other in video memory. */
void func_80099140(s32 mode)
{
    s32 i;
    FrameBuffer *frame;

    for (i = 0; i < 2; i++) {
        frame = &D_800E0B28[i];
        frame->draw.clip.x = 0;
        frame->draw.clip.y = i * 240;
        frame->draw.clip.w = 320;
        frame->draw.clip.h = 240;
        frame->draw.ofs[0] = 0;
        frame->draw.ofs[1] = i * 240;
        frame->draw.dfe = 1;
        frame->draw.dtd = 0;
        frame->disp.disp.x = 0;
        frame->disp.disp.y = i * 240;
        frame->disp.disp.w = 320;
        frame->disp.disp.h = 240;
    }
    ResetGraph(mode != 1 ? 3 : 0);
}
#endif
