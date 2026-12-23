#include "common.h"
#include "pad.h"
#include "camera.h"
#include "map_board.h"
#include "u_800539F8.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "u_8005E2E4.h"
#include "u_800634F0.h"
#include "map_hud.h"
#include "u_80071BFC.h"
#include "map_powers.h"
#include "u_80083BBC.h"
#include "swapper_burrower.h"
#include "draw_2d.h"
#include "main_loop.h"
#include "message_box.h"
#include "u_8009D838.h"
#include "computer_player.h"

s32 g_bestPlanScore; /* the best sum of scores so far */
s32 g_searchTriesLeft; /* how many more combinations to look at */
s32 g_planUnitCount; /* how many of g_planOrder are used */
u32 g_searchTicks; /* SCRATCHPAD->ticks when CHECK_TIME last let the game go on */
u8 g_computerStep; /* Name guessed. */
u32 g_computerTime; /* g_time of the next step */
TeamUnit *g_planUnit; /* the piece that was chosen */
Plan *g_bestPlan;     /* and what to do with it */

#define FAR 0x32000

/* Leaves the search when it takes longer than a frame. */
#define CHECK_TIME()                                                          \
    do {                                                                      \
        LET_TICKS_PASS();                                                     \
        if (SCRATCHPAD->ticks - g_searchTicks >= 2) {                            \
            if (!RunFrame() || !(g_flags & 2)) {               \
                longjmp(g_searchAbort, -1);                                      \
            }                                                                 \
            g_searchTicks = SCRATCHPAD->ticks;                                   \
        }                                                                     \
    } while (0)

/* Takes away the pieces that were only thought of. */
static __inline__ void DropPlanned(void)
{
    TeamUnit *unit = g_match.teams[g_match.state.side].units;
    s32 i = TEAM_SLOTS;

    do {
        if (unit->health > 0 && unit->object == NULL) {
            unit->health = 0;
        }
        unit++;
    } while (--i != 0);
}

/* Whether a unit is only thought of, and would have to be bought first. */
static __inline__ s8 IsPlanned(s32 unit)
{
    return g_match.teams[g_match.state.side].units[unit].object == NULL;
}

/* Whether a plan takes a cell with something on it. */
static __inline__ s8 IsLeaving(Plan *plan)
{
    s8 result = (plan->flags & 0x50) == 0x40;

    return result;
}

/* Whether a unit has its turn after another one in g_planOrder. */
static __inline__ s8 ComesAfter(u8 *a, u8 *b)
{
    s8 result;

    if (g_match.teams[g_match.state.side].units[*a].object == NULL) {
        if (g_match.teams[g_match.state.side].units[*b].object != NULL) {
            result = 1;
        } else {
            result = g_unitPlans[*a][0].score > g_unitPlans[*b][0].score;
        }
    } else if (g_match.teams[g_match.state.side].units[*b].object == NULL) {
        result = 0;
    } else {
        result = g_unitPlans[*a][0].score < g_unitPlans[*b][0].score;
    }
    return result;
}

/* How far a piece is into its turn when it gets to a cell. */
static __inline__ s32 StepsInTurn(MapPos *pos, PieceInfo *info)
{
    return (MAP_CELL(pos)->distance >> 12) % info->movement;
}

/* Whether the piece may not go to the cells of the sides: it is held, or its side has no cell. */
static __inline__ s8 IsKeptAway(Mover *mover)
{
    MapPos home;
    s8 result = 0;

    if (mover->unit->overloadTurns != 0 || !GetBaseCell(&home, mover->side)) {
        result = 1;
    }
    return result;
}

