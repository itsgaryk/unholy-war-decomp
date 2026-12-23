#ifndef U_8008ACB0_H
#define U_8008ACB0_H

#include "types.h"
#include "settings.h"
#include "u_8009A3DC.h"

/* What is chosen in the menus while a game is set up. */
typedef struct {
    s8 unk00;
    s8 unk01; /* 0 or 1: which of the two kinds of game (D_800DE648 - 1) */
    s8 unk02;
    s8 unk03;
    u8 unk04[2]; /* the characters? 0xFF for none */
} MenuChoices;

extern MenuChoices D_800E0AE8[];
extern s32 D_800DE638;
extern s32 D_800DE650;
extern s32 D_800DE684;
extern s32 D_800DE8E8;

s32 func_8009CED0(s32 index);

extern s8 D_800DE808;
extern s8 D_800DE800[4];
extern s8 D_800DE8B8;
extern MusicHandle D_800E0AC0;
extern MusicHandle D_800E0AD4;
extern s32 D_800DE63C;
extern s8 *D_800DE80C; /* the choice of the menu in use, in D_800E0AE8 */

extern s8 D_800DE7F4;
extern s32 D_800C9FD0[12]; /* a secret sequence of buttons */
extern Settings D_800E0AB0; /* as they were before the options */

void func_8008ACB0(s32 a);
void func_8008ADB0(void);
void func_8008BBB8(void);
void func_8008B5E4(s8 *choice, s32 count);
s32 func_8008DDAC(void);
void func_8008AE30(void);
u32 func_8008B52C(u32 previous);
void func_8008B80C(s32 value);

#endif
