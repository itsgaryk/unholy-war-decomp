#ifndef U_80040028_H
#define U_80040028_H

#include "types.h"

/* One picture of a loaded image bank: a sheet id and which of its parts. */
typedef struct {
    s32 id;
    u8 part;
    u8 flags;
    u8 unk6[6];
    void *frames; /* a BankFrame for each part */
} BankEntry;

/* The start of a loaded image bank. */
typedef struct {
    s32 count;
    BankEntry *entries;
    u8 unk8[0x14];
    s32 unk1C;
} ImageBank;

/* A place on the screen, as the drawing functions take it. */
#define XY(x, y) (((y) << 16) | (x))

/* A sheet, and the list of its parts found in the current bank. */
typedef struct {
    s32 id;
    s32 *parts;
} SheetRef;

extern ImageBank *D_800DE920; /* current bank */
extern s32 *D_800DE760;       /* next free word after the bank header */
extern ImageBank *D_8011DDB4[5];

/* Sheet tables, one for each bank that has its own. */
extern SheetRef D_8011D62C[];
extern SheetRef D_8011D644[];
extern SheetRef D_8011BF38[]; /* fonts */
extern SheetRef D_8011BF48[];
extern SheetRef D_8011BF50[]; /* the pictures of buttons */

/* Functions of other areas. */
void func_80034A40(SheetRef *sheets);
void func_80034AA4(SheetRef *sheets);

void func_80040028(SheetRef *sheets, s32 count, s32 first);
void func_800401DC(); /* empty, but it is called with a sheet and an index */
void func_800401E4(s32 slot, ImageBank *bank);
void func_8004020C(void);
void func_8004029C(void);
void func_800402C4(void);

#endif