s32 ComputerMoveCost(CellRef *from, CellRef *to, Mover *mover)
{
    s32 cost;
    s32 effect;
    s32 unit;

    if (to == NULL || to == from) {
        CHECK_TIME();
        return 0;
    }
    if (mover->unit->object == NULL && from->x == mover->from->x && from->y == mover->from->y) {
        cost = GetCellRefusal(to, mover->info, mover->leader->unit->character) < 0 ? 1 : FAR;
    } else {
        cost = GetStepCost((MapPos *)from, (MapPos *)to, mover->info);
        if (cost == NO_DISTANCE) {
            cost = FAR;
        } else {
            effect = mover->info->terrain[MAP_CELL(to)->terrain].effect;
            if (cost < 0 || (GetCellUnit(1 - mover->side, (MapPos *)from) != NO_UNIT &&
                             mover->info->unk06 == 0)) {
                s32 over = StepsInTurn((MapPos *)from, mover->info) - 1;

                cost = (mover->info->movement - over) << 12;
            }
            if (mover->info->movement == 1) {
                if (MAP_CELL(from)->distance != 0 &&
                    GetCellUnit(mover->side, (MapPos *)from) != NO_UNIT) {
                    return FAR;
                }
            } else {
                unit = GetCellUnit(mover->side, (MapPos *)to);
                if (unit != NO_UNIT || effect == 7) {
                    if (cost >> 12 ==
                        mover->info->movement - StepsInTurn((MapPos *)from, mover->info)) {
                        if (effect == 7) {
                            return FAR;
                        }
                        cost += 0x1000;
                    }
                } else if (GetCellUnit(1 - mover->side, (MapPos *)to) != unit &&
                           MAP_CELL(from)->distance != 0 &&
                           GetCellUnit(mover->side, (MapPos *)from) != unit) {
                    cost += (mover->info->movement * 3) << 12;
                }
            }
        }
    }
    return cost;
}

s32 MeasureUnitStep(MapPos *from, MapPos *to, u32 piece)
{
    s32 side = piece & 0xFFFF;
    s32 unit = piece >> 16;
    PieceInfo *info;
    s32 cost;

    if (to == NULL) {
        MapCell *cell;

        CHECK_TIME();
        cell = MAP_CELL(from);
        cell->steps[side][unit] = cell->distance >> 12;
        return 0;
    }
    if (to == from) {
        return 0;
    }
    info = &g_pieceInfo[g_match.teams[side].units[unit].character];
    cost = GetStepCost(from, to, info);
    if (cost == NO_DISTANCE || cost < 0) {
        if ((u32)MAP_CELL(from)->distance >= FAR) {
            return cost;
        }
        cost = FAR;
    } else {
        if (cost > 0x1000 && side != g_match.state.side &&
            (GetBarrierTurns((CellRef *)to, -1) & 1)) {
            cost -= info->movement << 12;
        }
        if (GetCellUnit(1 - side, from) == NO_UNIT || info->unk06 != 0) {
            return cost;
        }
        cost += 0x6000;
    }
    return cost;
}

s32 RandomUnitBias(void)
{
    return (s16)((u32)NextRandom() % 0x1400 - 0xA00);
}

void AddPlannedUnits(void)
{
    MapPos home;
    s32 i;

    if (FindSummonCells(g_match.state.side)) {
        GetBaseCell(&home, g_match.state.side);
        for (i = 0; i < 16; i++) {
            if ((g_match.teams[g_match.state.side].characters >> i) & 1) {
                s32 j;

                for (j = 0; j < g_targetCellCount; j++) {
                    if (func_8003A648(g_match.state.side, i, (CellRef *)&g_targetCells[j]) == 0) {
                        s32 unit = AddUnit(NULL, g_match.state.side, i);

                        if (unit >= 0) {
                            GetCellCentre(
                                &home,
                                &g_match.teams[g_match.state.side].units[unit].position);
                            break;
                        }
                    }
                }
            }
        }
    }
}

