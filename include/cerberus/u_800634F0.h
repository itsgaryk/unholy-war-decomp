#ifndef U_800634F0_H
#define U_800634F0_H

#include "strategy.h"
#include "computer.h"
#include "computer_fighter.h"
#include "image_sheets.h"
#include "u_8005CCB0.h"
#include "character_select.h"
#include "message_screens.h"
#include "sound_memory.h"
#include "world.h"

/* One side's panel on the screen where the pieces are picked. */
typedef struct {
    s8 side;
    s8 portrait;
    u8 flags;
    u8 unk03;
    s16 health;
    s16 maxHealth;
    s16 energy;
    s16 maxEnergy;
    s16 shotCosts[3]; /* -1 for none */
    s32 name; /* a text, or its number? */
    SheetRef *sheets;
    s32 picture;
} SelectPanel;

/* Which piece is shown in one of the four panels in the corners. A piece is named by a word: the
 * side in the low two bits (2 for none), the unit in the next six, then the reason to show it. */
typedef struct {
    u16 shown;
    u16 wanted;
    u16 last;
    s16 direction; /* 1 while it appears, -1 while it goes away */
    s16 time; /* 0 to 20 */
} PanelSlot;

/* What two characters keep in WarriorData.unk4C0. */
typedef struct {
    Chase chase;
    s16 state;
    s16 unk2E;
    Object *object;
} Dasher;

/* The same for the character of UpdateCarrier. */
typedef struct {
    Chase chase;
    NodeList others;
    s16 state; /* as in Dasher */
    s16 unk36;
    Object *object;
} Carrier;

/* The same for the character of UpdateCharger, whose summoned weapon has to be charged first. */
typedef struct {
    Chase chase;
    u16 flags; /* CHARGE_ */
    s16 sound; /* the one that plays, -1 for none */
    u16 used; /* a bit for each spark that has been made */
    s16 time;
    Object *models[2]; /* a spark, and what follows a fully charged warrior */
} Charger;

#define CHARGE_READY 0x01 /* the button has been let go since the last time */
#define CHARGE_STARTED 0x02
#define CHARGE_FULL 0x04
#define CHARGE_TEST 0x10 /* only asks whether something would be hit */

/* A scale that goes to nothing and back, one for each weapon. */
typedef struct {
    u8 state; /* 1 while it shrinks, 2 while it grows */
    u8 unk01;
    u16 time;
    u16 total;
} Shrink;

typedef struct {
    Chase chase;
    NodeList others;
    Shrink shrinks[3];
    s8 timers[0x12];
    Object *target; /* what the bar below shows the health of */
    HitLog log;
    Object *model;
} Shrinker;

/* The same for the character of ThinkHopper, the first members as in Dasher. */
typedef struct {
    Chase chase;
    s16 hover; /* HOVER_ */
    s16 climb; /* MoveParams.unk08 as it was */
    s8 timers[0x10];
    Object *target; /* what the bar below shows the health of */
    HitLog log;
} Hopper;

enum {
    HOVER_OFF,
    HOVER_KEEP, /* stays at its height */
    HOVER_RISE
};

/* Turns the last member of MoveParams into the step of the mover. */
#define SET_MOVER_STEP(mover)                                                 \
    do {                                                                      \
        if ((mover)->move.unk30 > 0) {                                        \
            (mover)->unk12 = 0x800 / (mover)->move.unk30;                     \
        } else {                                                              \
            (mover)->unk12 = 0x1000;                                          \
        }                                                                     \
    } while (0)

/* The point halfway between two others. */
#define VEC_MIDDLE(to, a, b)                                                  \
    do {                                                                      \
        (to)->x = ((a)->x + (b)->x) >> 1;                                     \
        (to)->y = ((a)->y + (b)->y) >> 1;                                     \
        (to)->z = ((a)->z + (b)->z) >> 1;                                     \
    } while (0)

#define VEC_SUBTRACT(to, from)                                                \
    {                                                                         \
        Vec3 *from_ = (from);                                                 \
        (to)->x -= from_->x;                                                  \
        (to)->y -= from_->y;                                                  \
        (to)->z -= from_->z;                                                  \
    }

/* The view as it is now, but from a distance instead of a place. */
#define GET_VIEW(copy)                                                        \
    {                                                                         \
        *(copy) = g_cameras[0].view;                                         \
        VEC_SUBTRACT(&(copy)->from, &(copy)->to);                             \
        (copy)->from.x = VEC_LENGTH_LONG(&(copy)->from);                      \
    }

extern char g_threeDigitFormat[]; /* a number of three digits */
extern char g_aurFormat[]; /* a number and AUR */
extern PanelSlot g_panelSlots[2][2];
extern SheetRef g_portraitSheets[20];
extern Object *g_selectModels[];
extern SheetRef g_selectSheets[8];
extern SheetRef g_leftPanelSheets[16];
extern SheetRef g_rightPanelSheets[16];
extern SfxBank *g_selectSounds;
extern s32 g_targetCellCount; /* how many of g_targetCells are used */
extern MapPos g_targetCells[6];
extern MoveMarks g_moveMarks;
extern s8 g_markSound; /* the sound that plays with them, -1 for none */

void DrawPanelBar(SelectPanel *panel, s32 step, s32 x, s32 y, s32 kind);
void UpdateSelectPanel(SelectPanel *panel);
void FreePanelSheets(void);
void BuildPanelSheets(void);
void UnloadSelectAssets(void);
void LoadSelectAssets(void);
void DrawSelectPanel(SelectPanel *panel, s32 step, s32 x, s32 y);
void UpdateDasher(Object *object); /* Name guessed. */
void UpdateShrinks(WarriorData *data);
void UpdateCharger(Object *object); /* Name guessed. */
void ChargeUp(Object *object);
s32 ThinkCharger(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleChargerEvent(Object *object, s32 event, void *arg);
s32 ThinkShrinker(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleShrinkerEvent(Object *object, s32 event, void *arg);
s32 ThinkCarrier(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleCarrierEvent(Object *object, s32 event, void *arg);
s32 ThinkDasher(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleDasherEvent(Object *object, s32 event, void *arg);
void UpdateCarrier(Object *object); /* Name guessed. */
void DrawUnitPanels(void);
void ShowAttackMarks(void);
s32 FindAttackCells(MapPos *from);

/* Functions of other areas that no header declares yet. */
s8 AreCellsAdjacent(MapPos *from, CellRef *to);
s16 ButtonsToDirection(Vec3 *direction, s32 buttons);
void MakeRotationYX(RotMatrix *rotation, s16 a, s16 b);

Object *CreateSelectModel(s32 index);
s32 GetPortraitSheetId(void);
void UpdateShrinker(Object *object); /* Name guessed. */
s32 CheckSameGround(Object *object, Object *other);

#endif
