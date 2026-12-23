#ifndef U_800634F0_H
#define U_800634F0_H

#include "strategy.h"
#include "computer.h"
#include "u_8002B57C.h"
#include "u_80040028.h"
#include "u_8005CCB0.h"
#include "u_8006082C.h"
#include "u_80082498.h"
#include "u_8009D0BC.h"
#include "world.h"

/* One side's panel on the screen where the pieces are picked. */
typedef struct {
    s8 side;
    s8 portrait;
    u8 flags;
    u8 unk03;
    s16 visible;
    s16 unk06;
    s16 unk08;
    s16 unk0A;
    s16 unk0C[3]; /* -1 for none */
    s32 value; /* a text, or its number? */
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

/* The same for the character of func_8006A98C. */
typedef struct {
    Chase chase;
    NodeList others;
    s16 state; /* as in Dasher */
    s16 unk36;
    Object *object;
} Carrier;

/* The same for the character of func_800659C0, whose summoned weapon has to be charged first. */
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

/* The same for the character of func_80069148, the first members as in Dasher. */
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

/* The cells that the current piece can go to next, and the marks shown there. */
typedef struct {
    Vec3 from;
    Vec3 unk0C;
    Object *marks[6];
} MoveMarks;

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
        *(copy) = D_80124764[0].view;                                         \
        VEC_SUBTRACT(&(copy)->from, &(copy)->to);                             \
        (copy)->from.x = VEC_LENGTH_LONG(&(copy)->from);                      \
    }

extern char D_800DDDB4[]; /* a number of three digits */
extern char D_800DDDC0[]; /* a number and AUR */
extern PanelSlot D_8011BDFC[2][2];
extern SheetRef D_800E0600[20];
extern Object *D_800E06A0[];
extern SheetRef D_800E06BC[8];
extern SheetRef D_800E07EC[16];
extern SheetRef D_800E086C[16];
extern SfxBank *D_800DE950;
extern s32 D_800DE914; /* how many of D_80123E3C are used */
extern MapPos D_80123E3C[6];
extern MoveMarks D_8011BEB4;
extern void (*D_8011B78C[])(); /* finds what an object is close to, by Object.unk92 */
extern s8 D_8011BEB0; /* the sound that plays with them, -1 for none */

void func_800634F0(SelectPanel *panel, s32 step, s32 x, s32 y, s32 kind);
void func_80064680(SelectPanel *panel);
void func_800647E4(void);
void func_8006481C(void);
void func_80064870(void);
void func_800648F0(void);
void func_8006409C(SelectPanel *panel, s32 step, s32 x, s32 y);
void func_80064A38(Object *object);
void func_800678AC(WarriorData *data);
void func_800659C0(Object *object);
void func_80065D70(Object *object);
s32 func_80066214(Object *object, WarriorData *data);
s32 func_80067438(Object *object, s32 event, void *arg);
s32 func_80067AC8(Object *object, WarriorData *data);
s32 func_80068A44(Object *object, s32 event, void *arg);
s32 func_8006ABDC(Object *object, WarriorData *data);
s32 func_8006B7DC(Object *object, s32 event, void *arg);
s32 func_80064C80(Object *object, WarriorData *data);
s32 func_80065754(Object *object, s32 event, void *arg);
void func_8006A98C(Object *object);
void func_8006BC14(void);
void func_8006C1E8(void);
s32 func_8006C3CC(MapPos *from);

/* Functions of other areas that no header declares yet. */
s8 func_8003BD90(MapPos *from, CellRef *to);
s16 func_80054F5C(Vec3 *direction, s32 buttons);
void func_8009ED08(RotMatrix *rotation, s16 a, s16 b);

Object *func_800649F4(s32 index);
s32 func_80064A28(void);
void func_80068F38(Object *object);
s32 func_80068F90(Object *object, Object *other);

#endif