void SearchPlans(s32 index, Plan *plan, s32 flags)
{
    MapPos home;
    s32 i;
    s32 j;
    Plan *other;
    Plan **placeA;
    Plan **placeB;
    s32 k;
    s8 isNew;

    if (index < 0) {
        s32 count;

        g_bestPlanScore = NO_SCORE;
        g_bestPlan = NULL;
        g_planUnit = NULL;
        g_searchTriesLeft = 2500;
        g_planUnitCount = 0;
        index = 0;
        for (i = 0; i < TEAM_SLOTS; i++) {
            if (g_match.teams[g_match.state.side].units[i].health > 0 &&
                (g_match.teams[g_match.state.side].units + i)->insaneTurns <= 0) {
                g_planOrder[g_planUnitCount++] = i;
                for (k = 0, other = g_unitPlans[i]; k < PLANS; k++, other++) {
                    if (other->score <= NO_SCORE) {
                        break;
                    }
                    MAP_CELL(&other->to)->untriedSteps &= ~1;
                    MAP_CELL(&other->target)->untriedSteps &= ~2;
                }
            }
        }
        count = g_planUnitCount;
        if (count == 0) {
            return;
        }
        do {
            s32 last = 0;

            j = 0;
            if (j < count - 1) {
                u8 *b = &g_planOrder[1];
                u8 *a = b - 1;

                do {
                    if (ComesAfter(a, b)) {
                        u8 swap = *a;

                        *a = *b;
                        *b = swap;
                        last = j + 1;
                    }
                    b++;
                    j++;
                    a++;
                } while (j < count - 1);
            }
            count = last;
        } while (count != 0);
    } else {
        g_chosenPlans[index++] = plan;
        if (plan != NULL && (flags & 2)) {
            Plan **from = &g_chosenPlans[index - 1];

        follow:
            for (i = 0, placeA = g_chosenPlans; i < index; i++, placeA++) {
                if (placeA != from && (other = *placeA) != NULL &&
                    SAME_CELL(&(*from)->target, &other->to)) {
                    if (other == plan || SAME_CELL(&(*from)->target, &other->target)) {
                        return;
                    }
                    from = placeA;
                    goto follow;
                }
            }
        }
        if (index == g_planUnitCount) {
            Plan **best;
            MapPos *own;
            s32 total;

            if (--g_searchTriesLeft == 0) {
                longjmp(g_searchAbort, 1);
            }
            own = &home;
            if (!GetBaseCell(own, g_match.state.side)) {
                own = NULL;
            }
            best = NULL;
            total = 0;
            for (i = 0, placeB = g_chosenPlans; i < index; i++, placeB++) {
                other = *placeB;
                if (other != NULL) {
                    total += other->score;
                    if (((other->flags & 3) || other->flags == 0) &&
                        (own == NULL || (other->flags != 0 && !(other->flags & 1)) ||
                         !SAME_CELL(&other->to, own)) &&
                        other->cost <= g_match.teams[g_match.state.side].aur &&
                        (best == NULL || (*best)->score < other->score)) {
                        best = placeB;
                    }
                }
            }
            if (!(flags & 1)) {
                total -= 0x64000;
            } else if (best != NULL) {
                i = best - g_chosenPlans;
                if (g_match.teams[g_match.state.side].units[g_planOrder[i]].object != NULL &&
                    g_match.state.actionsLeft == 1 && (*best)->flags != 0 &&
                    g_chosenPlans[g_planUnitCount - 1]->cost <=
                        g_match.teams[g_match.state.side].aur &&
                    (g_match.teams[g_match.state.side].aur - (*best)->cost >=
                         g_chosenPlans[g_planUnitCount - 1]->cost ||
                     ((*best)->flags & 1) || (*best)->score < 0)) {
                    best = &g_chosenPlans[g_planUnitCount - 1];
                }
            }
            if (g_bestPlanScore < total) {
                if (best == NULL) {
                    g_bestPlan = NULL;
                    g_planUnit = NULL;
                } else {
                    plan = *best;
                    if (plan->flags & 1) {
                    again:
                        if (((*best)->flags & 4) && (*best)->unk05 == 1 &&
                            ((*best)->flags & 0x48)) {
                            for (i = 0, placeB = g_chosenPlans; i < index; i++, placeB++) {
                                if (placeB != best && (other = *placeB) != NULL &&
                                    SAME_CELL(&(*best)->target, &other->to)) {
                                    if (other->flags != 0 && !(other->flags & 1)) {
                                        break;
                                    }
                                    if (own != NULL && SAME_CELL(&(*best)->target, own) &&
                                        (*best)->unk05 >= g_match.state.actionsLeft) {
                                        break;
                                    }
                                    best = placeB;
                                    if (other == plan) {
                                        break;
                                    }
                                    goto again;
                                }
                            }
                        }
                    }
                    g_bestPlan = *best;
                    g_planUnit = &g_match.teams[g_match.state.side]
                                      .units[g_planOrder[best - g_chosenPlans]];
                }
                g_bestPlanScore = total;
            }
            return;
        }
    }
    isNew = IsPlanned(g_planOrder[index]);
    flags &= ~2;
    if (isNew) {
        SearchPlans(index, NULL, 0);
        if (flags != 0) {
            return;
        }
        flags = 1;
    }
    other = g_unitPlans[g_planOrder[index]];
    for (i = 0; i < PLANS; i++, other++) {
        s8 leaves;

        if (other->score == NO_SCORE) {
            if (i == 0 && !isNew) {
                SearchPlans(index, NULL, 0);
            }
            break;
        }
        leaves = IsLeaving(other);
        if (leaves) {
            if (MAP_CELL(&other->target)->untriedSteps & 2) {
                continue;
            }
            if (!SAME_CELL(&other->target, &other->to)) {
                MAP_CELL(&other->target)->untriedSteps ^= 2;
            }
            if ((MAP_CELL(&other->target)->untriedSteps & 1) && !(other->flags & 4)) {
                flags |= 2;
            }
        }
        if (!isNew) {
            MAP_CELL(&other->to)->untriedSteps ^= 1;
        }
        SearchPlans(index, other, flags);
        if (!isNew) {
            MAP_CELL(&other->to)->untriedSteps ^= 1;
        }
        if (leaves) {
            if (!SAME_CELL(&other->target, &other->to)) {
                MAP_CELL(&other->target)->untriedSteps ^= 2;
            }
            flags &= ~2;
        }
    }
    CHECK_TIME();
}

