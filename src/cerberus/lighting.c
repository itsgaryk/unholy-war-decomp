#include "common.h"
#include "gte.h"
#include "u_8001D088.h"
#include "u_80034748.h"
#include "u_800386AC.h"
#include "lighting.h"
#include "draw_2d.h"
#include "u_8009D838.h"

s32 g_lightScale;
s32 g_ambientScale;
s32 g_nextLightScale;
s32 g_nextAmbientScale;

/* What the lights were set to last. */
s16 g_litRadius;
s32 g_lightBrightness; /* brightness of the lights */
s32 g_ambientBrightness; /* and of the ambient light, */
FILE_STATIC CVECTOR g_flatLitSource; /* its colour, */
s32 g_flatLitGrey; /* and what it makes of 0x808080 */
FILE_STATIC SVECTOR g_everywhereLight;
FILE_STATIC SVECTOR g_flatSurfaceLight;

/* One part of the ambient light, which is never negative. */
#define GET_AMBIENT(to, value, member)                                                             \
    do {                                                                                           \
        to = (FixedMul(value, g_ambientBrightness, 12) + g_flatSurfaceLight.member) >> 4;          \
        if (to < 0) {                                                                              \
            to = 0;                                                                                \
        }                                                                                          \
    } while (0)

/* These two are do-while macros because only that gives the registers of GetFlatLitColor. */
#define SET_AMBIENT(red, green, blue)                                                              \
    do {                                                                                           \
        gte_SetBackColor(red, green, blue);                                                        \
    } while (0)

#define NEGATE_MATRIX(matrix)                                                                      \
    do {                                                                                           \
        (matrix)->m[0][0] = -(matrix)->m[0][0];                                                    \
        (matrix)->m[0][1] = -(matrix)->m[0][1];                                                    \
        (matrix)->m[0][2] = -(matrix)->m[0][2];                                                    \
        (matrix)->m[1][0] = -(matrix)->m[1][0];                                                    \
        (matrix)->m[1][1] = -(matrix)->m[1][1];                                                    \
        (matrix)->m[1][2] = -(matrix)->m[1][2];                                                    \
        (matrix)->m[2][0] = -(matrix)->m[2][0];                                                    \
        (matrix)->m[2][1] = -(matrix)->m[2][1];                                                    \
        (matrix)->m[2][2] = -(matrix)->m[2][2];                                                    \
    } while (0)

/* The colour that a flat, unlit surface gets from the ambient light. Keeps the last answer. */
s32 GetFlatLitColor(CVECTOR *color)
{
    SVECTOR normal;
    s32 lit;
    s8 cached;
    s32 level;
    s32 red;
    s32 green;
    s32 blue;

    cached = *(s32 *)&g_flatLitSource == 0x808080 && g_ambientBrightness == g_ambientScale &&
             *(s32 *)color == *(s32 *)&g_flatLitSource;
    lit = g_flatLitGrey;
    if (lit == 0 || !cached) {
        level = color->cd * 16 + 0x1000;
        GET_AMBIENT(red, g_everywhereLight.vx + level, vx);
        GET_AMBIENT(green, g_everywhereLight.vy + level, vy);
        GET_AMBIENT(blue, g_everywhereLight.vz + level, vz);
        SET_AMBIENT(red, green, blue);
        normal.vx = normal.vy = normal.vz = 0;
        gte_ldrgb(color);
        gte_ldv0(&normal);
        gte_nccs();
        gte_strgb(&lit);
        SCRATCHPAD->unk14 |= 0x7FFFFFFF;
        if (cached) {
            g_flatLitGrey = lit;
        }
    }
    return lit;
}

/* Name guessed. */
void ResetSceneLighting(void)
{
    FillData((u8 *)&g_scratch.lightDirections, 0, 0x12);
    g_scratch.unk54 = g_world->ambientColor;
}

void ScaleLighting(s32 x, s32 y)
{
    g_nextLightScale = FixedMul(g_nextLightScale, x, 12);
    g_nextAmbientScale = FixedMul(g_nextAmbientScale, y, 12);
}

void GetLightingBrightness(s32 *a, s32 *b)
{
    *a = g_lightScale;
    *b = g_ambientScale;
}

