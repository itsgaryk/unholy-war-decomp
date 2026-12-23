#ifndef U_8008824C_H
#define U_8008824C_H

#include "object.h"
#include "strategy.h"
#include "u_80083BBC.h"

/* WarriorData.unk4C0 of the character with two weapons that change places (func_800887C4). */
typedef struct {
    u8 flags;
    u8 unk01[0x23];
    s32 nodeCount;
    LinkedNode *nodes;
    u8 swapped; /* bit 0 */
    u8 timer;
    u8 unk2E[2];
    Object *effect;
    void *unk34[1];
} Swapper;

void func_8008824C(Object *object);
s32 func_800887C4(Object *object, WarriorData *data);
void func_80089398(Object *object);
s32 func_800893DC(Object *object, s32 event, void *arg);
void func_80089814(Object *object);
s32 func_80089A48(Object *object, WarriorData *data);
s32 func_8008A8B0(Object *object, s32 event, void *arg);
void func_8008ABB0(Object *object);
s32 func_8008AC50(Vec3 *from, Vec3 *to, s32 step);

/* Functions of other areas that no header declares yet. */
s8 func_8003BD90(MapPos *a, CellRef *b);
void func_80043ABC(WeaponSlot *slot, s32 count, Object *object, Object *other);
void func_800A7FF4(Mover *mover, s32 a, s32 b);
s32 func_800A81B0(Mover *mover);
void func_80036D84(Vec3 *to, Vec3 *from, s32 (*accept)());
void func_800449C8(Object *object, Object *owner, WeaponSlot *slot);
void func_80052E60(Object *object, s32 *a, s32 b);

#endif
