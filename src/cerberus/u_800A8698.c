#include "common.h"
#include "u_8002F7F4.h"
#include "u_8003A648.h"
#include "u_800539F8.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_8005E2E4.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "u_80083BBC.h"
#include "u_8008824C.h"
#include "u_80098270.h"
#include "u_80099EA8.h"
#include "u_800821EC.h"
#include "u_800A8698.h"

s32 D_800DE890; /* the best sum of scores so far */
s32 D_800DE894; /* how many more combinations to look at */
s32 D_800DE898; /* how many of D_801183E0 are used */
u32 D_800DE89C; /* SCRATCHPAD->ticks when CHECK_TIME last let the game go on */
u8 D_800DE8A0;
u32 D_800DE8A4; /* SCRATCHPAD->time of the next step */
TeamUnit *D_800DE8A8; /* the piece that was chosen */
Plan *D_800DE8B4;     /* and what to do with it */

#define FAR 0x32000

/* Leaves the search when it takes longer than a frame. */
#define CHECK_TIME()                                                          \
    do {                                                                      \
        if (SCRATCHPAD->ticks - D_800DE89C >= 2) {                            \
            if (!func_8009A070() || !(SCRATCHPAD->flags & 2)) {               \
                longjmp(D_80118464, -1);                                      \
            }                                                                 \
            D_800DE89C = SCRATCHPAD->ticks;                                   \
        }                                                                     \
    } while (0)

/* The length of a vector whose square may be too large for a signed number. */
#define VEC_LENGTH_LONG(v)                                                    \
    (VEC_DOT(v, v) < 0 ? SquareRoot12((u32)VEC_DOT(v, v) >> 2) << 1           \
                       : SquareRoot12(VEC_DOT(v, v)))

/* The view as it is now, but from a distance instead of a place. */
#define GET_VIEW(view)                                                        \
    {                                                                         \
        *(view) = D_80124768;                                                 \
        VEC_SUBTRACT(&(view)->from, &(view)->to);                             \
        (view)->from.x = VEC_LENGTH_LONG(&(view)->from);                      \
    }

/* Takes away the pieces that were only thought of. */
static __inline__ void DropPlanned(void)
{
    TeamUnit *unit = D_8011C1C8.teams[D_8011C1C8.state.side].units;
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
    return D_8011C1C8.teams[D_8011C1C8.state.side].units[unit].object == NULL;
}

/* Whether a plan takes a cell with something on it. */
static __inline__ s8 IsLeaving(Plan *plan)
{
    s8 result = (plan->flags & 0x50) == 0x40;

    return result;
}

/* Whether a unit has its turn after another one in D_801183E0. */
static __inline__ s8 ComesAfter(u8 *a, u8 *b)
{
    s8 result;

    if (D_8011C1C8.teams[D_8011C1C8.state.side].units[*a].object == NULL) {
        if (D_8011C1C8.teams[D_8011C1C8.state.side].units[*b].object != NULL) {
            result = 1;
        } else {
            result = D_80118494[*a][0].score > D_80118494[*b][0].score;
        }
    } else if (D_8011C1C8.teams[D_8011C1C8.state.side].units[*b].object == NULL) {
        result = 0;
    } else {
        result = D_80118494[*a][0].score < D_80118494[*b][0].score;
    }
    return result;
}

#define SAME_CELL(a, b) ((a)->x == (b)->x && (a)->y == (b)->y)

/* How far a piece is into its turn when it gets to a cell. */
static __inline__ s32 StepsInTurn(MapPos *pos, PieceInfo *info)
{
    return (MAP_CELL(pos)->distance >> 12) % info->power;
}

/* Whether the piece may not go to the cells of the sides: it is held, or its side has no cell. */
static __inline__ s8 IsKeptAway(Mover *mover)
{
    MapPos home;
    s8 result = 0;

    if (mover->unit->unk01 != 0 || !func_80079224(&home, mover->side)) {
        result = 1;
    }
    return result;
}

