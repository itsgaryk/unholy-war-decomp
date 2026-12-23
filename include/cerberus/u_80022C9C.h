#ifndef U_80022C9C_H
#define U_80022C9C_H

#include "u_80021CC8.h"

/* A search for the way to a place. */
typedef struct {
    PathStep *steps; /* where to put it, NULL if only the distance matters */
    u32 distance;    /* a longer way is of no use */
    Vec3 from;
} PathSearch;

s32 func_80024D58(Vec3 *from, s32 fromSector, Vec3 *to, s32 toSector, s32 answer, s8 trace);
void func_80028B50(Object *object, PathStep *steps, s32 sector, s32 a);
s32 func_80025B78(PathSearch *search, s32 fromSector, s32 answer, s32 toSector, Vec3 *to);

#endif
