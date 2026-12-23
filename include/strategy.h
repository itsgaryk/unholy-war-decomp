#ifndef STRATEGY_H
#define STRATEGY_H

#include "object.h"
#include "world.h"
#include "cerberus/u_8001D088.h"

/* The length of a vector whose square may be too large for a signed number. */
#define VEC_LENGTH_LONG(v)                                                    \
    (VEC_DOT(v, v) < 0 ? SquareRoot12((u32)VEC_DOT(v, v) >> 2) << 1           \
                       : SquareRoot12(VEC_DOT(v, v)))

/*
 * Strategy mode: a map of six-sided cells, on which two sides of up to ten pieces take turns.
 *
 * A cell is named by a MapPos, whose axes are 60 degrees apart. The cells are stored in columns, so
 * the row has to be worked out: use MAP_ROW, or MAP_CELL for the cell itself.
 */

#define TEAM_UNITS 10 /* on the map */
#define TEAM_SLOTS 26 /* with the ones that the computer player thinks of placing */
#define MAP_SIZE 20
#define NO_UNIT 10          /* CellOwner.unit, and what GetCellUnit returns for nobody's cell */
#define NO_DISTANCE 0x7FFFF000 /* MapCell.distance: not reached */

typedef struct {
    s16 x; /* -1 for none */
    s16 y;
} MapPos;

/* A position on the map, with the faces of the ground there. */
typedef struct CellRef {
    s16 x;
    s16 y;
    s32 unk04;
    GroundFace *faces[2];
} CellRef;

/* One cell of the map. It lies on two faces of the ground. */
typedef struct MapCell {
    struct MapCell *next; /* in the list of cells to look at (SpreadCellDistances), OFF_LIST when done */
    u8 untriedSteps; /* bits: the steps not taken from here yet */
    s8 terrain; /* 0: no cell */
    s16 unk06;
    s32 distance; /* from the piece that is being moved (PowerRangeStep) */
    GroundFace *faces[2];
    u8 steps[2][10]; /* how far each piece of the two sides is from here (MeasureUnitStep) */
} MapCell;

#define OFF_LIST ((MapCell *)-1) /* MapCell.next */

typedef MapCell MapColumn[MAP_SIZE];

/* Behind the cells in the same file. */
typedef struct {
    s32 left;
    u32 cellSize; /* the size of a cell. Shifted right by 5 it goes into Object.unk74 to unk7A */
    s32 top;
    s32 right;
    u8 unk10[0xC];
    s32 width; /* in cells */
    s32 height;
} Map;

#define MAP_ROW(pos) ((pos)->y + ((pos)->x >> 1) + ((pos)->x & 1))
#define MAP_CELL(pos) (&g_mapCells[(pos)->x][MAP_ROW(pos)])

/* Puts the two faces of the ground under a cell in an array. */
#define GET_CELL_FACES(column, row, to)                                       \
    do {                                                                      \
        MapCell *cell_ = &g_mapCells[column][(row) + ((column) >> 1) + ((column) & 1)]; \
        (to)[0] = cell_->faces[0];                                            \
        (to)[1] = cell_->faces[1];                                            \
    } while (0)

#define SAME_CELL(a, b) ((a)->x == (b)->x && (a)->y == (b)->y)

/* Who holds a cell. */
typedef struct {
    s8 side; /* 0 or 1, anything else for nobody */
    s8 unit; /* index into Team.units, or NO_UNIT */
} CellOwner;

#define CELL_OWNER(pos) (&g_match.state.owners[(pos)->x][MAP_ROW(pos)])

/* Who holds a cell, and with which piece. Both go through a pointer. */
#define GET_CELL_OWNER(pos, sideTo, unitTo)                                   \
    do {                                                                      \
        CellOwner *owner_ = CELL_OWNER(pos);                                  \
        *(sideTo) = owner_->side;                                             \
        *(unitTo) = owner_->unit;                                             \
    } while (0)

