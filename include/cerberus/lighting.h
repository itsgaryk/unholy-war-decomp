#ifndef LIGHTING_H
#define LIGHTING_H

#include "fixed.h"
#include "strategy.h"
#include "character_select.h"
#include "render.h"
#include "computer_player.h"
#include "world.h"

/* The health of a piece, for the time of a fight. */
typedef struct {
    s16 health;
    s16 maxHealth;
    s16 energy;
    s16 maxEnergy;
} FightHealth;

extern Light *g_activeLights[]; /* in the scratchpad, ended by NULL */
extern RotMatrix g_lightColors; /* a column for each of them */
extern Vec3 g_litPosition;
extern CVECTOR g_defaultAmbientColor; /* the usual colour of the ambient light */
extern s32 g_lightScale;
extern s32 g_ambientScale;

s32 GetFlatLitColor(CVECTOR *color);
void ResetSceneLighting(void);
void ScaleLighting(s32 x, s32 y);
void UpdateLights(void);
void GetLightingBrightness(s32 *a, s32 *b);
void AddNearbyLights(void);
void AddLight(Object *object, Light *light);
s32 SetLightLevels(Vec3 *position, s32 radius, s32 brightness, s32 ambient, CVECTOR *color);
void SetLightRgb(Light *light, Vec3 *color);
GroundFace *FindLongEdgeNeighbour(Ground *ground, s32 index, GroundFace **faces);
void GetUnitFightHealth(s32 side, s32 entry, FightHealth *health);
s8 LoadFightHealth(s32 side, FightHealth *health);
void StoreFightHealth(s32 side, FightHealth *health);

#endif
