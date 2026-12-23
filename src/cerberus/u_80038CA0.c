#include "common.h"
#include "gte.h"
#include "u_8001D088.h"
#include "u_80034748.h"
#include "u_800386AC.h"
#include "u_80038CA0.h"
#include "u_80098270.h"
#include "u_8009D838.h"

s32 D_800DDCE0;
s32 D_800DDCE4;
s32 D_800DDCE8;
s32 D_800DDCEC;

/* What the lights were set to last. */
s16 D_800DE72C;
s32 D_800DE730; /* brightness of the lights */
s32 D_800DE734; /* and of the ambient light, */
static CVECTOR D_800DE738; /* its colour, */
s32 D_800DE73C; /* and what it makes of 0x808080 */
static SVECTOR D_800DE740;
static SVECTOR D_800DE748;

/* One part of the ambient light, which is never negative. */
#define GET_AMBIENT(to, value, member)                                                             \
    do {                                                                                           \
        to = (FixedMul(value, D_800DE734, 12) + D_800DE748.member) >> 4;                           \
        if (to < 0) {                                                                              \
            to = 0;                                                                                \
        }                                                                                          \
    } while (0)

/* These two are do-while macros because only that gives the registers of func_80038CA0. */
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
s32 func_80038CA0(CVECTOR *color)
{
    SVECTOR normal;
    s32 lit;
    s8 cached;
    s32 level;
    s32 red;
    s32 green;
    s32 blue;

    cached = *(s32 *)&D_800DE738 == 0x808080 && D_800DE734 == D_800DDCE4 &&
             *(s32 *)color == *(s32 *)&D_800DE738;
    lit = D_800DE73C;
    if (lit == 0 || !cached) {
        level = color->cd * 16 + 0x1000;
        GET_AMBIENT(red, D_800DE740.vx + level, vx);
        GET_AMBIENT(green, D_800DE740.vy + level, vy);
        GET_AMBIENT(blue, D_800DE740.vz + level, vz);
        SET_AMBIENT(red, green, blue);
        normal.vx = normal.vy = normal.vz = 0;
        gte_ldrgb(color);
        gte_ldv0(&normal);
        gte_nccs();
        gte_strgb(&lit);
        SCRATCHPAD->unk14 |= 0x7FFFFFFF;
        if (cached) {
            D_800DE73C = lit;
        }
    }
    return lit;
}

void func_80038E54(void)
{
    func_80098F48((u8 *)&g_scratch.unk18, 0, 0x12);
    g_scratch.unk54 = D_800DE988->unkA0;
}

void func_80038EB0(s32 x, s32 y)
{
    D_800DDCE8 = FixedMul(D_800DDCE8, x, 12);
    D_800DDCEC = FixedMul(D_800DDCEC, y, 12);
}

void func_80038EFC(s32 *a, s32 *b)
{
    *a = D_800DDCE0;
    *b = D_800DDCE4;
}

/* Puts the colour of a light in its column of g_lightColors, at the brightness of now. */
static inline void SetLightColor(s16 *column, Light *light)
{
    if (D_800DE730 == FIXED_ONE ||
        (light->object != NULL && (light->object->flags & 0x8000))) {
        column[0] = light->shownRed;
        column[3] = light->shownGreen;
        column[6] = light->shownBlue;
    } else {
        column[0] = FixedMul(light->shownRed, D_800DE730, 12);
        column[3] = FixedMul(light->shownGreen, D_800DE730, 12);
        column[6] = FixedMul(light->shownBlue, D_800DE730, 12);
    }
}

/* Prepares the lights for a frame: marks what a changed light reaches, and loads the ones that
 * shine everywhere. */
