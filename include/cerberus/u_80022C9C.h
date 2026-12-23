#ifndef U_80022C9C_H
#define U_80022C9C_H

#include "u_80021CC8.h"

/* A search for the way to a place. */
typedef struct {
    PathStep *steps; /* where to put it, NULL if only the distance matters */
    u32 distance;    /* a longer way is of no use */
    Vec3 from;
    Vec3 unk14[2]; /* it has the size of a PathTracer, which starts from it (func_80022C9C) */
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

/* Finds the way to a place and puts how many steps it has into D_800DE9D0[0].count, 0 for none. */
s32 func_8002669C(PathSearch *search, s32 sector, s32 answer, s32 toSector, Vec3 *to,
                  s32 targetAnswer);
/* What func_80022C9C works with. */
extern PathTracer *D_800DF7E0;
extern PathTracer *D_800DF7E4;
extern s32 D_800DF7E8;
extern s32 D_800DF7EC[];

void func_80022C9C(void);
s32 func_80024D58(Vec3 *from, s32 fromSector, Vec3 *to, s32 toSector, s32 answer, s8 trace);
void func_80028B50(Object *object, PathStep *steps, s32 sector, s32 a);
s8 func_80025B78(PathSearch *search, s32 fromSector, s32 answer, s32 toSector, Vec3 *to,
                 s32 targetAnswer);

#endif
