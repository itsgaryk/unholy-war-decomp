#ifndef U_8005944C_H
#define U_8005944C_H

#include "object.h"

extern void (*D_801246FC)();
extern s32 (*D_8011D66C)();

void UnloadFighters(void);
void LoadPickups(void);
void ThrowPickup(Object *object);
s32 SpawnPickup(s32 slot);
void UpdatePickupSpawns(void);
s8 func_800599B8(Object *object, s32 kind, s32 slot);
s32 GetPickupSlot(Object *object);

#endif