/* Puts the colour of a light in its column of g_lightColors, at the brightness of now. */
static inline void SetLightColor(s16 *column, Light *light)
{
    if (g_lightBrightness == FIXED_ONE ||
        (light->object != NULL && (light->object->flags & 0x8000))) {
        column[0] = light->shownRed;
        column[3] = light->shownGreen;
        column[6] = light->shownBlue;
    } else {
        column[0] = FixedMul(light->shownRed, g_lightBrightness, 12);
        column[3] = FixedMul(light->shownGreen, g_lightBrightness, 12);
        column[6] = FixedMul(light->shownBlue, g_lightBrightness, 12);
    }
}

/* Prepares the lights for a frame: marks what a changed light reaches, and loads the ones that
 * shine everywhere. */
void UpdateLights(void)
{
    s8 changed = 0;
    s8 none;
    Light *previous;
    Light *light;
    s16 *column;

    if (g_nextLightScale != g_lightScale) {
        g_lightScale = g_nextLightScale;
        changed = 1;
    }
    g_nextLightScale = FIXED_ONE;
    if (g_nextAmbientScale != g_ambientScale) {
        g_ambientScale = g_nextAmbientScale;
        changed = 1;
    }
    g_nextAmbientScale = FIXED_ONE;
    if (changed) {
        MarkLitByLight(NULL);
    }
    g_everywhereLight.vx = g_everywhereLight.vy = g_everywhereLight.vz = 0;
    g_flatSurfaceLight.vx = g_flatSurfaceLight.vy = g_flatSurfaceLight.vz = 0;
    *(s32 *)&g_flatLitSource = 0x808080;
    g_flatLitGrey = 0;
    light = g_world->lights;
    SCRATCHPAD->activeLightCount = 0;
    g_lightBrightness = g_lightScale;
    g_ambientBrightness = g_ambientScale;
    none = 0;
    previous = NULL;
    for (; light != NULL; light = light->next) {
        if (light->object == NULL || !(light->object->nodeFlags & NODE_DELETE)) {
            previous = light;
        } else {
            if (previous == NULL) {
                g_world->lights = light->next;
            } else {
                previous->next = light->next;
            }
            light->object = NULL;
            if (!(light->nodeFlags & 4)) {
                light->nodeFlags |= NODE_RELIGHT | 4;
            }
        }
        if (light->nodeFlags & NODE_RELIGHT) {
            light->nodeFlags &= ~NODE_RELIGHT;
            light->state |= LIGHT_CHANGED;
        }
        if (light->shownRed != light->red || light->shownGreen != light->green ||
            light->shownBlue != light->blue) {
            light->shownRed = light->red;
            light->shownGreen = light->green;
            light->shownBlue = light->blue;
            light->state |= LIGHT_CHANGED;
        }
        if (light->state & LIGHT_CHANGED) {
            if (!changed) {
                MarkLitByLight(light);
            }
            if (light->kind != 2) {
                changed = 1;
                if (light->kind == 1) {
                    NormalizeToScratch(light->position.x, light->position.y, light->position.z);
                    light->direction.vx = SCRATCHPAD->normal.vx;
                    light->direction.vy = SCRATCHPAD->normal.vy;
                    light->direction.vz = SCRATCHPAD->normal.vz;
                }
            }
            light->offset.x = light->offset.y = light->offset.z = 0;
        }
        light->state &= ~(LIGHT_CHANGED | LIGHT_SHINING);
        if (!(light->nodeFlags & 0x85)) {
            light->state |= LIGHT_SHINING;
            switch (light->kind) {
            case 0:
                if (light->object != NULL && (light->object->flags & 0x8000)) {
                    g_flatSurfaceLight.vx += light->shownRed;
                    g_flatSurfaceLight.vy += light->shownGreen;
                    g_flatSurfaceLight.vz += light->shownBlue;
                } else {
                    g_everywhereLight.vx += light->shownRed;
                    g_everywhereLight.vy += light->shownGreen;
                    g_everywhereLight.vz += light->shownBlue;
                }
                break;
            case 2:
                none = 1;
                break;
            case 1:
                if (SCRATCHPAD->activeLightCount == 3) {
                    light->state &= ~LIGHT_SHINING;
                } else {
                    column = &g_lightColors.m[0][SCRATCHPAD->activeLightCount];
                    SetLightColor(column, light);
                    g_activeLights[SCRATCHPAD->activeLightCount++] = light;
                }
                break;
            }
        }
    }
    gte_SetColorMatrix(&g_lightColors);
    g_activeLights[SCRATCHPAD->activeLightCount] = NULL;
    if (!none) {
        FillData((u8 *)&g_lightDirections, 0, sizeof(g_lightDirections));
        SCRATCHPAD->activeLightCount = 3;
    }
    SCRATCHPAD->unk14 = 0x7FFFFFFF;
}

