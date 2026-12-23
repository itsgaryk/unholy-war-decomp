#ifndef U_8003A648_H
#define U_8003A648_H

#include "object.h"
#include "u_80078CD4.h"
#include "u_8005E2E4.h"

/* A piece moving on its own, one for each side. */
typedef struct {
    s8 timer; /* frames left */
    s8 unit;
    u8 unk02[2];
    Vec3 step;
} UnitMove;

extern UnitMove D_8011BEEC[2];
extern Object *D_8011B6F8[];
extern Object *D_8011B728[];
extern s16 D_8011BDFE[2][5];
extern s16 D_8011BE12[2][5];
extern CVECTOR D_8011BE85; /* the colour of the highlighted unit before it was highlighted */
extern u8 D_8011BE88;
extern TeamUnit *D_8011BE8C; /* the highlighted unit */
extern s8 D_8011BE90;
extern s8 D_8011BE91;
extern s16 D_8011BE92;
extern s8 D_8011BE94;
extern s8 D_8011C1C9; /* the side being played? */
extern s16 D_8011C1CC;

extern s32 D_800DE754;
extern s32 D_800DE758;

/* Functions of other areas that no header declares yet. */
void func_80038EB0(s32 a, s32 b);
void func_80057E64(s32 side, s32 event);
void func_80077E70(TeamUnit *unit, s32 side, s32 index);
void func_800781D4(Object *object, s32 side, s32 index, TeamUnit *unit);
void func_800AAC54(s32 mode, s32 *flags);

void func_8003ACA0(TeamUnit *unit);
void func_8003B33C(Team *team);
s32 *func_8003C714(s32 side);
void func_8003F3FC(void);
s32 func_8003C788(Vec3 *position);

extern TeamUnit *D_8011BF0C;
void func_8003B1B4(void);
s32 func_8003BD04(s32 side, Vec3 *position, u16 *heading);
void func_8003BF1C(void);
void func_8003CCF0(void);
void func_8003D3C8(s32 side, s32 index);
void func_8003DA60(void);
s8 func_8003DBEC(s32 side);
Object *func_8003DC44(s32 index);
void func_8003E0E8(void);
void func_8003E158(void);
void func_8003E424(s32 side, s8 other, s16 time);
s32 func_8003F6CC(void);
void func_8003F760(void);
s16 func_8003C768(void);
void func_8003C778(s16 value);
s32 func_8004001C(void);
s32 func_8003FB30(MapPos *from, MapPos *to, PieceInfo *info);
void func_8003C1AC(Vec3 *position);
s32 func_8003CBEC(s32 side, MapPos *pos);
s8 func_8003D2F4(MapPos *pos);

void func_8003A700(MapPos *pos, Vec3 *position);
s32 func_8003CC64(s32 mask, s32 side);
void func_8003CE9C();
s32 func_8003CD50();

s32 func_8003A648(s32 unused, s32 side, CellRef *cell);

extern s32 D_800DE90C; /* which one of D_8011D670 is next */
extern s16 D_800DE8DA;
extern MapPos D_8011D670[]; /* the way of the piece that moves (func_8003C1AC) */

s32 func_8003F6CC(void);
void func_8003F778(MapPos *from, void (*callback)(), s32 arg2);
void func_8003FD08();
void func_8003FF34(s32 arg0);
void func_8003DE30(void);
void func_8003C0A8(GroundFace *face, Vec3 *centre);

s32 func_8003BF58(CellRef *cell);
Object *func_8003C678(MapPos *pos, s32 kind);
void func_8003C4FC(MapPos *pos, Vec3 *position);

#endif
