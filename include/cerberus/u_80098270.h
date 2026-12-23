#ifndef U_80098270_H
#define U_80098270_H

#include "sdk.h"
#include "types.h"

/* The rectangle that text is being written into. */
typedef struct {
    u8 unk0[0x28];
    u16 x;
    s16 y;
    u16 width;
    s16 height;
} TextWindow;

extern TextWindow *D_800DDD58;
extern RECT D_800C90E4[];

void func_80098B2C(s32 position, s32 size, u32 level, u32 color);
void func_80098D6C(s32 color);
void func_80098E50(s32 arg0, s32 arg1);
void func_80098E9C(u8 *pixels, s32 index, s8 wait);
s32 func_80098EF0(u8 *dst, u8 *src, s32 size);
s32 func_80098F48(u8 *dst, s32 value, s32 size);
s32 func_80098FE8(u8 *dst, u8 *src, s32 size);
void func_80099098(u8 *src, u8 *dst, s32 size);
void func_80099140(s32 mode);

#endif