void StartBestPlan(void)
{
    View view;
    MapPos pos;
    MapPos other;

    DropPlanned();
    if (g_bestPlan == NULL) {
        g_computerStep = 3;
        return;
    }
    ClearGroundCellMarks();
    GET_VIEW(&view)
    if (g_planUnit->object != NULL) {
        g_computerStep = 4;
        view.to = g_planUnit->position;
        if (g_bestPlan->flags == 0) {
            g_computerStep = 1;
        } else if (!(g_bestPlan->flags & 0x80)) {
            g_bestPlan->target = g_bestPlan->unk14;
        } else {
            g_bestPlan->unk14 = g_bestPlan->to;
            g_bestPlan->target = g_bestPlan->spawnCell;
            PositionToCell(&g_planUnit->position, &g_bestPlan->to);
            g_bestPlan->flags = 2;
        }
    } else {
        s16 number;
        s32 index;

        ClearCursorTargets();
        g_computerStep = 2;
        GetBaseCell(&pos, g_match.state.side);
        GetCellCentre(&pos, &view.to);
        number = g_planUnit->bias;
        index = AddUnit(&g_bestPlan->spawnCell, g_match.state.side, g_planUnit->character);
        g_planUnit = &g_match.teams[g_match.state.side].units[index];
        g_planUnit->bias = number;
        g_planUnit->object->nodeFlags |= NODE_HIDDEN;
        if (g_planUnit->object->unkC8 != NULL) {
            g_planUnit->object->unkC8->flags |= 5;
        }
    }
    g_flags &= ~0x2000;
    PositionToCell(&g_cameras[0].view.to, &pos);
    PositionToCell(&view.to, &other);
    if (pos.x != other.x || pos.y != other.y) {
        ResetCursor();
        ClearCursorTargets();
        MoveCameraTo(&view, 0);
    }
}

