#ifndef U_8007EC44_H
#define U_8007EC44_H

#include "types.h"
#include "frontend_imports.h"

/* Guess: one move of a character shown on the select screen. */
typedef struct {
    s32 from;
    s32 to;
    s32 anim;
    s32 startX;
    s32 x;
    s32 startZ;
    s32 z;
    s32 loop;
} Move;

extern s32 D_800DE634;
extern s32 D_800DE63C;
extern s32 D_800DE640;
extern s32 D_800DE648;
extern s32 D_800DE67C;
extern s32 D_800DE680;
extern s32 D_800DE688;
extern Move D_800C9850[][15];
extern s32 D_800DE66C;
extern s32 D_800DE670;
extern s32 D_800DE674;
extern s32 D_800DE678;
extern Move *D_800DE690;
extern Model *D_800DE7D8[2];
extern Model *D_800DE7E8;
extern s32 D_800DE9A0;
/* Guess: one picture of a menu sprite sheet. */
typedef struct {
    s32 image;
    s32 unk04;
} SheetEntry;

extern SheetEntry *D_8011CDD8[];
extern s32 D_800DE694;

void func_8007EC44(s32 id);
void func_8007ECE4(void);
void func_8007F3E4(s32 to, s32 from);
void func_8007F7B0(void);
void func_8007F868(void);
void func_8007FD24(s32 menu);
void func_8008199C(void);

#endif