void AddLight(Object *object, Light *light)
{
    Light *next;
    Light *previous = NULL;

    light->state &= ~LIGHT_SHINING;
    light->object = object;
    next = g_world->lights;
    if (light->kind != 2) {
        while (next != NULL && next->kind == 2) {
            previous = next;
            next = next->next;
        }
    }
    light->next = next;
    if (previous == NULL) {
        g_world->lights = light;
    } else {
        previous->next = light;
    }
}

/* Sets the brightness of the lights and of the ambient light, negative for the usual ones. A
 * `radius` other than 0 also asks for the lights that reach a thing of that size at `position`. */
s32 SetLightLevels(Vec3 *position, s32 radius, s32 brightness, s32 ambient, CVECTOR *color)
{
    Light **lights;
    Light *light;
    s16 *column;

    if (brightness < 0) {
        brightness = g_lightScale;
    }
    if (ambient < 0) {
        ambient = g_ambientScale;
    }
    if (SCRATCHPAD->activeLightCount != 0) {
        if (SCRATCHPAD->activeLightCount == 3) {
            radius = 0;
            SCRATCHPAD->totalLightCount = 3;
        }
        if (brightness != g_lightBrightness) {
            g_lightBrightness = brightness;
            lights = g_activeLights;
            column = g_lightColors.m[0];
            for (light = *lights++; light != NULL && light->kind == 1; light = *lights++) {
                SetLightColor(column, light);
                column++;
            }
            gte_SetColorMatrix(&g_lightColors);
        }
    }
    if (color == NULL) {
        color = &g_defaultAmbientColor;
    }
    if (ambient != g_ambientBrightness || (*(s32 *)color & 0xFFFFFF) != *(s32 *)&g_flatLitSource) {
        g_ambientBrightness = ambient;
        g_flatSurfaceLight.vx += (color->r - g_flatLitSource.r) << 4;
        g_flatSurfaceLight.vy += (color->g - g_flatLitSource.g) << 4;
        g_flatSurfaceLight.vz += (color->b - g_flatLitSource.b) << 4;
        *(s32 *)&g_flatLitSource = *(s32 *)color & 0xFFFFFF;
        SCRATCHPAD->unk14 |= 0x7FFFFFFF;
    }
    g_litRadius = radius;
    if (g_litRadius != 0) {
        g_litPosition = *position;
    }
    g_flags &= ~1;
    return brightness != 0 || ambient != 0;
}

/* Adds the lights that reach the thing at g_litPosition to the ones that shine everywhere. */
void AddNearbyLights(void)
{
    Vec3 distance;
    Light *light;
    Light **used = &g_activeLights[SCRATCHPAD->activeLightCount];
    s16 *column = &g_lightColors.m[0][SCRATCHPAD->activeLightCount];
    s32 range;

    for (light = g_world->lights; light != NULL && light->kind == 2; light = light->next) {
        if (light->state & LIGHT_SHINING) {
            range = light->range + g_litRadius;
            distance.x = light->position.x - light->offset.x - g_litPosition.x;
            distance.y = light->position.y - light->offset.y - g_litPosition.y;
            distance.z = light->position.z - light->offset.z - g_litPosition.z;
            if ((u32)(distance.x + (range << 5)) <= range << 6 &&
                (u32)(distance.y + (range << 5)) <= range << 6 &&
                (u32)(distance.z + (range << 5)) <= range << 6 &&
                VEC_DOT(&distance, &distance) <= FixedMul(range << 5, range << 5, 12)) {
                if (g_lightBrightness == FIXED_ONE ||
                    (light->object != NULL && (light->object->flags & 0x8000))) {
                    column[0] = light->shownRed;
                    column[3] = light->shownGreen;
                    column[6] = light->shownBlue;
                } else if (g_lightBrightness != 0) {
                    column[0] = FixedMul(light->shownRed, g_lightBrightness, 12);
                    column[3] = FixedMul(light->shownGreen, g_lightBrightness, 12);
                    column[6] = FixedMul(light->shownBlue, g_lightBrightness, 12);
                } else {
                    continue;
                }
                column++;
                *used++ = light;
                if (used == &g_activeLights[3]) {
                    break;
                }
            }
        }
    }
    SCRATCHPAD->totalLightCount = used - g_activeLights;
    if (SCRATCHPAD->activeLightCount < SCRATCHPAD->totalLightCount) {
        gte_SetColorMatrix(&g_lightColors);
    }
    *used = NULL;
    FillData((u8 *)g_lightDirections.m[SCRATCHPAD->totalLightCount], 0,
                  (u8 *)(&g_lightDirections + 1) - (u8 *)g_lightDirections.m[SCRATCHPAD->totalLightCount]);
}

