#ifndef SWAPPER_BURROWER_H
#define SWAPPER_BURROWER_H

#include "object.h"
#include "strategy.h"
#include "u_80083BBC.h"

/* WarriorData.unk4C0 of the character with two weapons that change places (ThinkSwapper). */
typedef struct {
    Chase chase;
    u8 swapped; /* bit 0 */
    u8 timer;
    u8 unk2E[2];
    Object *effect;
    void *effectModel[1];
} Swapper;

void UpdateSwapper(Object *object); /* Name guessed. */
s32 ThinkSwapper(Object *object, WarriorData *data); /* Name guessed. */
void RemoveHeldObject(Object *object);
s32 HandleSwapperEvent(Object *object, s32 event, void *arg); /* Name guessed. */
void UpdateBurrower(Object *object); /* Name guessed. */
s32 ThinkBurrower(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleBurrowerEvent(Object *object, s32 event, void *arg);
void UpdateBurrowedShot(Object *object);
s32 CanBurrowStep(Vec3 *from, Vec3 *to, s32 step);

/* Functions of other areas that no header declares yet. */
s8 func_8003BD90(MapPos *from, CellRef *to);
void func_80043ABC(WeaponSlot *slot, s32 count, Object *object, Object *other);
void RateAttackMove(Mover *mover, s32 score);
s32 RateCellEffect(Mover *mover);
void PlaceOnGround(void *object, void *source, s32 (*place)(), ...);
void func_80052E60(Object *object, Vec3 *to, s32 frames);

#endif
