#ifndef SCENE_DRAW_H
#define SCENE_DRAW_H

#include "computer_fighter.h"
#include "world.h"

/* A place that a path over the ground comes through: an edge between two faces. */
typedef struct {
    u8 leftFlags;  /* STEP_ flags; 0x08: the way may turn around this end? */
    u8 rightFlags;
    u8 sector; /* 0xFF for none? */
    s8 kind;   /* negative at the end? */
    Passage *passage;
    Passage *back; /* the way back, if the two sectors don't touch */
    Vec3 *left; /* the ends of the edge */
    Vec3 *right;
} PathEdge;

/* PathStep.flags, and the last argument of AdvancePathTracer */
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

/* The end of a path while it is followed. What can be reached from there in a straight line lies
 * between two directions. */
typedef struct {
    u8 leftStep; /* the edge that left comes from, */
    u8 rightStep; /* and right */
    u8 step;  /* the first one that has not been passed */
    u8 count; /* of g_foundPath */
    s32 length;
    Vec3 position;
    Vec3 left;
    Vec3 right;
} PathTracer;

extern PathEdge g_pathEdges[];
/* the places where the path has to turn or where something happens */
extern PathStep g_foundPath[];

void DrawScene(void);
void AdvancePathTracer(PathTracer *tracer, s32 last, Vec3 *move, s32 flags);

/* Functions of other areas that no header declares yet. */
void DrawGameFrame(void);

#endif