/* Gives a cell to a piece, or to nobody with -1 for both. */
#define SET_CELL_OWNER(pos, newSide, newUnit)                                 \
    do {                                                                      \
        CellOwner *owner_ = CELL_OWNER(pos);                                  \
        owner_->side = (newSide);                                             \
        owner_->unit = (newUnit);                                             \
    } while (0)

/* Something that lasts for some turns on a cell (AddBarrier). */
typedef struct {
    s8 turns; /* 0: not used */
    s8 side;  /* 5 draws another object than the others */
    MapPos pos;
} CellEffect;

/* What the game keeps of a match in strategy mode. It is saved as a whole (SaveMatch). */
typedef struct {
    s8 actionsLeft; /* highlight the units with a bit in both masks */
    s8 side;      /* whose turn it is? Negative before the first */
    u16 turn;
    s16 unk04;
    s16 mapNumber;
    u16 movedUnits;  /* a bit for each unit */
    u16 poweredUnits; /* a bit for each unit */
    CellOwner owners[MAP_SIZE][MAP_SIZE]; /* the same indices as the cells */
    s32 unk32C[2][4];
    CellEffect effects[20];
    MapPos aurSites[TEAM_UNITS]; /* cells that give their owner income (GetSideIncome) */
} MatchState;

/* A piece. */
typedef struct {
    s8 number; /* tells it from others of its character, 0 to 19 */
    s8 overloadTurns;
    s8 insaneTurns; /* turns that it can't do anything? */
    u8 character;
    u16 heading;
    s16 energy;
    s16 health; /* 0 or less: gone */
    s16 maxEnergy; /* unk06 to maxHealth go in and out of a fight (LoadFightHealth,
                      StoreFightHealth) */
    s16 maxHealth;
    s16 bias; /* a random number (RandomUnitBias) */
    Object *object;
    Vec3 position;
} TeamUnit;

/* The cell that a side has to hold, and what stands on it (DestroyInvadedBase). */
typedef struct {
    MapPos pos;
    Object *object;
} Base;

enum {
    TOTAL_WARRIORS, /* that the side has had */
    TOTAL_AUR,      /* that it has earned */
    TOTAL_KILLS
};

/* All pieces of a side, to copy them at once. */
typedef struct {
    TeamUnit units[TEAM_UNITS];
} UnitList;

typedef struct {
    u8 current; /* index into units */
    u8 unk01;
    u16 characters; /* a bit for each one that the side can still place */
    s32 aur; /* AUR, what there is to spend. It grows by the income of the turn (PayIncome) */
    s32 totals[3]; /* for the results: TOTAL_ */
    Base base;
} TeamHeader;

/* The same members as TeamHeader, and then what is not saved. */
typedef struct {
    u8 current; /* index into units */
    u8 unk01;
    u16 characters; /* a bit for each one that the side can still place */
    s32 aur;
    s32 totals[3]; /* for the results: TOTAL_ */
    Base base;
    TeamUnit units[TEAM_SLOTS]; /* from TEAM_UNITS on: cleared when a match is loaded */
} Team;

/* The match being played. The original reaches the teams from the address of state.side
 * (GetFocusPosition, UpdateTeamDisplay), so it is one variable. */
typedef struct {
    MatchState state;
    Team teams[2];
} Match;

/* A match on the memory card. */
typedef struct {
    MatchState state;
    struct {
        TeamHeader header;
        TeamUnit units[TEAM_UNITS];
    } teams[2];
} SavedMatch;

/* What a piece can do on one kind of ground. */
typedef struct {
    s16 effect; /* 1: loses amount of health each turn, 2: gains it (ApplyTurnEffects), 7: no entry */
    s16 amount;
} TerrainRule;

/* What it takes to use the special power of a piece: Team.aur pays for it. */
typedef struct {
    u8 unk00[0x14];
    s16 cost;
    s16 costPerStep;
    u16 range;
} PowerCost;

/* What a character is worth as a piece: an array at g_pieceInfo, indexed by TeamUnit.character. */
typedef struct {
    s16 movement;
    u8 unk02[2];
    s16 distance; /* of the camera from its model, 0x1000 for the usual (UpdateSummonPick) */
    s16 unk06; /* may enter terrain with effect 7 (GetStepCost) */
    PowerCost special;
    TerrainRule terrain[16]; /* by MapCell.terrain */
} PieceInfo;

