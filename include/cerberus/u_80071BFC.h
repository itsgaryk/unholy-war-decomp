#ifndef U_80071BFC_H
#define U_80071BFC_H

#include "strategy.h"
#include "u_80040028.h"
#include "u_80083BBC.h"
#include "u_8009D0BC.h"

extern s8 D_8011BE5C;
extern s8 D_8011BE5F;

extern SheetRef D_8011CC6C[42]; /* four for each side first */

s32 func_80071BFC(void);
s32 func_80071C48(Object *object, WarriorData *data);
s32 func_800728D4(Object *object, s32 event, void *arg);
s32 func_80076C70(Object *object, WarriorData *data);
s32 func_80077BC0(Object *object, s32 event, void *arg);
void func_80077E70(TeamUnit *unit, s32 side, s32 index);
void func_80078000(Object *object, s32 side, s32 index);
void func_8007809C(TeamUnit *unit, s32 side, s32 index);
void func_800782DC(void);
s32 func_8007836C(s32 side);
void func_8007845C(s32 side);
void func_8007867C(MapPos *pos, s32 side);
void func_8007871C(void);
void func_800787D0(void);
void func_800788F4(void);
void func_80078AB0(void);
void func_80078B78(void);

/* Functions of other areas that no header declares yet. */
void func_8003C8F4(Vec3 *position, MapPos *pos);
void func_8003DF18(TeamUnit *unit, s32 side, s32 index, s32 a);
void func_80058194(Object **slots, s32 index);

#endif
