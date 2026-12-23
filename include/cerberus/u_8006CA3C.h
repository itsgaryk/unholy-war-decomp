#ifndef U_8006CA3C_H
#define U_8006CA3C_H

#include "types.h"
#include "strategy.h"

/* The screen where a side picks the next piece to place: a count up to 20 while the panel comes in,
 * then the character shown for each side. */
extern s8 D_8011BEE4[];

void func_8006CA3C(s32 side, Team *team);
void func_8006D530(void);
void func_8006E454(void);
void func_8006F2AC(s32 side, s32 index);

/* Functions of other areas that no header declares yet. */
void func_80037AD8(s32 a);
void func_80078CD4(void);

#endif