/* A piece moving on the map, as the computer player sees it. */
typedef struct Mover Mover;
struct Mover {
    s32 side;
    s32 index; /* of the unit */
    Mover *leader; /* itself, or the one it was copied from? */
    TeamUnit *unit;
    PieceInfo *info;
    u16 flags;
    u16 unk16;
    s32 unk18;
    s32 unk1C;
    MapPos *from;
    CellRef *to;
    s32 distance;
    s32 powerResult;
    s32 cost; /* of the power it would use (TryPowerOnCell) */
};

/* The pieces a side may choose from. */
typedef struct {
    u16 flags; /* one bit for each entry of characters[] that may be picked */
    u16 unk02;
    u8 unk04;
    s8 unk05;
    s8 current;
    s8 unk07;
    s8 cursor;
    s8 lastCursor;
    s8 count;
    s8 characters[0x11];
    s32 *values; /* points at valueStore when a custom list is given */
    s32 valueStore[0x10];
} SelectState;

/* Where the view of the map goes: UpdateTurn sets it each frame, without a place when it stays. */
typedef struct {
    Vec3 *to;
    s16 pitch;
    s16 height;
    s32 distance;
} ViewGoal;

/* The cells that the current piece can go to next, and the marks shown there. */
typedef struct {
    Vec3 from;
    Vec3 unk0C;
    Object *objects[6];
} MoveMarks;

/* What a turn waits for: TurnState.state. The names are guesses from UpdateTurn. */
enum {
    TURN_CHOOSE = 1, /* the player points at a piece or the home */
    TURN_PICK_NEW,   /* a character for a new piece (UpdateSummonPick) */
    TURN_MOVE,       /* the piece walks to a cell */
    TURN_START = 5,  /* the turn of a side begins */
    TURN_POWER,      /* the special power of the piece */
    TURN_WAIT,       /* the warrior is being loaded */
    TURN_ATTACK,     /* one of the marked cells to attack */
    TURN_ASK_END,    /* end the turn, or one of two other choices */
    TURN_RECALL,     /* a piece to give up */
    TURN_PLACE,      /* the cell for the new piece */
    TURN_ASK_RECALL  /* whether to give that piece up */
};

/* What the player whose turn it is does at the moment. */
typedef struct {
    s8 state; /* TURN_ */
    s8 action;
    s8 choices;
    s8 phase;
    s8 shownSide;
    s8 shownCharacter;
    s8 baseAction;
    s8 loading;
    s8 cursorSide;
    s8 cursorUnit;
    s8 cursorKind;
    s8 cursorBase;
    s32 unk0C;
    ViewGoal goal;
    s32 viewTime; /* how long the view takes to get there (func_80031220) */
    u8 unk20[0x34]; /* g_highlight and g_fightIntro */
    s8 markSound;    /* also g_markSound: the sound that plays with the marks, -1 for none */
    MoveMarks marks; /* also g_moveMarks */
    u8 unk88[0x28];  /* g_summonPick to g_unitMoves */
    TeamUnit *unit; /* also D_8011BF0C, which most functions name by itself */
} TurnState;

extern TurnState g_turn;
extern Map *g_map;
extern MapColumn *g_mapCells;
extern PieceInfo *g_pieceInfo;
extern Ground *g_mapGround; /* the ground of the map */
extern s32 g_reachedCount;     /* how many of g_reachedCells are used */
extern MapPos g_reachedCells[];
extern Match g_match;
extern Team g_teams[2]; /* g_match.teams: some functions name it by itself */
extern SelectState g_selectStates[];

/* Objects shown on the map, 0 if there is none. */
extern Object *g_madnessMarks[2][TEAM_UNITS]; /* Name guessed. */
extern Object *g_overloadMarks[2][TEAM_UNITS];
extern Object *g_cursorMarks[2];
extern Object *g_aurSiteObjects[TEAM_UNITS]; /* for MatchState.aurSites */
extern Object *g_barrierObjects[20];         /* for MatchState.effects */

#endif
