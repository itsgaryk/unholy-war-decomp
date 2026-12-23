#ifndef U_8009C55C_H
#define U_8009C55C_H

#include "types.h"
#include "world.h"
#include "u_8009AE98.h"
#include "u_8009D0BC.h"

extern s8 D_800DE874; /* loading state, 0 when idle */
extern s8 D_800DE878; /* step within a loading state */

extern s32 D_800DE87C; /* size of the first file */
extern World *D_800DE9B4;
extern SfxBank *D_800DE918; /* the sound samples of the level, NULL if it has none */

/* Functions of other areas that no header declares yet. */
void func_800433AC(void);
void func_800482A8(void);
void func_80059488(void);

s32 func_8009C55C(void);
s8 func_8009C568(void);
void func_8009CA70(s32 index);

#endif
