#ifndef U_8007E290_H
#define U_8007E290_H

#include "types.h"
#include "u_8005CCB0.h"

extern s32 D_800DE7C8;
extern s32 D_800DE7CC;
extern s8 D_800E090E;
extern s8 D_800E0910;
extern s16 D_800E0912[];
extern u16 D_800E0914;
/* Guess: the handler of the current menu. Entry -1 is called with an event number. */
extern s32 (**D_800E0924)(s32 event, void *data);
extern s32 D_800DE98C;
extern u8 D_800DE8CC[];
extern s8 D_8011C1C9;
extern s16 D_8011DFB0[];

s32 func_8007E290(void);
s32 func_8007E9D8(s32 arg);
s32 func_8007E9B0(s32 *out);
s32 func_8007EBAC(s32 player);
void func_8007EBD4(s32 index);
void func_8007EC0C(s32 index);

#endif
