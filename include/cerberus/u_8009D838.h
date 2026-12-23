#ifndef U_8009D838_H
#define U_8009D838_H

#include "sdk.h"
#include "scratch.h"
#include "strategy.h"
#include "random_trig.h"

/* Only the sines and cosines of the matrices are written; the ones and zeros are there already. */
#define SET_ROTATION_X(to, cosine, sine)                                      \
    (to)->m[1][1] = (cosine);                                                 \
    (to)->m[2][1] = (sine);                                                   \
    (to)->m[1][2] = -(sine);                                                  \
    (to)->m[2][2] = (cosine)

#define SET_ROTATION_Y(to, cosine, sine)                                      \
    (to)->m[0][0] = (cosine);                                                 \
    (to)->m[2][0] = -(sine);                                                  \
    (to)->m[0][2] = (sine);                                                   \
    (to)->m[2][2] = (cosine)

#define SET_ROTATION_Z(to, cosine, sine)                                      \
    (to)->m[0][0] = (cosine);                                                 \
    (to)->m[1][0] = (sine);                                                   \
    (to)->m[0][1] = -(sine);                                                  \
    (to)->m[1][1] = (cosine)

/* Puts the product of two matrices, or of the one in the coprocessor and another, in the
 * coprocessor. MulRotMatrix0 also writes it over the second one.
 * Macros in a do-while, not functions: the compiler moves no instruction into or out of the loop. */
#define MUL_MATRIX0(a, b)                                                     \
    do {                                                                      \
        gte_SetRotMatrix(MulRotMatrix0((MATRIX *)(a), (MATRIX *)(b)));        \
    } while (0)

#define MUL_MATRIX(a)                                                         \
    do {                                                                      \
        gte_SetRotMatrix(MulRotMatrix((MATRIX *)(a)));                        \
    } while (0)

extern RotMatrix g_rotationX; /* a turn around the x axis, */
extern RotMatrix g_rotationY; /* the y axis, */
extern RotMatrix g_rotationZ; /* and the z axis */
extern s32 g_computerButtons[];
/* Name guessed. How likely a character beats another, 0x1000 for sure */
extern u16 g_winOdds[][16];
extern s16 g_terrainOdds[][16]; /* Name guessed. What the terrain adds to that for each character */

void NormalizeToScratch(s32 x, s32 y, s32 z);
void TurnByX(MATRIX *m, s16 angle);
void TurnByY(MATRIX *m, s16 angle);
void TurnByZ(MATRIX *m, s16 angle);
void TurnByYX(MATRIX *m, s16 angleX, s16 angleY);
void TurnLoadedMatrixYX(RotMatrix *rotation, s16 angleX, s16 angleY);
void TurnLoadedMatrixXYZ(RotMatrix *rotation, s16 angleX, s16 angleY, s16 angleZ);
void ApplyTurn(MATRIX *m, Turn *turn);
void MultiplyRotationZ(RotMatrix *to, RotMatrix *from, s16 angle);
void MultiplyRotationX(RotMatrix *to, RotMatrix *from, s16 angle);
void MultiplyRotationYX(RotMatrix *to, RotMatrix *from, s16 angleX, s16 angleY);
void MakeRotationX(RotMatrix *rotation, s16 angle);
void MakeRotationY(RotMatrix *rotation, s16 angle);
void MakeRotationZ(RotMatrix *rotation, s32 angle);
void MakeRotationYX(RotMatrix *rotation, s16 angleX, s16 angleY);
void MakeRotationXY(RotMatrix *rotation, s16 angleX, s16 angleY);
void MakeRotationXYZ(RotMatrix *rotation, s16 angleX, s16 angleY, s16 angleZ);
void MatrixToTurn(RotMatrix *rotation, Turn *turn);
s32 NextTick(void);
void SetComputerButtons(s32 index, s32 value);
s32 SimulateAiFight(s32 side, TeamUnit *unit, TeamUnit *enemy, s32 terrain);
s32 RateTerrainFights(s32 side, s32 entry, s32 enemy, s32 terrain);

/* Makes a vector one unit (0x1000) long. */
#define VEC_NORMALIZE(v)                      \
    do {                                      \
        NormalizeToScratch((v)->x, (v)->y, (v)->z); \
        (v)->x = SCRATCHPAD->normal.vx;       \
        (v)->y = SCRATCHPAD->normal.vy;       \
        (v)->z = SCRATCHPAD->normal.vz;       \
    } while (0)

/* Keeps the direction of a vector and gives it another length. */
#define VEC_SET_LENGTH(v, length)                              \
    do {                                                       \
        NormalizeToScratch((v)->x, (v)->y, (v)->z);                 \
        (v)->x = FixedMul(SCRATCHPAD->normal.vx, (length), 12); \
        (v)->y = FixedMul(SCRATCHPAD->normal.vy, (length), 12); \
        (v)->z = FixedMul(SCRATCHPAD->normal.vz, (length), 12); \
    } while (0)

s32 FindTurnStopCell(MapPos *to, Mover *mover, MapPos *found, MapPos *last);

#endif
