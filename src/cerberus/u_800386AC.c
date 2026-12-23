#include "common.h"
#include "scene.h"
#include "u_800386AC.h"
#include "random_trig.h"

s8 g_stageListIndex;

/* Starts the list of stages from the front, in a new random order if asked. */
void ResetStageList(s8 shuffle)
{
    s16 deck[16];
    s32 count;
    s32 i;
    s32 k;

    if (shuffle) {
        for (count = 13; count >= 0; count--) {
            deck[count] = count;
        }
        count = 14;
        if (g_flags2 & 0x8000) {
            deck[count] = count;
            count++;
            if (g_flags2 & 0x10000) {
                deck[count] = count;
                count++;
            }
        } else if (g_flags2 & 0x10000) {
            deck[count++] = 15;
        }
        i = 0;
        do {
            k = NextRandom() % count;
            g_stageList[i++] = deck[k];
            for (; k < count - 1; k++) {
                deck[k] = deck[k + 1];
            }
        } while (--count != 0);
        g_stageList[i] = -1;
    }
    g_stageListIndex = 0;
}

void ClearStageList(void)
{
    g_stageListIndex = -1;
}

/* The next stage of the list. */
s16 TakeNextStage(void)
{
    s32 stage;

    stage = g_stageList[g_stageListIndex];
    g_stageListIndex++;
    if (g_stageList[g_stageListIndex] == -1) {
        g_stageListIndex = 0;
    }
    return stage;
}

s32 HasStageList(void)
{
    return g_stageListIndex != -1;
}

/* Marks a thing if a light reaches it, before or after the part of its position in unk40. */
#define RELIGHT(thing, center, radius)                                                             \
    if (everywhere) {                                                                              \
        (thing)->nodeFlags |= NODE_RELIGHT;                                                        \
    } else {                                                                                       \
        distance.x = light->position.x - (center).x;                                               \
        distance.y = light->position.y - (center).y;                                               \
        distance.z = light->position.z - (center).z;                                               \
        reach = (radius);                                                                          \
        reach = (u32)(reach * reach) >> 2;                                                         \
        if ((u32)VEC_DOT(&distance, &distance) < reach) {                                          \
            (thing)->nodeFlags |= NODE_RELIGHT;                                                    \
        } else {                                                                                   \
            distance.x -= light->offset.x;                                                         \
            distance.y -= light->offset.y;                                                         \
            distance.z -= light->offset.z;                                                         \
            if ((u32)VEC_DOT(&distance, &distance) < reach) {                                      \
                (thing)->nodeFlags |= NODE_RELIGHT;                                                \
            }                                                                                      \
        }                                                                                          \
    }

/* Marks everything that a light reaches as lit in a new way, all of it without a light or for one
 * that shines everywhere. */
void MarkLitByLight(Light *light)
{
    Vec3 distance;
    Ground *ground;
    Prop *prop;
    Object *object;
    s32 reach;
    s8 everywhere = 0;

    if (light == NULL || light->kind != 2) {
        everywhere = 1;
    }
    for (ground = g_world->grounds; ground != NULL; ground = ground->nextInList) {
        if (!(ground->nodeFlags & (NODE_HIDDEN | NODE_RELIGHT)) &&
            !(ground->flags & SHAPE_INVISIBLE) &&
            ground->faceCount != 0) {
            RELIGHT(ground, ground->center, ground->radius + light->range)
        }
    }
    for (prop = g_world->props; prop != NULL; prop = prop->next) {
        if (!(prop->nodeFlags & (NODE_HIDDEN | NODE_RELIGHT)) && !(prop->flags & SHAPE_INVISIBLE)) {
            RELIGHT(prop, prop->position, light->range + prop->radius)
        }
    }
    for (object = g_shadowedObjects; object != NULL; object = object->next) {
        object->flags |= 4;
    }
}
