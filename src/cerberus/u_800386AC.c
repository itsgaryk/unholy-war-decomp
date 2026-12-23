#include "common.h"
#include "u_8003427C.h"
#include "u_800386AC.h"
#include "u_8005BAE0.h"

s8 D_800DDCDF;

/* Starts the list of stages from the front, in a new random order if asked. */
void func_800386AC(s8 shuffle)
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
            k = func_8005BAE0() % count;
            D_800E01A4[i++] = deck[k];
            for (; k < count - 1; k++) {
                deck[k] = deck[k + 1];
            }
        } while (--count != 0);
        D_800E01A4[i] = -1;
    }
    D_800DDCDF = 0;
}

void func_800387E8(void)
{
    D_800DDCDF = -1;
}

/* The next stage of the list. */
s16 func_800387F8(void)
{
    s32 unused[1]; /* the original has room on the stack that nothing uses */
    s32 stage;

    stage = D_800E01A4[D_800DDCDF];
    D_800DDCDF++;
    if (D_800E01A4[D_800DDCDF] == -1) {
        D_800DDCDF = 0;
    }
    return stage;
}

s32 func_80038850(void)
{
    return D_800DDCDF != -1;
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
            distance.x -= light->unk40.x;                                                          \
            distance.y -= light->unk40.y;                                                          \
            distance.z -= light->unk40.z;                                                          \
            if ((u32)VEC_DOT(&distance, &distance) < reach) {                                      \
                (thing)->nodeFlags |= NODE_RELIGHT;                                                \
            }                                                                                      \
        }                                                                                          \
    }

/* Marks everything that a light reaches as lit in a new way, all of it without a light or for one
 * that shines everywhere. */
void func_80038864(Light *light)
{
    Vec3 distance;
    Ground *ground;
    Prop *prop;
    Object *object;
    s32 reach;
    s8 everywhere = 0;

    if (light == NULL || light->unk53 != 2) {
        everywhere = 1;
    }
    for (ground = D_800DE988->grounds; ground != NULL; ground = ground->unk00) {
        if (!(ground->nodeFlags & (NODE_VISIBLE | NODE_RELIGHT)) && !(ground->flags & 0x100) &&
            ground->faceCount != 0) {
            RELIGHT(ground, ground->center, ground->radius + light->range)
        }
    }
    for (prop = D_800DE988->props; prop != NULL; prop = prop->next) {
        if (!(prop->nodeFlags & (NODE_VISIBLE | NODE_RELIGHT)) && !(prop->flags & 0x100)) {
            RELIGHT(prop, prop->position, light->range + prop->radius)
        }
    }
    for (object = D_800DE930; object != NULL; object = object->next) {
        object->flags |= 4;
    }
}
