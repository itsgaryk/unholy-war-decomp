#ifndef U_80083BBC_H
#define U_80083BBC_H

#include "object.h"
#include "strategy.h"
#include "u_80040028.h"
#include "u_80082498.h"

/* Something that the handler of a character gets with event 0. */
typedef struct LinkedNode {
    u8 unk00[0x5D];
    u8 unk5D;
    u8 unk5E[0xA];
    struct LinkedNode *next;
} LinkedNode;

/* WarriorData.unk4C0 of the character that can dive into the ground (func_80089A48). */
typedef struct {
    u8 flags;
    u8 unk01[0x23];
    s32 nodeCount;
    LinkedNode *nodes;
    u8 timer; /* frames left of fading out or in */
    u8 hidden;
    u8 unk2E[2];
    Vec3 target;
    u8 unk3C[0x28];
    s32 unk64;
    u8 unk68[0x2C];
    s32 unk94;
    u8 unk98[0x2A];
    u8 unkC2;
} Burrow;

/* The same for the character of func_800879C0. */
typedef struct {
    u8 flags;
    u8 unk01[0x23];
    s32 nodeCount;
    LinkedNode *nodes;
    s32 otherCount;
    LinkedNode *others;
} NodeLists;

/* WarriorData.unk4C0 of the character that swallows others (func_800847C8)? */
typedef struct {
    u8 flags;
    u8 unk01[0x23];
    s32 nodeCount;
    LinkedNode *nodes;
    s32 otherCount;
    LinkedNode *others;
    u8 state;
    u8 unk35[7];
    struct {
        u8 unk00[8];
        s8 time; /* counts to 0 from either side */
        u8 unk09[7];
    } sides[2];
    HitLog log;
    SheetRef sheets[5];
    void *unkB8[1];
} Swallower;

extern void (*D_801246DC[])(); /* what moves the warrior of each side, and then the default */
extern void (*D_8011DCB4[])(); /* another handler for the warrior of each side */
extern MapPos D_800C5F64[6]; /* the steps to the cells around one */

void func_80083BBC(Object *object);
void func_80084418(Object *object);
s32 func_800847C8(Object *object, WarriorData *data);
s32 func_800856C8(Object *object, s32 event, void *arg);
s32 func_80085B4C(Object *object, WarriorData *data);
s32 func_8008675C(Object *object, s32 event, void *arg);
s32 func_800869F4(Object *object, WarriorData *data);
s32 func_800879C0(Object *object, s32 event, void *arg);

/* Functions of other areas that no header declares yet. */
void func_8003517C(void **a, s32 count, s32 b);
void func_800351FC(void **a, s32 count);
void func_800353B4(Ground *ground, s16 face, Vec3 *position, Vec3 *to);
Ground *func_8003642C(Object *object, s16 *face);
void func_8003697C(Object *object);
s32 func_800A5CB4(s32 side, MapPos *pos);
s32 func_800A5ED4(MapPos *pos, Mover *mover);
void func_800A7284(Mover *mover, MapPos *pos, s32 a, s32 b, s32 score);

#endif
