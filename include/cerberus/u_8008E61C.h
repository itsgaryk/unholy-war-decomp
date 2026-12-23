#ifndef U_8008E61C_H
#define U_8008E61C_H

#include "card_menu.h"
#include "scratch.h"
#include "u_8009D0BC.h"

extern char D_800DE6D4[]; /* the format of a slot's title */
extern SfxBank *D_800DE8E0;
extern SfxBank *D_800DE9B0;
extern u8 *D_800DE9A4;
extern SheetRef D_8011BF48[];

void func_80095C98(s32 player);
void func_80095CDC(s32 player);

/* Functions of other areas. Their own headers give some of these other types. */
void func_80037624(void);
s32 func_80038504(s32 key);
void func_8005CA00(void);
void func_8005CBDC(SfxBank *bank, s32 program);
void func_8005D1B4(s32 a);
void func_80060A04(s32 index, s32 *out);
s8 func_8009CDA0(void);
s32 func_8009CED0(s32 index);
s32 func_800986F0(s32 position, char *text, u32 style, SheetRef *sheet);

#endif