void func_80038F14(void)
{
    s8 changed = 0;
    s8 none;
    Light *previous;
    Light *light;
    s16 *column;

    if (D_800DDCE8 != D_800DDCE0) {
        D_800DDCE0 = D_800DDCE8;
        changed = 1;
    }
    D_800DDCE8 = FIXED_ONE;
    if (D_800DDCEC != D_800DDCE4) {
        D_800DDCE4 = D_800DDCEC;
        changed = 1;
    }
    D_800DDCEC = FIXED_ONE;
    if (changed) {
        func_80038864(NULL);
    }
    D_800DE740.vx = D_800DE740.vy = D_800DE740.vz = 0;
    D_800DE748.vx = D_800DE748.vy = D_800DE748.vz = 0;
    *(s32 *)&D_800DE738 = 0x808080;
    D_800DE73C = 0;
    light = D_800DE988->lights;
    SCRATCHPAD->unkB8 = 0;
    D_800DE730 = D_800DDCE0;
    D_800DE734 = D_800DDCE4;
    none = 0;
    previous = NULL;
    for (; light != NULL; light = light->next) {
        if (light->object == NULL || !(light->object->nodeFlags & NODE_DELETE)) {
            previous = light;
        } else {
            if (previous == NULL) {
                D_800DE988->lights = light->next;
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
            light->unk52 |= 1;
        }
        if (light->shownRed != light->red || light->shownGreen != light->green ||
            light->shownBlue != light->blue) {
            light->shownRed = light->red;
            light->shownGreen = light->green;
            light->shownBlue = light->blue;
            light->unk52 |= 1;
        }
        if (light->unk52 & 1) {
            if (!changed) {
                func_80038864(light);
            }
            if (light->unk53 != 2) {
                changed = 1;
                if (light->unk53 == 1) {
                    func_8009D838(light->position.x, light->position.y, light->position.z);
                    light->direction.vx = SCRATCHPAD->normal.vx;
                    light->direction.vy = SCRATCHPAD->normal.vy;
                    light->direction.vz = SCRATCHPAD->normal.vz;
                }
            }
            light->unk40.x = light->unk40.y = light->unk40.z = 0;
        }
        light->unk52 &= ~3;
        if (!(light->nodeFlags & 0x85)) {
            light->unk52 |= 2;
            switch (light->unk53) {
            case 0:
                if (light->object != NULL && (light->object->flags & 0x8000)) {
                    D_800DE748.vx += light->shownRed;
                    D_800DE748.vy += light->shownGreen;
                    D_800DE748.vz += light->shownBlue;
                } else {
                    D_800DE740.vx += light->shownRed;
                    D_800DE740.vy += light->shownGreen;
                    D_800DE740.vz += light->shownBlue;
                }
                break;
            case 2:
                none = 1;
                break;
            case 1:
                if (SCRATCHPAD->unkB8 == 3) {
                    light->unk52 &= ~2;
                } else {
                    column = &g_lightColors.m[0][SCRATCHPAD->unkB8];
                    SetLightColor(column, light);
                    g_activeLights[SCRATCHPAD->unkB8++] = light;
                }
                break;
            }
        }
    }
    gte_SetColorMatrix(&g_lightColors);
    g_activeLights[SCRATCHPAD->unkB8] = NULL;
    if (!none) {
        func_80098F48((u8 *)&g_lightDirections, 0, sizeof(g_lightDirections));
        SCRATCHPAD->unkB8 = 3;
    }
    SCRATCHPAD->unk14 = 0x7FFFFFFF;
}

void func_80039448(Object *object, Light *light)
{
    Light *next;
    Light *previous = NULL;

    light->unk52 &= ~2;
    light->object = object;
    next = D_800DE988->lights;
    if (light->unk53 != 2) {
        while (next != NULL && next->unk53 == 2) {
            previous = next;
            next = next->next;
        }
    }
    light->next = next;
    if (previous == NULL) {
        D_800DE988->lights = light;
    } else {
        previous->next = light;
    }
}

/* Sets the brightness of the lights and of the ambient light, negative for the usual ones. A
 * `radius` other than 0 also asks for the lights that reach a thing of that size at `position`. */
s32 func_800394C8(Vec3 *position, s32 radius, s32 brightness, s32 ambient, CVECTOR *color)
{
    Light **lights;
    Light *light;
    s16 *column;

    if (brightness < 0) {
        brightness = D_800DDCE0;
    }
    if (ambient < 0) {
        ambient = D_800DDCE4;
    }
    if (SCRATCHPAD->unkB8 != 0) {
        if (SCRATCHPAD->unkB8 == 3) {
            radius = 0;
            SCRATCHPAD->unkB9 = 3;
        }
        if (brightness != D_800DE730) {
            D_800DE730 = brightness;
            lights = g_activeLights;
            column = g_lightColors.m[0];
            for (light = *lights++; light != NULL && light->unk53 == 1; light = *lights++) {
                SetLightColor(column, light);
                column++;
            }
            gte_SetColorMatrix(&g_lightColors);
        }
    }
    if (color == NULL) {
        color = &D_800DDCF0;
    }
    if (ambient != D_800DE734 || (*(s32 *)color & 0xFFFFFF) != *(s32 *)&D_800DE738) {
        D_800DE734 = ambient;
        D_800DE748.vx += (color->r - D_800DE738.r) << 4;
        D_800DE748.vy += (color->g - D_800DE738.g) << 4;
        D_800DE748.vz += (color->b - D_800DE738.b) << 4;
        *(s32 *)&D_800DE738 = *(s32 *)color & 0xFFFFFF;
        SCRATCHPAD->unk14 |= 0x7FFFFFFF;
    }
    D_800DE72C = radius;
    if (D_800DE72C != 0) {
        D_800E01B8 = *position;
    }
    g_flags &= ~1;
    return brightness != 0 || ambient != 0;
}

/* Adds the lights that reach the thing at D_800E01B8 to the ones that shine everywhere. */
void func_80039794(void)
{
    Vec3 distance;
    Light *light;
    Light **used = &g_activeLights[SCRATCHPAD->unkB8];
    s16 *column = &g_lightColors.m[0][SCRATCHPAD->unkB8];
    s32 range;

    for (light = D_800DE988->lights; light != NULL && light->unk53 == 2; light = light->next) {
        if (light->unk52 & 2) {
            range = light->range + D_800DE72C;
            distance.x = light->position.x - light->unk40.x - D_800E01B8.x;
            distance.y = light->position.y - light->unk40.y - D_800E01B8.y;
            distance.z = light->position.z - light->unk40.z - D_800E01B8.z;
            if ((u32)(distance.x + (range << 5)) <= range << 6 &&
                (u32)(distance.y + (range << 5)) <= range << 6 &&
                (u32)(distance.z + (range << 5)) <= range << 6 &&
                VEC_DOT(&distance, &distance) <= FixedMul(range << 5, range << 5, 12)) {
                if (D_800DE730 == FIXED_ONE ||
                    (light->object != NULL && (light->object->flags & 0x8000))) {
                    column[0] = light->shownRed;
                    column[3] = light->shownGreen;
                    column[6] = light->shownBlue;
                } else if (D_800DE730 != 0) {
                    column[0] = FixedMul(light->shownRed, D_800DE730, 12);
                    column[3] = FixedMul(light->shownGreen, D_800DE730, 12);
                    column[6] = FixedMul(light->shownBlue, D_800DE730, 12);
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
    SCRATCHPAD->unkB9 = used - g_activeLights;
    if (SCRATCHPAD->unkB8 < SCRATCHPAD->unkB9) {
        gte_SetColorMatrix(&g_lightColors);
    }
    *used = NULL;
    func_80098F48((u8 *)g_lightDirections.m[SCRATCHPAD->unkB9], 0,
                  (u8 *)(&g_lightDirections + 1) - (u8 *)g_lightDirections.m[SCRATCHPAD->unkB9]);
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
s32 func_80039ACC(s32 count)
{
    SVECTOR distance;
    Light **used;
    Light *light;
    s16 *row;

    if (D_800DE72C != 0) {
        func_80039794();
        D_800DE72C = 0;
    }
    if (count != 0) {
        count = SCRATCHPAD->unkB9 - SCRATCHPAD->unkB8 - count;
        if (count < 0 && (D_800DDD58->flags & 4)) {
            return -1;
        }
        func_8009EEEC(&g_viewRotation, -D_800DDD58->view.unk00, -D_800DDD58->view.heading);
        gte_SetRotMatrix(&g_viewRotation);
    }
    if (SCRATCHPAD->unkB9 != 0) {
        used = g_activeLights;
        row = g_lightDirections.m[0];
        while ((light = *used++) != NULL) {
            if (light->unk53 == 1) {
                TURN_TO_VIEW(&light->direction, row);
                row += 3;
            } else {
                distance.vx = (light->position.x - light->unk40.x - g_viewPosition.x) >> 5;
                distance.vy = (light->position.y - light->unk40.y - g_viewPosition.y) >> 5;
                distance.vz = (light->position.z - light->unk40.z - g_viewPosition.z) >> 5;
                TURN_TO_VIEW(&distance, &light->direction);
            }
        }
    }
    /* In a loop because only that keeps the store in front of the test. */
    do {
        SCRATCHPAD->unk14 &= 0x7FFFFFFF;
    } while (0);
    if (SCRATCHPAD->unkB9 == SCRATCHPAD->unkB8) {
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
    if (least == 0) {
        if (middle == 0) {
            least = most;
        } else {
            least = (middle * 51 + most * 123) >> 7;
        }
    } else {
        least = (least * 36 + middle * 48 + most * 120) >> 7;
    }
    return least;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80038CA0", func_80039D50);
#else
/* What is left: the order of the blocks in ApproximateLength (the original goes on with the range
 * right after its first return) and the registers of the products for y and z. Tried returns, one
 * result, a switch, nested and flat tests. */
s32 func_80039D50(SVECTOR *position, s32 level)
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
            if (SCRATCHPAD->unkB9 == SCRATCHPAD->unkB8) {
                gte_SetLightMatrix(&g_lightDirections);
            }
        }
        change = level & 0x7FFFFFFF;
        GET_AMBIENT(red, SCRATCHPAD->unk54.vx + D_800DE740.vx + change, vx);
        GET_AMBIENT(green, SCRATCHPAD->unk54.vy + D_800DE740.vy + change, vy);
        GET_AMBIENT(blue, SCRATCHPAD->unk54.vz + D_800DE740.vz + change, vz);
        SET_AMBIENT(red, green, blue);
    }
    if (SCRATCHPAD->unkB9 > SCRATCHPAD->unkB8) {
        change = (u32)level >> 31;
        row = g_lightDirections.m[SCRATCHPAD->unkB8];
        used = &g_activeLights[SCRATCHPAD->unkB8];
        light = *used;
        do {
            x = light->direction.vx - position->vx;
            y = light->direction.vy - position->vy;
            z = light->direction.vz - position->vz;
            length = ApproximateLength(x, y, z);
            scale = light->range - length;
            if (scale <= 0) {
                row[0] = row[1] = row[2] = 0;
            } else {
                if (scale >= light->unk6C) {
                    scale = 0x1000000 / (length << 5);
                } else {
                    temp = 0x40000000 / ((length * light->unk6C) >> 2);
                    scale = FixedMul(scale << 5, temp, 18);
                }
                if (change) {
                    scale = -scale;
                }
                x *= scale;
                row[0] = x >> 7;
                y *= scale;
                row[1] = y >> 7;
                z *= scale;
                row[2] = z >> 7;
            }
            row += 3;
        } while ((light = *++used) != NULL);
        gte_SetLightMatrix(&g_lightDirections);
        return 1;
    }
    return 0;
}
#endif

void func_8003A218(Light *light, Vec3 *color)
{
    light->red = color->x <= 0 ? 0 : color->x;
    light->green = color->y <= 0 ? 0 : color->y;
    light->blue = color->z <= 0 ? 0 : color->z;
}

/* Finds the face next to `index` over its longest edge, and gives the two in order of address. */
GroundFace *func_8003A264(Ground *ground, s32 index, GroundFace **faces)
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
    faces[1] = func_800362A8(ground, face, &longest);
    if (faces[1] < faces[0]) {
        face = faces[0];
        faces[0] = faces[1];
        faces[1] = face;
    }
    return result; /* BUG: never set. No caller looks at it. */
}

void func_8003A394(s32 side, s32 entry, FightHealth *health)
{
    TeamUnit *unit = &D_8011C5B4[side].units[D_8011DCF4[side][entry].unit];

    health->health = unit->health;
    health->maxHealth = unit->maxHealth;
    health->unk04 = health->unk06 = unit->unk0A;
}

/* The piece that fights for a side. */
static inline TeamUnit *GetFighter(s32 side)
{
    if (!(g_flags & 2)) {
        return &D_8011C5B4[side].units[D_8011DCF4[side][func_80060874(side)].unit];
    }
    return &D_8011C5B4[side].units[D_8011C5B4[side].current];
}

/* Takes the health of a piece into a fight. */
s8 func_8003A414(s32 side, FightHealth *health)
{
    TeamUnit *unit;

    if (D_8011BE5C.state == 2) {
        return 0;
    }
    unit = GetFighter(side);
    health->health = unit->health;
    health->maxHealth = unit->maxHealth;
    health->unk04 = health->unk06 = unit->unk0A;
    return 1;
}

/* And brings it back. */
void func_8003A538(s32 side, FightHealth *health)
{
    TeamUnit *unit = GetFighter(side);

    unit->health = health->health;
    unit->maxHealth = health->maxHealth;
    unit->unk06 = health->unk04;
    unit->unk0A = health->unk06;
}