void ConsiderCell(Mover *mover, MapPos *to, s32 flags)
{
    s32 first = IsKeptAway(mover);
    MapCell *cell;
    s32 score;
    s32 distance;

    if (first) {
        flags &= ~0x48;
        if (flags == 0) {
            return;
        }
    }
    cell = MAP_CELL(to);
    mover->distance = cell->distance;
    mover->to = (CellRef *)to;
    mover->unk16 = flags;
    g_characterHandlers[mover->unit->character](NULL, 19, mover);
    flags &= ~0x80;
    if (first) {
        flags &= ~4;
    }
    if ((mover->unk16 = flags) != 0) {
        mover->cost = 0;
        mover->distance = cell->distance;
        if (mover->distance == 0 || (u32)mover->distance >= 0x1000) {
            score = RateCellEffect(mover);
        } else {
            s32 turns;

            mover->distance = 0;
            turns = GetBarrierTurns(mover->to, mover->unit->character);
            if (turns != 0) {
                mover->distance += (mover->info->movement << 12) * ((turns + 1) >> 1);
            }
            score = RateCellEffect(mover);
            mover->distance += mover->info->movement << 13;
        }
        distance = mover->distance;
        if (!(mover->unk16 & 0x10)) {
            if (mover->unk16 & 4) {
                distance -= 0x1000;
            }
        } else {
            distance -= 0x800;
        }
        AddPlan(mover, (MapPos *)mover->to, distance, mover->unk16 | 1, score);
    }
}

#ifndef NON_MATCHING
/* Name guessed. */
INCLUDE_ASM("build/cerberus/asm/nonmatchings/computer_player", FindPlans);
#else
/* What is left: the address of the owners is in a register before the last loop (1 word more). The
 * compiler moves it there only if the loop loads it twice, or uses it later than in the next
 * instruction: so the original had a second use that was removed afterwards. A pointer to the owners
 * set in the macro, with the column in a variable, comes to 5 words. */
void FindPlans(Mover *mover)
{
    Object *object;
    s32 cost;
    MapPos pos;
    s32 side;
    s32 holder;
    s32 i;
    MapPos *sources;
    s32 k;

    if (mover->unit->object == NULL) {
        g_match.teams[mover->side].aur -= g_characters[mover->unit->character].unk3E;
    }
    if (mover->unit->object == NULL) {
        mover->flags = 0;
    } else {
        mover->flags = GetCellStanding(mover->side, mover->leader->from);
    }
    if (mover->side != g_match.state.side || mover->unit->object == NULL ||
        !((g_match.state.movedUnits >> mover->index) & 1)) {
        mover->flags |= 1;
    }
    cost = BeginPowerUse(mover->side, mover->unit)->cost;
    if (g_match.teams[mover->side].aur >= cost &&
        (mover->side != g_match.state.side || mover->unit->object == NULL ||
         !((g_match.state.poweredUnits >> mover->index) & 1))) {
        mover->flags |= 2;
    }
    if (mover->unit->object == NULL) {
        g_match.teams[mover->side].aur += g_characters[mover->unit->character].unk3E;
    }
    mover->distance = 0;
    mover->to = (CellRef *)mover->leader->from;
    mover->unk16 = mover->flags;
    object = mover->unit->object;
    mover->unit->object = NULL;
    mover->unk1C = SimulateCellFights((MapPos *)mover->to, mover);
    mover->unit->object = (Object *)-1;
    mover->unk18 = SimulateCellFights((MapPos *)mover->to, mover);
    mover->unit->object = object;
    if (object != NULL && mover == mover->leader && GetBaseCell(&pos, mover->side) &&
        mover->unit->insaneTurns <= 0 && mover->unit->overloadTurns == 0 &&
        mover->unit->health < mover->unit->maxHealth >> 1) {
        s32 score = -mover->unk18 >> 1;

        if (score < 0) {
            score = 0;
        }
        score += ((mover->unit->maxHealth >> 2) - mover->unit->health) << 12;
        if (score > FAR) {
            score = FAR;
        }
        AddPlan(mover, mover->from, 0, 0, score);
    }
    for (i = 0; i < 2; i++) {
        s32 j;
        TeamUnit *unit;

        for (j = 0, unit = g_match.teams[i].units; j < TEAM_SLOTS; j++, unit++) {
            if (unit->health > 0 && (unit->object != NULL || unit == mover->unit)) {
                s32 flags;

                PositionToCell(&unit->position, &pos);
                if (unit == mover->unit) {
                    flags = mover->flags & ~3;
                } else {
                    flags = GetCellStanding(mover->side, &pos);
                }
                ConsiderCell(mover, &pos, flags);
            }
        }
        if (GetBaseCell(&pos, i)) {
            GET_CELL_OWNER(&pos, &side, &holder);
            if ((u32)side >= 2) {
                ConsiderCell(mover, &pos, i == mover->side ? 8 : 0x20);
            }
        }
    }
    sources = g_match.state.aurSites;
    for (k = 0; k < TEAM_UNITS; k++) {
        if (sources[k].x != -1) {
            GET_CELL_OWNER(&sources[k], &side, &holder);
            if ((u32)side >= 2) {
                ConsiderCell(mover, &sources[k], 0x40);
            }
        }
    }
}
#endif