/* Turns a vector with the matrix in the coprocessor. The registers depend on the do-while. */
#define TURN_TO_VIEW(from, to)                                                \
    do {                                                                      \
        gte_ldv0(from);                                                       \
        gte_rtv0();                                                           \
        gte_stsv(to);                                                         \
    } while (0)

/* Turns the lights the way the camera looks. With `count` other than 0, returns how many lights
 * are left after it, or -1 if the camera skips what has fewer (its flag 4). */
s32 TurnLightsToView(s32 count)
{
    SVECTOR distance;
    Light **used;
    Light *light;
    s16 *row;

    if (g_litRadius != 0) {
        AddNearbyLights();
        g_litRadius = 0;
    }
    if (count != 0) {
        count = SCRATCHPAD->totalLightCount - SCRATCHPAD->activeLightCount - count;
        if (count < 0 && (g_drawCamera->flags & 4)) {
            return -1;
        }
        MakeRotationXY(&g_viewRotation, -g_drawCamera->view.unk00, -g_drawCamera->view.heading);
        gte_SetRotMatrix(&g_viewRotation);
    }
    if (SCRATCHPAD->totalLightCount != 0) {
        used = g_activeLights;
        row = g_lightDirections.m[0];
        while ((light = *used++) != NULL) {
            if (light->kind == 1) {
                TURN_TO_VIEW(&light->direction, row);
                row += 3;
            } else {
                distance.vx = (light->position.x - light->offset.x - g_viewPosition.x) >> 5;
                distance.vy = (light->position.y - light->offset.y - g_viewPosition.y) >> 5;
                distance.vz = (light->position.z - light->offset.z - g_viewPosition.z) >> 5;
                TURN_TO_VIEW(&distance, &light->direction);
            }
        }
    }
    /* In a loop because only that keeps the store in front of the test. */
    do {
        SCRATCHPAD->unk14 &= 0x7FFFFFFF;
    } while (0);
    if (SCRATCHPAD->totalLightCount == SCRATCHPAD->activeLightCount) {
        gte_SetLightMatrix(&g_lightDirections);
    }
    g_flags |= 1;
    return count;
}

/* The length of a vector, a few percent off. */
static inline s32 ApproximateLength(s32 least, s32 most, s32 middle)
{
    s32 temp;

    if (least < 0) {
        least = -least;
    }
    if (most < 0) {
        most = -most;
    }
    if (middle < 0) {
        middle = -middle;
    }
    if (most < least) {
        temp = least;
        least = most;
        most = temp;
    }
    if (most < middle) {
        temp = middle;
        middle = most;
        most = temp;
    } else if (middle < least) {
        temp = middle;
        middle = least;
        least = temp;
    }
    if (least != 0) {
        return (least * 36 + middle * 48 + most * 120) >> 7;
    }
    if (middle != 0) {
        return (middle * 51 + most * 123) >> 7;
    }
    return most;
}

