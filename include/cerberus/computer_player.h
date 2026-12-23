#ifndef COMPUTER_PLAYER_H
#define COMPUTER_PLAYER_H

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
    MapPos spawnCell;
    MapPos unk14;
} Plan;

#define PLANS 3 /* kept for each piece, best first */
#define NO_SCORE ((s32)0x80001000)

extern jmp_buf g_searchAbort; /* where a search that takes too long goes back to */
extern Plan g_unitPlans[TEAM_SLOTS][PLANS];
/* The entries of the menu of pieces? */
typedef struct {
    s32 unit;
    MapPos pos;
} PieceEntry;

extern PieceEntry D_8011DCF4[2][12];
extern u8 g_planOrder[TEAM_SLOTS];    /* the units to find a plan for */
extern Plan *g_chosenPlans[TEAM_SLOTS]; /* the plan that is tried for each of them, or NULL */
extern s32 g_computerButtons[2]; /* the buttons that the computer player presses for each side */

s32 ComputerMoveCost(CellRef *from, CellRef *to, Mover *mover);
s32 MeasureUnitStep(MapPos *from, MapPos *to, u32 piece);
s32 RandomUnitBias(void); /* Name guessed. */
void AddPlannedUnits(void);
void SearchPlans(s32 index, Plan *plan, s32 flags);
void StartBestPlan(void);
void ConsiderCell(Mover *mover, MapPos *to, s32 flags); /* Name guessed. */
void FindPlans(Mover *mover);
void PlanTurn(void);
void ResetComputer(void);
void UpdateComputer(s32 player, s32 *flags);
void SetBattleHealth(s32 side, s32 health);
s32 ChooseComputerFighter(s32 side, s32 entry, s32 enemy, s32 terrain);
void SteerComputerWalk(Object *object, s32 side);
s32 TakeComputerButtons(s32 side);

/* Functions of other areas that no header declares yet. */
void ClearGroundCellMarks(void);
void func_8003CD1C(void);

#endif
