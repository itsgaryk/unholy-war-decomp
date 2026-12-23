#ifndef U_8006CA3C_H
#define U_8006CA3C_H

#include "types.h"
#include "strategy.h"

/* The screen where a side picks the next piece to place: a count up to 20 while the panel comes in,
 * then the character shown for each side. */
extern s8 D_8011BEE4[];
extern Object *D_8011BEE8[]; /* the model of that character */
extern s8 D_800DE955;

void func_8006CA3C(s32 side, Team *team);
void func_8006CC2C(s32 side, Team *team);
void func_8006D530(void);
void func_8006E454(void);
s32 func_8006EBF4(Team *team, PieceInfo **info);
void func_8006F2AC(s32 side, s32 index);

/* A turn around an axis, for func_8009E338: the cosine of half the angle, and the axis times the
 * sine of it, in 14 bits. */
typedef struct {
    s16 cosine;
    s16 x;
    s16 y;
    s16 z;
} AxisTurn;

/* Functions of other areas that no header declares yet. */
void func_80037AD8(s32 a);
void func_80078CD4(void);
void func_8009E338(RotMatrix *rotation, AxisTurn *turn);

#endif
