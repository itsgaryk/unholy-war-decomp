#ifndef U_8006CA3C_H
#define U_8006CA3C_H

#include "types.h"
#include "strategy.h"

/* What a button does at the moment. */
typedef struct {
    s16 icon; /* index into D_8011BF38, NO_ICON or END_OF_HINTS */
    s16 enabled;
    char *text;
} ButtonHint;

#define NO_ICON -2
#define END_OF_HINTS -1

/* The screen where a side picks the next piece to place: a count up to 20 while the panel comes in,
 * then the character shown for each side. */
extern s8 D_8011BEE4[];
extern Object *D_8011BEE8[]; /* the model of that character */
extern s8 D_800DE955;
extern char D_800DDDC8[];
extern char D_800DDDD0[];
extern char D_800DDDD8[];
extern char D_800DDDE0[];
extern char D_800DDDE4[];
extern char D_800DDDEC[];
extern char D_800DDDF4[];
extern char D_800DDDFC[];
extern char D_800DDE04[];
extern char D_800DDE0C[];
extern char D_800DDE14[];
extern char D_800DDE1C[];
extern char D_800DDE24[];
extern char D_800DDE2C[];
extern char D_800DDE34[];
extern char D_800DDE3C[];
extern char D_800DDE44[];

void func_8006CA3C(s32 side, Team *team);
void func_8006CC2C(s32 side, Team *team);
void func_8006D530(void);
void func_8006E454(void);
s32 func_8006EBF4(Team *team, PieceInfo **info);
void func_8006F2AC(s32 side, s32 index);

/* Functions of other areas that no header declares yet. */
void func_80037AD8(s32 a);
void func_80078CD4(void);

#endif