s32 func_800A8698(CellRef *from, CellRef *to, Mover *mover)
{
    s32 cost;
    s32 effect;
    s32 unit;

    if (to == NULL || to == from) {
        CHECK_TIME();
        return 0;
    }
    if (mover->unit->object == NULL && from->x == mover->from->x && from->y == mover->from->y) {
        cost = func_8007B93C(to, mover->info, mover->leader->unit->character) < 0 ? 1 : FAR;
    } else {
        cost = func_8003FB30((MapPos *)from, (MapPos *)to, mover->info);
        if (cost == NO_DISTANCE) {
            cost = FAR;
        } else {
            effect = mover->info->terrain[MAP_CELL(to)->terrain].effect;
            if (cost < 0 || (func_8003CBEC(1 - mover->side, (MapPos *)from) != NO_UNIT &&
                             mover->info->unk06 == 0)) {
                s32 over = StepsInTurn((MapPos *)from, mover->info) - 1;

                cost = (mover->info->power - over) << 12;
            }
            if (mover->info->power == 1) {
                if (MAP_CELL(from)->distance != 0 &&
                    func_8003CBEC(mover->side, (MapPos *)from) != NO_UNIT) {
                    return FAR;
                }
            } else {
                unit = func_8003CBEC(mover->side, (MapPos *)to);
                if (unit != NO_UNIT || effect == 7) {
                    if (cost >> 12 ==
                        mover->info->power - StepsInTurn((MapPos *)from, mover->info)) {
                        if (effect == 7) {
                            return FAR;
                        }
                        cost += 0x1000;
                    }
                } else if (func_8003CBEC(1 - mover->side, (MapPos *)to) != unit &&
                           MAP_CELL(from)->distance != 0 &&
                           func_8003CBEC(mover->side, (MapPos *)from) != unit) {
                    cost += (mover->info->power * 3) << 12;
                }
            }
        }
    }
    return cost;
}

s32 func_800A8B70(MapPos *from, MapPos *to, u32 piece)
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
    info = &D_800DE980[D_8011C1C8.teams[side].units[unit].character];
    cost = func_8003FB30(from, to, info);
    if (cost == NO_DISTANCE || cost < 0) {
        if ((u32)MAP_CELL(from)->distance >= FAR) {
            return cost;
        }
        cost = FAR;
    } else {
        if (cost > 0x1000 && side != D_8011C1C8.state.side &&
            (func_80078604((CellRef *)to, -1) & 1)) {
            cost -= info->power << 12;
        }
        if (func_8003CBEC(1 - side, from) == NO_UNIT || info->unk06 != 0) {
            return cost;
        }
        cost += 0x6000;
    }
    return cost;
}

s32 func_800A8E20(void)
{
    return (s16)((u32)func_8005BAE0() % 0x1400 - 0xA00);
}

void func_800A8E6C(void)
{
    MapPos home;
    s32 i;

    if (func_8007B420(D_8011C1C8.state.side)) {
        func_80079224(&home, D_8011C1C8.state.side);
        for (i = 0; i < 16; i++) {
            if ((D_8011C1C8.teams[D_8011C1C8.state.side].characters >> i) & 1) {
                s32 j;

                for (j = 0; j < D_800DE914; j++) {
                    if (func_8003A648(D_8011C1C8.state.side, i, (CellRef *)&D_80123E3C[j]) == 0) {
                        s32 unit = func_80079318(NULL, D_8011C1C8.state.side, i);

                        if (unit >= 0) {
                            func_8003A700(
                                &home,
                                &D_8011C1C8.teams[D_8011C1C8.state.side].units[unit].position);
                            break;
                        }
                    }
                }
            }
        }
    }
}

