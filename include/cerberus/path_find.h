#ifndef PATH_FIND_H
#define PATH_FIND_H

#include "scene_draw.h"

/* A search for the way to a place. */
typedef struct {
    PathStep *steps; /* where to put it, NULL if only the distance matters */
    u32 distance;    /* a longer way is of no use */
    Vec3 from;
    Vec3 unk14[2]; /* it has the size of a PathTracer, which starts from it (TracePath) */
} PathSearch;

/* A place where one comes out that goes to one of some others. Those have this type too. */
typedef struct Landing {
    u8 unk00[0x34];
    Vec3 position;
    u8 unk40[0x1C];
    struct Landing *starts; /* the places that lead here */
    u32 distance;           /* squared, to sort a list by */
    s32 sector;
    struct Landing *next;
} Landing;

/* Finds the way to a place and puts how many steps it has into g_foundPath[0].count, 0 for none. */
s32 SearchPath(PathSearch *search, s32 sector, s32 answer, s32 toSector, Vec3 *to,
                  s32 targetAnswer);
/* What TracePath works with. */
extern PathTracer *g_startTracer;
extern PathTracer *g_pathTracer;
extern s32 g_tracerEdge;
extern s32 g_tracerReach[];

void TracePath(void);
s32 FindStraightPath(Vec3 *from, s32 fromSector, Vec3 *to, s32 toSector, s32 answer, s8 trace);
void AvoidFirstObstacle(Object *object, PathStep *steps, s32 sector, s32 a);
s8 FindSectorPath(PathSearch *search, s32 fromSector, s32 answer, s32 toSector, Vec3 *to,
                 s32 targetAnswer);

#endif