void PlanTurn(void)
{
    s32 result = setjmp(g_searchAbort);

    if (result != -1) {
        if (result == 0) {
            MapPos from;
            Mover mover;
            MapPos pos;
            s32 side;
            s32 i;
            TeamUnit *unit;

            g_searchTicks = SCRATCHPAD->ticks;
            for (side = 0; side < 2; side++) {
                for (i = 0, unit = g_match.teams[side].units; i < TEAM_UNITS; i++, unit++) {
                    if (unit->health > 0 && unit->insaneTurns <= 0) {
                        PositionToCell(&unit->position, &pos);
                        SpreadCellDistances(&pos, MeasureUnitStep, (i << 16) | (side & 0xFFFF));
                    }
                }
            }
            side = g_match.state.side;
            mover.side = side;
            mover.leader = &mover;
            mover.from = &from;
#ifdef PORT
            /* BUG: FindPlans can read the cost of the first unit before it is set. On the console, this
             * is what earlier calls left on the stack: most often this address, which counts as a
             * cost far below 0, so that the unit's way back to its base looks very good. */
            mover.cost = (s32)&g_match.state.side;
#endif
            for (i = 0, unit = g_match.teams[side].units; i < (u32)TEAM_SLOTS; i++, unit++) {
                if (unit->health > 0 && unit->insaneTurns <= 0) {
                    s32 j;
                    s32 count;

                    mover.unit = unit;
                    mover.index = i;
                    mover.info = &g_pieceInfo[unit->character];
                    PositionToCell(&unit->position, mover.from);
                    SpreadCellDistances(mover.from, ComputerMoveCost, (s32)&mover);
                    for (j = PLANS - 1; j >= 0; j--) {
                        g_unitPlans[i][j].score = NO_SCORE;
                    }
                    FindPlans(&mover);
                    count = PLANS;
                    do {
                        s32 last = 0;
                        Plan *a;

                        for (j = 0, a = g_unitPlans[i]; j < count - 1; j++, a++) {
                            if (a[0].score < a[1].score) {
                                Plan swap = a[0];

                                a[0] = a[1];
                                a[1] = swap;
                                last = j + 1;
                            }
                        }
                        count = last;
                    } while (count != 0);
                }
            }
            SearchPlans(-1, NULL, 0);
        }
        StartBestPlan();
    }
}

__inline__ void ResetComputer(void)
{
    g_computerStep = 0;
    g_computerTime = 0;
    func_8003F760();
    FillData((u8 *)g_computerButtons, 0, 8);
    g_bestPlan = NULL;
}

