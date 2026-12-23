#ifndef U_800634F0_H
#define U_800634F0_H

#include "strategy.h"
#include "u_80040028.h"
#include "u_8006082C.h"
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

/* Something that the handler of a character gets with event 0. */
typedef struct LinkedNode {
    u8 unk00[0x5D];
    u8 unk5D;
    u8 unk5E[0xA];
    struct LinkedNode *next;
} LinkedNode;

/* What two characters keep in WarriorData.unk4C0. */
typedef struct {
    u8 unk00[0x24];
    s32 nodeCount;
    LinkedNode *nodes;
    s16 state;
    s16 unk2E;
    Object *object;
} Dasher;

/* The same for the character of func_8006A98C. */
typedef struct {
    u8 flags;
    u8 unk01[0x23];
    s32 nodeCount;
    LinkedNode *nodes;
    u8 unk2C[8];
    s16 state; /* as in Dasher */
    s16 unk36;
    Object *object;
} Carrier;

/* A scale that goes to nothing and back, one for each weapon. */
typedef struct {
    u8 state; /* 1 while it shrinks, 2 while it grows */
    u8 unk01;
    u16 time;
    u16 total;
} Shrink;

typedef struct {
    u8 unk00[0x34];
    Shrink shrinks[3];
} Shrinker;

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

extern SheetRef D_800E0600[20];
extern Object *D_800E06A0[];
extern SheetRef D_800E06BC[8];
extern SheetRef D_800E07EC[16];
extern SheetRef D_800E086C[16];
extern SfxBank *D_800DE950;
extern s32 D_800DE914; /* how many of D_80123E3C are used */
extern MapPos D_80123E3C[6];
extern MoveMarks D_8011BEB4;
extern s8 D_8011BEB0; /* the sound that plays with them, -1 for none */

void func_80064680(SelectPanel *panel);
void func_800647E4(void);
void func_8006481C(void);
void func_80064870(void);
void func_800648F0(void);
void func_8006409C(SelectPanel *panel, s32 step, s32 x, s32 y);
void func_80064A38(Object *object);
void func_800678AC(WarriorData *data);
s32 func_80064C80(Object *object, WarriorData *data);
s32 func_80065754(Object *object, s32 event, void *arg);
void func_8006A98C(Object *object);
void func_8006C1E8(void);
s32 func_8006C3CC(MapPos *from);

/* Functions of other areas that no header declares yet. */
s8 func_8003BD90(MapPos *from, CellRef *to);
s8 func_8005CF68(void *a, s32 b, s32 c, s32 d);
void func_8009ED08(RotMatrix *rotation, s16 a, s16 b);
s32 func_8005BE40(s32 opposite, s32 hypotenuse);

Object *func_800649F4(s32 index);
s32 func_80064A28(void);
void func_80068F38(Object *object);
s32 func_80068F90(Object *object, Object *other);

#endif
