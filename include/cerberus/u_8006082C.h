#ifndef U_8006082C_H
#define U_8006082C_H

#include "types.h"
#include "u_80040028.h"

extern s32 D_800C9144[];
extern s32 D_800C9150[];
extern s32 D_800C9160;
extern s32 D_800C9164;
extern s32 D_800C9168[];
extern s8 D_800DE7A0;
extern s8 D_800DE7A4;

void func_8006082C(s32 index);
void func_8006085C(s32 *a, s32 *b);
s32 func_80060874(s32 index);
void func_80060898(void);
s32 func_800609E8(s32 index);
void func_80060A04(s32 index, s32 *out);
/* Guess: a picture in a sprite bank. */
typedef struct {
    u32 flags;
    u8 unk04[4];
    u8 left;
    u8 top;
    u8 right;
    u8 bottom;
    u8 unk0C[6];
    u16 width;
    u8 unk14[2];
    u16 height;
} Picture;

extern SheetRef D_8011D64C[];

s32 func_8004045C(SheetRef *sheet, s32 index, Picture **picture);
void func_80062078(s32 kind, s32 step, s32 offset);
void func_80061ED8(s32 step, s32 x, s32 y, s32 sprite);
/* As the list: every character that the player already has in it. */
#define SELECT_ALL ((s8 *)3)

void func_800632F4(s32 player, s8 *list, s32 *values);

#endif
