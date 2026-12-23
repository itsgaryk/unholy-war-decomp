#ifndef U_8004CF94_H
#define U_8004CF94_H

#include "u_80034748.h"
#include "u_8003427C.h"
#include "u_800451F4.h"
#include "u_8005CCB0.h"

#define PAIR_LIST_LENGTH 12

typedef struct {
    s32 first;
    s32 second;
} Pair;

extern Pair g_hitPairs[PAIR_LIST_LENGTH];
extern s32 g_hitPairCount; /* entries in g_hitPairs */

/* Is one place within a distance of another on each axis? */
#define IS_WITHIN(a, b, distance)                              \
    ((u32)((a)->x - (b)->x + (distance)) <= (distance) * 2 &&  \
     (u32)((a)->y - (b)->y + (distance)) <= (distance) * 2 &&  \
     (u32)((a)->z - (b)->z + (distance)) <= (distance) * 2)

void AddHitPair(s32 first, s32 second);

#endif
