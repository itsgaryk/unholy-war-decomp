#ifndef U_800A8698_H
#define U_800A8698_H

#include "object.h"
#include "strategy.h"

/* Something that the computer player could do with a piece, and how good it is. */
typedef struct {
    s32 score; /* NO_SCORE if there is none */
    u8 flags;  /* 1: move, 2: use the power */
    u8 unk05;
    s16 cost;
    MapPos to;
    MapPos target;
    MapPos unk10;
    MapPos unk14;
} Plan;

#define PLANS 3 /* kept for each piece, best first */
#define NO_SCORE ((s32)0x80001000)

extern jmp_buf D_80118464; /* where a search that takes too long goes back to */
extern Plan D_80118494[TEAM_SLOTS][PLANS];
/* The entries of the menu of pieces? */
typedef struct {
    s32 unit;
    s32 unk04;
} PieceEntry;

extern PieceEntry D_8011DCF4[2][12];
extern u8 D_801183E0[TEAM_SLOTS];    /* the units to find a plan for */
extern Plan *D_801183FC[TEAM_SLOTS]; /* the plan that is tried for each of them, or NULL */
extern s32 D_800DE8AC[2]; /* the buttons that the computer player presses for each side */

s32 func_800A8698(CellRef *from, CellRef *to, Mover *mover);
s32 func_800A8B70(MapPos *from, MapPos *to, u32 piece);
s32 func_800A8E20(void);
void func_800A8E6C(void);
void func_800A8FDC(s32 index, Plan *plan, s32 flags);
void func_800A9C98(void);
void func_800AA13C(Mover *mover, MapPos *to, s32 flags);
void func_800AA370(Mover *mover);
void func_800AA8FC(void);
void func_800AAC14(void);
void func_800AAC54(s32 player, s32 *flags);
void func_800ABDCC(s32 side, s32 health);
s32 func_800ABE70(void);
void func_800ABEAC(Object *object, s32 side);
s32 func_800AC118(s32 side);

/* Functions of other areas that no header declares yet. */
s32 func_800A57D0(void);
void func_80078F34(void);
void func_8003CD1C(void);
void func_8006F2AC(s32 side, s32 unit);

#endif