void func_800A8FDC(s32 index, Plan *plan, s32 flags)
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

        D_800DE890 = NO_SCORE;
        D_800DE8B4 = NULL;
        D_800DE8A8 = NULL;
        D_800DE894 = 2500;
        D_800DE898 = 0;
        index = 0;
        for (i = 0; i < TEAM_SLOTS; i++) {
            if (D_8011C1C8.teams[D_8011C1C8.state.side].units[i].health > 0 &&
                (D_8011C1C8.teams[D_8011C1C8.state.side].units + i)->unk02 <= 0) {
                D_801183E0[D_800DE898++] = i;
                for (k = 0, other = D_80118494[i]; k < PLANS; k++, other++) {
                    if (other->score <= NO_SCORE) {
                        break;
                    }
                    MAP_CELL(&other->to)->unk04 &= ~1;
                    MAP_CELL(&other->target)->unk04 &= ~2;
                }
            }
        }
        count = D_800DE898;
        if (count == 0) {
            return;
        }
        do {
            s32 last = 0;

            j = 0;
            if (j < count - 1) {
                u8 *b = &D_801183E0[1];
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
        D_801183FC[index++] = plan;
        if (plan != NULL && (flags & 2)) {
            Plan **from = &D_801183FC[index - 1];

        follow:
            for (i = 0, placeA = D_801183FC; i < index; i++, placeA++) {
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
        if (index == D_800DE898) {
            Plan **best;
            MapPos *own;
            s32 total;

            if (--D_800DE894 == 0) {
                longjmp(D_80118464, 1);
            }
            own = &home;
            if (!func_80079224(own, D_8011C1C8.state.side)) {
                own = NULL;
            }
            best = NULL;
            total = 0;
            for (i = 0, placeB = D_801183FC; i < index; i++, placeB++) {
                other = *placeB;
                if (other != NULL) {
                    total += other->score;
                    if (((other->flags & 3) || other->flags == 0) &&
                        (own == NULL || (other->flags != 0 && !(other->flags & 1)) ||
                         !SAME_CELL(&other->to, own)) &&
                        other->cost <= D_8011C1C8.teams[D_8011C1C8.state.side].unk04 &&
                        (best == NULL || (*best)->score < other->score)) {
                        best = placeB;
                    }
                }
            }
            if (!(flags & 1)) {
                total -= 0x64000;
            } else if (best != NULL) {
                i = best - D_801183FC;
                if (D_8011C1C8.teams[D_8011C1C8.state.side].units[D_801183E0[i]].object != NULL &&
                    D_8011C1C8.state.highlight == 1 && (*best)->flags != 0 &&
                    D_801183FC[D_800DE898 - 1]->cost <=
                        D_8011C1C8.teams[D_8011C1C8.state.side].unk04 &&
                    (D_8011C1C8.teams[D_8011C1C8.state.side].unk04 - (*best)->cost >=
                         D_801183FC[D_800DE898 - 1]->cost ||
                     ((*best)->flags & 1) || (*best)->score < 0)) {
                    best = &D_801183FC[D_800DE898 - 1];
                }
            }
            if (D_800DE890 < total) {
                if (best == NULL) {
                    D_800DE8B4 = NULL;
                    D_800DE8A8 = NULL;
                } else {
                    plan = *best;
                    if (plan->flags & 1) {
                    again:
                        if (((*best)->flags & 4) && (*best)->unk05 == 1 &&
                            ((*best)->flags & 0x48)) {
                            for (i = 0, placeB = D_801183FC; i < index; i++, placeB++) {
                                if (placeB != best && (other = *placeB) != NULL &&
                                    SAME_CELL(&(*best)->target, &other->to)) {
                                    if (other->flags != 0 && !(other->flags & 1)) {
                                        break;
                                    }
                                    if (own != NULL && SAME_CELL(&(*best)->target, own) &&
                                        (*best)->unk05 >= D_8011C1C8.state.highlight) {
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
                    D_800DE8B4 = *best;
                    D_800DE8A8 = &D_8011C1C8.teams[D_8011C1C8.state.side]
                                      .units[D_801183E0[best - D_801183FC]];
                }
                D_800DE890 = total;
            }
            return;
        }
    }
    isNew = IsPlanned(D_801183E0[index]);
    flags &= ~2;
    if (isNew) {
        func_800A8FDC(index, NULL, 0);
        if (flags != 0) {
            return;
        }
        flags = 1;
    }
    other = D_80118494[D_801183E0[index]];
    for (i = 0; i < PLANS; i++, other++) {
        s8 leaves;

        if (other->score == NO_SCORE) {
            if (i == 0 && !isNew) {
                func_800A8FDC(index, NULL, 0);
            }
            break;
        }
        leaves = IsLeaving(other);
        if (leaves) {
            if (MAP_CELL(&other->target)->unk04 & 2) {
                continue;
            }
            if (!SAME_CELL(&other->target, &other->to)) {
                MAP_CELL(&other->target)->unk04 ^= 2;
            }
            if ((MAP_CELL(&other->target)->unk04 & 1) && !(other->flags & 4)) {
                flags |= 2;
            }
        }
        if (!isNew) {
            MAP_CELL(&other->to)->unk04 ^= 1;
        }
        func_800A8FDC(index, other, flags);
        if (!isNew) {
            MAP_CELL(&other->to)->unk04 ^= 1;
        }
        if (leaves) {
            if (!SAME_CELL(&other->target, &other->to)) {
                MAP_CELL(&other->target)->unk04 ^= 2;
            }
            flags &= ~2;
        }
    }
    CHECK_TIME();
}

void func_800A9C98(void)
{
    View view;
    MapPos pos;
    MapPos other;

    DropPlanned();
    if (D_800DE8B4 == NULL) {
        D_800DE8A0 = 3;
        return;
    }
    func_80078F34();
    GET_VIEW(&view)
    if (D_800DE8A8->object != NULL) {
        D_800DE8A0 = 4;
        view.to = D_800DE8A8->position;
        if (D_800DE8B4->flags == 0) {
            D_800DE8A0 = 1;
        } else if (!(D_800DE8B4->flags & 0x80)) {
            D_800DE8B4->target = D_800DE8B4->unk14;
        } else {
            D_800DE8B4->unk14 = D_800DE8B4->to;
            D_800DE8B4->target = D_800DE8B4->unk10;
            func_8003C8F4(&D_800DE8A8->position, &D_800DE8B4->to);
            D_800DE8B4->flags = 2;
        }
    } else {
        s16 number;
        s32 index;

        func_8003CCF0();
        D_800DE8A0 = 2;
        func_80079224(&pos, D_8011C1C8.state.side);
        func_8003A700(&pos, &view.to);
        number = D_800DE8A8->unk0E;
        index = func_80079318(&D_800DE8B4->unk10, D_8011C1C8.state.side, D_800DE8A8->character);
        D_800DE8A8 = &D_8011C1C8.teams[D_8011C1C8.state.side].units[index];
        D_800DE8A8->unk0E = number;
        D_800DE8A8->object->nodeFlags |= NODE_VISIBLE;
        if (D_800DE8A8->object->unkC8 != NULL) {
            D_800DE8A8->object->unkC8->flags |= 5;
        }
    }
    SCRATCHPAD->flags &= ~0x2000;
    func_8003C8F4(&D_80124768.to, &pos);
    func_8003C8F4(&view.to, &other);
    if (pos.x != other.x || pos.y != other.y) {
        func_8003CD1C();
        func_8003CCF0();
        func_80031220(&view, 0);
    }
}

void func_800AA13C(Mover *mover, MapPos *to, s32 flags)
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
    D_800C9170[mover->unit->character](NULL, 19, mover);
    flags &= ~0x80;
    if (first) {
        flags &= ~4;
    }
    if ((mover->unk16 = flags) != 0) {
        mover->cost = 0;
        mover->distance = cell->distance;
        if (mover->distance == 0 || (u32)mover->distance >= 0x1000) {
            score = func_800A81B0(mover);
        } else {
            s32 turns;

            mover->distance = 0;
            turns = func_80078604(mover->to, mover->unit->character);
            if (turns != 0) {
                mover->distance += (mover->info->power << 12) * ((turns + 1) >> 1);
            }
            score = func_800A81B0(mover);
            mover->distance += mover->info->power << 13;
        }
        distance = mover->distance;
        if (!(mover->unk16 & 0x10)) {
            if (mover->unk16 & 4) {
                distance -= 0x1000;
            }
        } else {
            distance -= 0x800;
        }
        func_800A7284(mover, (MapPos *)mover->to, distance, mover->unk16 | 1, score);
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800A8698", func_800AA370);
#else
/* What is left: the address of the owners is in a register before the last loop (1 word more). */
void func_800AA370(Mover *mover)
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
        D_8011C1C8.teams[mover->side].unk04 -= ((Side *)D_800DE8EC)[mover->unit->character].unk3E;
    }
    if (mover->unit->object == NULL) {
        mover->flags = 0;
    } else {
        mover->flags = func_800A5CB4(mover->side, mover->leader->from);
    }
    if (mover->side != D_8011C1C8.state.side || mover->unit->object == NULL ||
        !((D_8011C1C8.state.first >> mover->index) & 1)) {
        mover->flags |= 1;
    }
    cost = func_8007DE2C(mover->side, mover->unit)->cost;
    if (D_8011C1C8.teams[mover->side].unk04 >= cost &&
        (mover->side != D_8011C1C8.state.side || mover->unit->object == NULL ||
         !((D_8011C1C8.state.second >> mover->index) & 1))) {
        mover->flags |= 2;
    }
    if (mover->unit->object == NULL) {
        D_8011C1C8.teams[mover->side].unk04 += ((Side *)D_800DE8EC)[mover->unit->character].unk3E;
    }
    mover->distance = 0;
    mover->to = (CellRef *)mover->leader->from;
    mover->unk16 = mover->flags;
    object = mover->unit->object;
    mover->unit->object = NULL;
    mover->unk1C = func_800A5ED4((MapPos *)mover->to, mover);
    mover->unit->object = (Object *)-1;
    mover->unk18 = func_800A5ED4((MapPos *)mover->to, mover);
    mover->unit->object = object;
    if (object != NULL && mover == mover->leader && func_80079224(&pos, mover->side) &&
        mover->unit->unk02 <= 0 && mover->unit->unk01 == 0 &&
        mover->unit->health < mover->unit->maxHealth >> 1) {
        s32 score = -mover->unk18 >> 1;

        if (score < 0) {
            score = 0;
        }
        score += ((mover->unit->maxHealth >> 2) - mover->unit->health) << 12;
        if (score > FAR) {
            score = FAR;
        }
        func_800A7284(mover, mover->from, 0, 0, score);
    }
    for (i = 0; i < 2; i++) {
        s32 j;
        TeamUnit *unit;

        for (j = 0, unit = D_8011C1C8.teams[i].units; j < TEAM_SLOTS; j++, unit++) {
            if (unit->health > 0 && (unit->object != NULL || unit == mover->unit)) {
                s32 flags;

                func_8003C8F4(&unit->position, &pos);
                if (unit == mover->unit) {
                    flags = mover->flags & ~3;
                } else {
                    flags = func_800A5CB4(mover->side, &pos);
                }
                func_800AA13C(mover, &pos, flags);
            }
        }
        if (func_80079224(&pos, i)) {
            GET_CELL_OWNER(&pos, &side, &holder);
            if ((u32)side >= 2) {
                func_800AA13C(mover, &pos, i == mover->side ? 8 : 0x20);
            }
        }
    }
    sources = D_8011C1C8.state.sources;
    for (k = 0; k < TEAM_UNITS; k++) {
        if (sources[k].x != -1) {
            GET_CELL_OWNER(&sources[k], &side, &holder);
            if ((u32)side >= 2) {
                func_800AA13C(mover, &sources[k], 0x40);
            }
        }
    }
}
#endif

void func_800AA8FC(void)
{
    s32 result = setjmp(D_80118464);

    if (result != -1) {
        if (result == 0) {
            MapPos from;
            Mover mover;
            MapPos pos;
            s32 side;
            s32 i;
            TeamUnit *unit;

            D_800DE89C = SCRATCHPAD->ticks;
            for (side = 0; side < 2; side++) {
                for (i = 0, unit = D_8011C1C8.teams[side].units; i < TEAM_UNITS; i++, unit++) {
                    if (unit->health > 0 && unit->unk02 <= 0) {
                        func_8003C8F4(&unit->position, &pos);
                        func_8003F778(&pos, func_800A8B70, (i << 16) | (side & 0xFFFF));
                    }
                }
            }
            side = D_8011C1C8.state.side;
            mover.side = side;
            mover.leader = &mover;
            mover.from = &from;
            for (i = 0, unit = D_8011C1C8.teams[side].units; i < (u32)TEAM_SLOTS; i++, unit++) {
                if (unit->health > 0 && unit->unk02 <= 0) {
                    s32 j;
                    s32 count;

                    mover.unit = unit;
                    mover.index = i;
                    mover.info = &D_800DE980[unit->character];
                    func_8003C8F4(&unit->position, mover.from);
                    func_8003F778(mover.from, func_800A8698, (s32)&mover);
                    for (j = PLANS - 1; j >= 0; j--) {
                        D_80118494[i][j].score = NO_SCORE;
                    }
                    func_800AA370(&mover);
                    count = PLANS;
                    do {
                        s32 last = 0;
                        Plan *a;

                        for (j = 0, a = D_80118494[i]; j < count - 1; j++, a++) {
                            Plan *b = a + 1;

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
            func_800A8FDC(-1, NULL, 0);
        }
        func_800A9C98();
    }
}

__inline__ void func_800AAC14(void)
{
    D_800DE8A0 = 0;
    D_800DE8A4 = 0;
    func_8003F760();
    func_80098F48((u8 *)D_800DE8AC, 0, 8);
    D_800DE8B4 = NULL;
}

void func_800AAC54(s32 player, s32 *flags)
{
    MapPos pos;
    View view;
    s32 i;
    s32 count;
    TeamUnit *unit;

    if (D_8011BE5C.unk03 < -1 || D_8011BE5C.state == 5 ||
        (D_8011BE5C.state == 1 && D_800DE8A0 >= 5)) {
        *flags &= ~2;
        func_800AAC14();
        return;
    }
    if (SCRATCHPAD->time < D_800DE8A4 || D_8011C1C8.state.highlight == 0 || (*flags & 2) ||
        player == 1) {
        return;
    }
    switch (D_800DE8A0) {
    case 0:
        count = 0;
        for (i = 0, unit = D_8011C1C8.teams[D_8011C1C8.state.side].units; i < TEAM_UNITS;
             i++, unit++) {
            if (unit->health > 0) {
                count++;
            }
        }
        if (func_80079224(&pos, D_8011C1C8.state.side)) {
            count++;
            func_800A8E6C();
        }
        if (count == 0) {
            break;
        }
        count = 0;
        for (i = 0, unit = D_8011C1C8.teams[1 - D_8011C1C8.state.side].units; i < TEAM_UNITS;
             i++, unit++) {
            if (unit->health > 0) {
                count++;
            }
        }
        if (func_80079224(&pos, 1 - D_8011C1C8.state.side)) {
            count++;
        }
        if (count == 0) {
            DropPlanned();
            break;
        }
        *flags |= 2;
        func_800AA8FC();
        *flags &= ~2;
        break;
    case 1:
        if (func_800311E8() != 0) {
            break;
        }
        func_8006F2AC(D_8011C1C8.state.side,
                      D_800DE8A8 - D_8011C1C8.teams[D_8011C1C8.state.side].units);
        D_800DE8A0 = 5;
        break;
    case 2:
        if (func_800311E8() != 0) {
            break;
        }
        if (!(D_800DE8A8->object->nodeFlags & NODE_VISIBLE)) {
            D_800DE8A0 = 5;
            D_8011C1C8.teams[D_8011C1C8.state.side].unk08++;
        } else {
            MapPos other;

            func_80078F34();
            func_8003CD1C();
            func_8003CCF0();
            func_8005CBDC(D_800DE9B0, 17);
            D_800DE8A8->object->nodeFlags &= ~NODE_VISIBLE;
            if (D_800DE8A8->object->unkC8 != NULL) {
                D_800DE8A8->object->unkC8->flags &= ~1;
            }
            D_8011C1C8.teams[D_8011C1C8.state.side].unk04 -=
                ((Side *)D_800DE8EC)[D_800DE8A8->character].unk3E;
            func_8003C8F4(&D_80124768.to, &pos);
            func_8003C8F4(&D_800DE8A8->position, &other);
            if (!SAME_CELL(&pos, &other)) {
                GET_VIEW(&view)
                view.to = D_800DE8A8->position;
                func_80031220(&view, 0);
            }
            D_800DE8A4 = SCRATCHPAD->time + 60;
        }
        break;
    case 3:
        if (func_800311E8() != 0) {
            break;
        }
        if (D_8011C1C8.state.highlight == 3) {
            MapPos other;

            GET_VIEW(&view)
            func_8003B33C(&D_8011C1C8.teams[D_8011C1C8.state.side]);
            view.to = D_8011C1C8.teams[D_8011C1C8.state.side].current == TEAM_UNITS
                          ? *func_80079284(D_8011C1C8.state.side)
                          : D_8011C1C8.teams[D_8011C1C8.state.side]
                                .units[D_8011C1C8.teams[D_8011C1C8.state.side].current]
                                .position;
            func_8003C8F4(&D_80124768.to, &pos);
            func_8003C8F4(&view.to, &other);
            if (!SAME_CELL(&pos, &other)) {
                func_80031220(&view, 0);
                break;
            }
        }
        D_8011C1C8.state.highlight = 0;
        break;
    case 4:
        if (g_scratch.flags & 0x6000) {
            break;
        }
        if (func_800311E8() != 0) {
            break;
        }
        if (D_8011BE5C.state == 3) {
            if (D_8011BE5C.unk01 == 0) {
                D_8011BE5C.unk01 = -1;
                func_8003A700(&D_800DE8B4->unk10, &D_8011BF0C->object->position);
                D_800DE8A0 = 5;
                D_800DE8A4 = SCRATCHPAD->time + 30;
            }
        } else if (D_8011BE5C.state == 6) {
            D_800DE8A0 = 6;
            D_800DE8A4 = SCRATCHPAD->time + 30;
        } else if (D_8011BE5C.state == 1 && (D_8011BE5C.unk01 & 1)) {
            func_8003C8F4(&D_80124768.to, &pos);
            if (!SAME_CELL(&pos, &D_800DE8B4->to)) {
                GET_VIEW(&view)
                func_8003A700(&D_800DE8B4->to, &view.to);
                func_80031220(&view, 0);
                D_800DE8A4 = SCRATCHPAD->time + 60;
            } else if ((D_8011BE5C.unk01 & 2) || !(D_800DE8B4->flags & 1)) {
                D_800DE8AC[D_8011C1C8.state.side] = 0x80;
                D_800DE8A4 = SCRATCHPAD->time + 2;
            } else if (player == 2 && !(*flags & 1)) {
                D_800DE8AC[D_8011C1C8.state.side] = 0x40;
                D_800DE8A4 = SCRATCHPAD->time + 2;
            }
        }
        break;
    case 5:
        if (D_8011BE5C.state != 8) {
            break;
        }
        for (i = 0; i < D_800DE914; i++) {
            if (SAME_CELL(&D_800DE8B4->unk14, &D_80123E3C[i])) {
                D_800DE8A0 = 7;
                break;
            }
        }
        D_800DE914 = 0;
        if (D_800DE8A0 == 7 && !(D_800DE8B4->flags & 2)) {
            D_800DE914 = 1;
            D_80123E3C[0] = D_800DE8B4->unk14;
            D_800DE8A4 = SCRATCHPAD->time + 60;
        } else {
            D_800DE8AC[D_8011C1C8.state.side] = 0x10;
        }
        break;
    case 6:
    case 7:
        if (func_800311E8() != 0) {
            break;
        }
        func_8003C8F4(&D_80124768.to, &pos);
        if (!SAME_CELL(&pos, &D_800DE8B4->unk14)) {
            GET_VIEW(&view)
            func_8003A700(&D_800DE8B4->unk14, &view.to);
            func_80031220(&view, 0);
            D_800DE8A4 = SCRATCHPAD->time + 60;
        } else {
            D_800DE8AC[D_8011C1C8.state.side] = 0x40;
            if (!SAME_CELL(&pos, &D_800DE8B4->target)) {
                D_800DE8B4->unk14 = D_800DE8B4->target;
            }
        }
        break;
    }
}

void func_800ABDCC(s32 side, s32 health)
{
    if (SCRATCHPAD->flags & 0x40000) {
        D_8011C1C8.teams[side].units[D_8011DCF4[side][func_80060874(side)].unit].health = health;
    }
}

s32 func_800ABE70(void)
{
    return !(SCRATCHPAD->flags & 0x40000) ? 0 : func_800A57D0();
}

void func_800ABEAC(Object *object, s32 side)
{
    if (side == D_8011C1C8.state.side && D_8011BE5C.state == 3 && D_8011BE5C.unk01 == -1) {
        if (SCRATCHPAD->time < D_800DE8A4) {
            D_800DDD00[side] = 0;
        } else {
            Vec3 to;

            D_800DDD00[side] &= 0x40;
            D_800DE90C = 0;
            func_8003C8F4(&object->position, D_8011D670);
            func_8003A700(D_8011D670, &to);
            func_8003C1AC(&D_8011BF0C->object->position);
            object->unk40.x = to.x - object->position.x;
            object->unk40.y = to.y - object->position.y;
            object->unk40.z = to.z - object->position.z;
            if (FixedMul(object->unk40.x, object->unk40.x, 12) +
                        FixedMul(object->unk40.z, object->unk40.z, 12) <=
                    0x4000 ||
                FixedMul(object->unk40.x, object->velocity.x, 12) +
                        FixedMul(object->unk40.z, object->velocity.z, 12) <
                    0) {
                if (D_800DE90C == 0) {
                    D_800DE90C = 0;
                    func_8003C8F4(&D_8011BF0C->position, D_8011D670);
                    func_8003C1AC(&object->position);
                    D_800DDD00[side] = 0x40;
                    return;
                }
                func_8003A700(&D_8011D670[1], &to);
                object->unk40.x = to.x - object->position.x;
                object->unk40.y = to.y - object->position.y;
                object->unk40.z = to.z - object->position.z;
            }
            D_800DDD00[side] |= 0xA000;
        }
    }
}

s32 func_800AC118(s32 side)
{
    s32 buttons = D_800DE8AC[side];

    D_800DE8AC[side] = 0;
    return buttons;
}

void func_800AC134(void)
{
    _SpuInit(0);
}