/* Name guessed. */
s32 SetNearbyLightMatrix(SVECTOR *position, s32 level)
{
    Light **used;
    Light *light;
    s16 *row;
    s32 x;
    s32 y;
    s32 z;
    s32 length;
    s32 scale;
    s32 temp;
    s32 range;
    s32 change;
    s32 red;
    s32 green;
    s32 blue;

    change = level ^ SCRATCHPAD->unk14;
    if (change != 0) {
        SCRATCHPAD->unk14 = level;
        if (change < 0) {
            NEGATE_MATRIX(&g_lightDirections);
            if (SCRATCHPAD->totalLightCount == SCRATCHPAD->activeLightCount) {
                gte_SetLightMatrix(&g_lightDirections);
            }
        }
        change = level & 0x7FFFFFFF;
        GET_AMBIENT(red, SCRATCHPAD->unk54.vx + g_everywhereLight.vx + change, vx);
        GET_AMBIENT(green, SCRATCHPAD->unk54.vy + g_everywhereLight.vy + change, vy);
        GET_AMBIENT(blue, SCRATCHPAD->unk54.vz + g_everywhereLight.vz + change, vz);
        SET_AMBIENT(red, green, blue);
    }
    if (SCRATCHPAD->totalLightCount > SCRATCHPAD->activeLightCount) {
        change = (u32)level >> 31;
        row = g_lightDirections.m[SCRATCHPAD->activeLightCount];
        used = &g_activeLights[SCRATCHPAD->activeLightCount];
        light = *used;
        do {
            x = light->direction.vx - position->vx;
            y = light->direction.vy - position->vy;
            z = light->direction.vz - position->vz;
            /* The original's length was a macro with a loop: it moves the sums behind this block. */
            do {
                length = ApproximateLength(x, y, z);
            } while (0);
            scale = light->range - length;
            if (scale <= 0) {
                row[0] = row[1] = row[2] = 0;
            } else {
                if (scale >= light->fadeDistance) {
                    scale = 0x1000000 / (length << 5);
                } else {
                    temp = 0x40000000 / ((length * light->fadeDistance) >> 2);
                    scale = FixedMul(scale << 5, temp, 18);
                }
                if (change) {
                    scale = -scale;
                }
                row[0] = (x * scale) >> 7;
                row[1] = (y * scale) >> 7;
                row[2] = (z * scale) >> 7;
            }
            row += 3;
        } while ((light = *++used) != NULL);
        gte_SetLightMatrix(&g_lightDirections);
        return 1;
    }
    return 0;
}

void SetLightRgb(Light *light, Vec3 *color)
{
    light->red = color->x <= 0 ? 0 : color->x;
    light->green = color->y <= 0 ? 0 : color->y;
    light->blue = color->z <= 0 ? 0 : color->z;
}

/* Finds the face next to `index` over its longest edge, and gives the two in order of address. */
GroundFace *FindLongEdgeNeighbour(Ground *ground, s32 index, GroundFace **faces)
{
    Vec3 edge;
    s32 longest;
    GroundFace *face;
    GroundFace *result;
    GroundVertex *from;
    GroundVertex *to;
    s32 most = 0;
    s32 length;
    s32 i;

    face = faces[0] = &ground->faces[index];
    for (i = 0; i < 4; i++) {
        from = &ground->vertices[face->vertices[i]];
        to = &ground->vertices[face->vertices[(i + 1) & 3]];
        edge.x = to->x - from->x;
        edge.y = to->y - from->y;
        edge.z = to->z - from->z;
        length = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
        if (length > most) {
            most = length;
            longest = i;
        }
    }
    faces[1] = StepToNeighbourFace(ground, face, &longest);
    if (faces[1] < faces[0]) {
        face = faces[0];
        faces[0] = faces[1];
        faces[1] = face;
    }
    return result; /* BUG: never set. No caller looks at it. */
}

/* Name guessed. */
void GetUnitFightHealth(s32 side, s32 entry, FightHealth *health)
{
    TeamUnit *unit = &g_teams[side].units[g_sidePieces[side][entry].unit];

    health->health = unit->health;
    health->maxHealth = unit->maxHealth;
    health->energy = health->maxEnergy = unit->maxEnergy;
}

/* The piece that fights for a side. */
static inline TeamUnit *GetFighter(s32 side)
{
    if (!(g_flags & 2)) {
        return &g_teams[side].units[g_sidePieces[side][GetCurrentChoice(side)].unit];
    }
    return &g_teams[side].units[g_teams[side].current];
}

/* Takes the health of a piece into a fight. */
s8 LoadFightHealth(s32 side, FightHealth *health)
{
    TeamUnit *unit;

    if (g_turn.state == 2) {
        return 0;
    }
    unit = GetFighter(side);
    health->health = unit->health;
    health->maxHealth = unit->maxHealth;
    health->energy = health->maxEnergy = unit->maxEnergy;
    return 1;
}

/* And brings it back. */
void StoreFightHealth(s32 side, FightHealth *health)
{
    TeamUnit *unit = GetFighter(side);

    unit->health = health->health;
    unit->maxHealth = health->maxHealth;
    unit->energy = health->energy;
    unit->maxEnergy = health->maxEnergy;
}
