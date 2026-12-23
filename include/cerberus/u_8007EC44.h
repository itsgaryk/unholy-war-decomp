#ifndef U_8007EC44_H
#define U_8007EC44_H

#include "types.h"
#include "frontend_imports.h"

/* Guess: where the model is being moved to. */
typedef struct {
    u8 unk00[0x10];
    s32 x;
    u8 unk14[4];
    s32 z;
} Target;

extern s32 D_800DE640;
extern s32 D_800DE648;
extern s32 D_800DE67C;
extern s32 D_800DE680;
extern s32 D_800DE688;
extern Target *D_800DE690;
extern Model *D_800DE7D8[2];
extern Model *D_800DE7E8;
extern s32 D_800DE9A0;
extern s32 D_8011CDD8[];

void func_8007EC44(s32 id);
void func_8007F7B0(void);
void func_8007F868(void);
void func_8008199C(void);

#endif