void UpdateComputer(s32 player, s32 *flags)
{
    MapPos pos;
    View view;
    s32 i;
    s32 count;
    TeamUnit *unit;

    if (g_turn.phase < -1 || g_turn.state == 5 ||
        (g_turn.state == 1 && g_computerStep >= 5)) {
        *flags &= ~2;
        ResetComputer();
        return;
    }
    if (SCRATCHPAD->time < g_computerTime || g_match.state.actionsLeft == 0 || (*flags & 2) ||
        player == 1) {
        return;
    }
    switch (g_computerStep) {
    case 0:
        count = 0;
        for (i = 0, unit = g_match.teams[g_match.state.side].units; i < TEAM_UNITS;
             i++, unit++) {
            if (unit->health > 0) {
                count++;
            }
        }
        if (GetBaseCell(&pos, g_match.state.side)) {
            count++;
            AddPlannedUnits();
        }
        if (count == 0) {
            break;
        }
        count = 0;
        for (i = 0, unit = g_match.teams[1 - g_match.state.side].units; i < TEAM_UNITS;
             i++, unit++) {
            if (unit->health > 0) {
                count++;
            }
        }
        if (GetBaseCell(&pos, 1 - g_match.state.side)) {
            count++;
        }
        if (count == 0) {
            DropPlanned();
            break;
        }
        *flags |= 2;
        PlanTurn();
        *flags &= ~2;
        break;
    case 1:
        if (GetCameraWait() != 0) {
            break;
        }
        RetireUnit(g_match.state.side,
                      g_planUnit - g_match.teams[g_match.state.side].units);
        g_computerStep = 5;
        break;
    case 2:
        if (GetCameraWait() != 0) {
            break;
        }
        if (!(g_planUnit->object->nodeFlags & NODE_HIDDEN)) {
            g_computerStep = 5;
            g_match.teams[g_match.state.side].totals[TOTAL_WARRIORS]++;
        } else {
            MapPos other;

            ClearGroundCellMarks();
            ResetCursor();
            ClearCursorTargets();
            QueueBankSfx(g_strategySounds, 17);
            g_planUnit->object->nodeFlags &= ~NODE_HIDDEN;
            if (g_planUnit->object->unkC8 != NULL) {
                g_planUnit->object->unkC8->flags &= ~1;
            }
            g_match.teams[g_match.state.side].aur -=
                g_characters[g_planUnit->character].unk3E;
            PositionToCell(&g_cameras[0].view.to, &pos);
            PositionToCell(&g_planUnit->position, &other);
            if (!SAME_CELL(&pos, &other)) {
                GET_VIEW(&view)
                view.to = g_planUnit->position;
                MoveCameraTo(&view, 0);
            }
            g_computerTime = SCRATCHPAD->time + 60;
        }
        break;
    case 3:
        if (GetCameraWait() != 0) {
            break;
        }
        if (g_match.state.actionsLeft == 3) {
            MapPos other;

            GET_VIEW(&view)
            SelectLivingUnit(&g_match.teams[g_match.state.side]);
            view.to = g_match.teams[g_match.state.side].current == TEAM_UNITS
                          ? *GetBasePosition(g_match.state.side)
                          : g_match.teams[g_match.state.side]
                                .units[g_match.teams[g_match.state.side].current]
                                .position;
            PositionToCell(&g_cameras[0].view.to, &pos);
            PositionToCell(&view.to, &other);
            if (!SAME_CELL(&pos, &other)) {
                MoveCameraTo(&view, 0);
                break;
            }
        }
        g_match.state.actionsLeft = 0;
        break;
    case 4:
        if (g_flags & 0x6000) {
            break;
        }
        if (GetCameraWait() != 0) {
            break;
        }
        if (g_turn.state == 3) {
            if (g_turn.action == 0) {
                g_turn.action = -1;
                GetCellCentre(&g_bestPlan->spawnCell, &D_8011BF0C[0]->object->position);
                g_computerStep = 5;
                g_computerTime = SCRATCHPAD->time + 30;
            }
        } else if (g_turn.state == 6) {
            g_computerStep = 6;
            g_computerTime = SCRATCHPAD->time + 30;
        } else if (g_turn.state == 1 && (g_turn.action & 1)) {
            PositionToCell(&g_cameras[0].view.to, &pos);
            if (!SAME_CELL(&pos, &g_bestPlan->to)) {
                GET_VIEW(&view)
                GetCellCentre(&g_bestPlan->to, &view.to);
                MoveCameraTo(&view, 0);
                g_computerTime = SCRATCHPAD->time + 60;
            } else if ((g_turn.action & 2) || !(g_bestPlan->flags & 1)) {
                g_computerButtons[g_match.state.side] = 0x80;
                g_computerTime = SCRATCHPAD->time + 2;
            } else if (player == 2 && !(*flags & 1)) {
                g_computerButtons[g_match.state.side] = 0x40;
                g_computerTime = SCRATCHPAD->time + 2;
            }
        }
        break;
    case 5:
        if (g_turn.state != 8) {
            break;
        }
        for (i = 0; i < g_targetCellCount; i++) {
            if (SAME_CELL(&g_bestPlan->unk14, &g_targetCells[i])) {
                g_computerStep = 7;
                break;
            }
        }
        g_targetCellCount = 0;
        if (g_computerStep == 7 && !(g_bestPlan->flags & 2)) {
            g_targetCellCount = 1;
            g_targetCells[0] = g_bestPlan->unk14;
            g_computerTime = SCRATCHPAD->time + 60;
        } else {
            g_computerButtons[g_match.state.side] = 0x10;
        }
        break;
    case 6:
    case 7:
        if (GetCameraWait() != 0) {
            break;
        }
        PositionToCell(&g_cameras[0].view.to, &pos);
        if (!SAME_CELL(&pos, &g_bestPlan->unk14)) {
            GET_VIEW(&view)
            GetCellCentre(&g_bestPlan->unk14, &view.to);
            MoveCameraTo(&view, 0);
            g_computerTime = SCRATCHPAD->time + 60;
        } else {
            g_computerButtons[g_match.state.side] = 0x40;
            if (!SAME_CELL(&pos, &g_bestPlan->target)) {
                g_bestPlan->unk14 = g_bestPlan->target;
            }
        }
        break;
    }
}

