#ifndef U_8005DFAC_H
#define U_8005DFAC_H

#include "types.h"
#include "u_80040028.h"

extern s8 D_800DDD34;     /* the voice of the sound that loops while a choice is open, or -1 */
extern char D_800DDD38[]; /* "Demo" */

s8 func_800616A0(s32 open);
s8 func_80062C0C(void);
void func_8006D6F8(void);
void func_80081C60(void);
s32 func_80037384(s32 xy, char *text, s32 style, SheetRef *sheet);

void func_8005DFAC(void);

#endif
