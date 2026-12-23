#ifndef U_80034748_H
#define U_80034748_H

#include "object.h"
#include "image_sheets.h"
#include "palette.h"
#include "world.h"

extern u16 g_paletteCopy[]; /* Name guessed. Room for a palette */
extern s32 *g_animatedSheets[10]; /* parts of the sheets with animated textures */

void AnimatePalette(Texture *texture, ColorCycle *cycles, s32 time);
void AddAnimatedSheet(SheetRef *sheet);
void RemoveAnimatedSheet(SheetRef *sheet);
void AnimateSheets(void);
s8 AnimateTexture(s32 *parts, s32 time);
void StartModelAnimation(void *model, s32 frame);
s8 AnimateModel(s32 *parts);
Object *CloneDisplayObject(Object *source);
s32 EstimateLength(s32 x, s32 y, s32 z);
u32 FixedSqrt(u32 value);
s32 FindExitEdge(Ground *ground, GroundFace *face, SVECTOR *from, SVECTOR *to);
s8 IsOverFace(Ground *ground, GroundFace *face, Vec3 *position);
GroundFace *StepToNeighbourFace(Ground *ground, GroundFace *face, s32 *edge);
s32 func_800363F8(Ground *ground, s32 index);

#endif
