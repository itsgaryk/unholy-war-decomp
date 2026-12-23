#ifndef U_80021CC8_H
#define U_80021CC8_H

#include "u_8002B57C.h"
#include "world.h"

/* A way from one sector to another? */
typedef struct {
    u8 unk00[8];
    u8 sector; /* the one that it leads to, 0xFF for none */
} Passage;

/* A place that a path over the ground comes through: an edge between two faces. */
typedef struct {
    s16 unk00;
    u8 sector; /* 0xFF for none? */
    s8 kind;   /* negative at the end? */
    Passage *unk04;
    void *unk08;
    Vec3 *left; /* the ends of the edge */
    Vec3 *right;
} PathEdge;

/* PathStep.flags, and the last argument of func_800221E0 */
#define STEP_LAST 0x10
#define STEP_SECTOR 0x20
#define STEP_END 0x40
#define STEP_REPEAT 0x80

/* VEC_SUB without the loop. */
#define VEC_SUB_PLAIN(to, a, b)                                               \
    {                                                                         \
        (to)->x = (a)->x - (b)->x;                                            \
        (to)->y = (a)->y - (b)->y;                                            \
        (to)->z = (a)->z - (b)->z;                                            \
    }
#define CROSS_XZ(a, b) (FixedMul((a)->x, (b)->z, 12) - FixedMul((a)->z, (b)->x, 12))
#define SQUARE_XZ(v) (FixedMul((v)->x, (v)->x, 12) + FixedMul((v)->z, (v)->z, 12))
#define LENGTH_XZ(v)                                                          \
    (SQUARE_XZ(v) < 0 ? SquareRoot12((u32)SQUARE_XZ(v) >> 2) << 1 : SquareRoot12(SQUARE_XZ(v)))

/* The end of a path while it is followed. */
typedef struct {
    s16 unk00;
    u8 step;  /* the first one that has not been passed */
    u8 count; /* of D_800DE9D0 */
    s32 length;
    Vec3 position;
} PathTracer;

extern PathEdge D_800DF010[];
extern PathStep D_800DE9D0[]; /* the places where the path has to turn or where something happens */

void func_80021CC8(void);
void func_800221E0(PathTracer *tracer, s32 last, Vec3 *move, s32 flags);

/* Functions of other areas that no header declares yet. */
void func_8005B874(void);

#endif
