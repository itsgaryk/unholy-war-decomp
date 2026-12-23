#ifndef U_8007E290_H
#define U_8007E290_H

#include "types.h"
#include "strategy.h"
#include "u_8005CCB0.h"

extern s32 D_800DE7C8;
extern s32 D_800DE7CC;
extern TeamUnit *D_800DE98C;
extern Object *D_800DE7D8[2];
extern MapPos D_800DE8CC; /* where the power is used */

s32 func_8007E290(void);
s32 func_8007E9D8(s32 arg);
s32 func_8007E9B0(s32 *out);
s32 func_8007EBAC(s32 player);
void func_8007EBD4(s32 index);
void func_8007EC0C(s32 index);

#endif
