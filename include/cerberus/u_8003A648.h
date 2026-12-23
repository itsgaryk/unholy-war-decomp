#ifndef U_8003A648_H
#define U_8003A648_H

#include "object.h"
#include "u_80078CD4.h"
#include "u_8005E2E4.h"

#define TEAM_UNITS 10

/* One of the pieces of a side, as this unit keeps it. */
typedef struct {
    u8 unk00[3];
    u8 character;
    u16 heading;
    u8 unk06[2];
    s16 health; /* 0 or less: gone */
    u8 unk0A[2];
    u8 unk0C[4];
    Object *object;
    Vec3 position;
} TeamUnit;

typedef struct {
    u8 current; /* index into units */
    u8 unk01[0x1B];
    TeamUnit units[TEAM_UNITS];
    u8 unk15C[0x200];
} Team;

/* A piece moving on its own, one for each side. */
typedef struct {
    s8 timer; /* frames left */
    s8 unit;
    u8 unk02[2];
    Vec3 step;
} UnitMove;

extern Team D_8011C5B4[2];
extern UnitMove D_8011BEEC[2];
extern Object *D_8011B6F8[];
extern Object *D_8011B728[];
extern s32 D_8011C4F4[2][4];
extern s16 D_8011BDFE[2][5];
extern s16 D_8011BE12[2][5];
extern s8 D_8011BE5C;
extern CVECTOR D_8011BE85; /* the colour of the highlighted unit before it was highlighted */
extern u8 D_8011BE88;
extern TeamUnit *D_8011BE8C; /* the highlighted unit */
extern s8 D_8011BE5D;
extern s8 D_8011BE60;
extern s8 D_8011BE61;
extern s8 D_8011BE62;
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
s8 func_8003CBEC(s32 side, CellRef *cell);
s8 func_8003D2F4(CellRef *cell);
void func_8003F3FC(void);
s32 func_8003C788(Vec3 *position);

/* D_8011C1C8 and what follows it, seen as one. */
typedef struct {
    s8 highlight; /* highlight the units with a bit in both masks */
    s8 side;
    u8 unk02[6];
    u16 first;  /* a bit for each unit */
    u16 second; /* a bit for each unit */
} Turn;

extern Turn D_8011C1C8;
/* For each cell of the map, the side and unit standing there. */
extern s8 D_8011C1D4[][20][2];
extern TeamUnit *D_8011BF0C;
extern Vec3 D_80124780;
void func_8003B1B4(void);
s32 func_8003BD04(s32 side, Vec3 *position, u16 *heading);
void func_8003BF1C(void);
void func_8003CCF0(void);
void func_8003D3C8(s32 side, s32 index);
void func_8003DA60(void);
s32 func_8003DBEC(s32 side);
Object *func_8003DC44(s32 index);
void func_8003E0E8(void);
void func_8003E158(void);
void func_8003E424(s32 side, s8 other, s16 time);
s32 func_8003F6CC(void);
void func_8003F760(void);
s16 func_8003C768(void);
void func_8003C778(s16 value);
s32 func_8004001C(void);

void func_8003A700(s32 cell, Vec3 *position);
s32 func_8003CC64(s32 mask, s32 side);
Object *func_8003C678(s32 cell, s32 index);
void func_8003CE9C();
s32 func_8003CD50();

/* One side's view of the terrains. */
typedef struct {
    u8 unk00[0x22];
    struct {
        s16 unk0;
        s16 unk2;
    } terrain[16];
} TerrainTable;

s32 func_8003A648(s32 unused, s32 side, CellRef *cell);

/* A four-cornered face of the map's ground, as indices into its vertices. */
typedef struct {
    u8 unk00[4];
    u16 vertex[4];
} Face;

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u8 unk06[0xA];
} MapVertex;

typedef struct {
    u8 unk00[0x34];
    Vec3 position;
    u8 unk40[0x1C];
    MapVertex *vertices;
} MapModel;

extern s16 D_800DE8DA;
extern Object *D_8011B704[2];
extern u8 D_8011D670[];

s32 func_8003F6CC(void);
void func_8003F778(u8 *arg0, void (*callback)(), s32 arg2);
void func_8003FD08();
void func_8003FF34(s32 arg0);
void func_8003DE30(void);
void func_8003C0A8(Face *face, Vec3 *centre);

s32 func_8003BF58(CellRef *cell);

#endif