void SetBattleHealth(s32 side, s32 health)
{
    if (g_flags & 0x40000) {
        g_match.teams[side].units[g_sidePieces[side][GetCurrentChoice(side)].unit].health = health;
    }
}

s32 ChooseComputerFighter(s32 side, s32 entry, s32 enemy, s32 terrain)
{
    return !(g_flags & 0x40000) ? 0 : RateTerrainFights(side, entry, enemy, terrain);
}

void SteerComputerWalk(Object *object, s32 side)
{
    if (side == g_match.state.side && g_turn.state == 3 && g_turn.action == -1) {
        if (g_time < g_computerTime) {
            g_playerButtons[side] = 0;
        } else {
            Vec3 to;

            g_playerButtons[side] &= 0x40;
            g_movePathLength = 0;
            PositionToCell(&object->position, g_movePath);
            GetCellCentre(g_movePath, &to);
            TrimMovePath(&D_8011BF0C[0]->object->position);
            object->lastStep.x = to.x - object->position.x;
            object->lastStep.y = to.y - object->position.y;
            object->lastStep.z = to.z - object->position.z;
            if (FixedMul(object->lastStep.x, object->lastStep.x, 12) +
                        FixedMul(object->lastStep.z, object->lastStep.z, 12) <=
                    0x4000 ||
                FixedMul(object->lastStep.x, object->velocity.x, 12) +
                        FixedMul(object->lastStep.z, object->velocity.z, 12) <
                    0) {
                if (g_movePathLength == 0) {
                    g_movePathLength = 0;
                    PositionToCell(&D_8011BF0C[0]->position, g_movePath);
                    TrimMovePath(&object->position);
                    g_playerButtons[side] = 0x40;
                    return;
                }
                GetCellCentre(&g_movePath[1], &to);
                object->lastStep.x = to.x - object->position.x;
                object->lastStep.y = to.y - object->position.y;
                object->lastStep.z = to.z - object->position.z;
            }
            g_playerButtons[side] |= PAD_LEFT | PAD_RIGHT;
        }
    }
}

s32 TakeComputerButtons(s32 side)
{
    s32 buttons = g_computerButtons[side];

    g_computerButtons[side] = 0;
    return buttons;
}

void SpuInit(void)
{
    _SpuInit(0);
}
