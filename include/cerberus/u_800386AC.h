#ifndef U_800386AC_H
#define U_800386AC_H

#include "world.h"

extern s8 D_800DDCDF; /* how far the list is, -1 without one */
extern s8 D_800E01A4[]; /* the stages in a random order, ended by -1 */

void func_800386AC(s8 shuffle);
void func_800387E8(void);
s16 func_800387F8(void);
s32 func_80038850(void);
void func_80038864(Light *light);

#endif
