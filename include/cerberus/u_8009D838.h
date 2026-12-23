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
extern u16 D_800CA10C[][16]; /* how likely a character beats another, 0x1000 for sure */
extern s16 D_800CA30C[][16]; /* what the terrain adds to that for each character */

void func_8009D838(s32 x, s32 y, s32 z);
void func_8009D924(MATRIX *m, s16 angle);
void func_8009D9D8(MATRIX *m, s16 angle);
void func_8009DA88(MATRIX *m, s16 angle);
void func_8009DB38(MATRIX *m, s16 angleX, s16 angleY);
void func_8009DC84(RotMatrix *rotation, s16 angleX, s16 angleY);
void func_8009DE98(RotMatrix *rotation, s16 angleX, s16 angleY, s16 angleZ);
void func_8009E338(MATRIX *m, Turn *turn);
void func_8009E4B4(RotMatrix *to, RotMatrix *from, s16 angle);
void func_8009E638(RotMatrix *to, RotMatrix *from, s16 angle);
void func_8009E7BC(RotMatrix *to, RotMatrix *from, s16 angleX, s16 angleY);
void func_8009EAA4(RotMatrix *rotation, s16 angle);
void func_8009EB70(RotMatrix *rotation, s16 angle);
void func_8009EC3C(RotMatrix *rotation, s32 angle);
void func_8009ED08(RotMatrix *rotation, s16 angleX, s16 angleY);
void func_8009EEEC(RotMatrix *rotation, s16 angleX, s16 angleY);
void func_8009F0D0(RotMatrix *rotation, s16 angleX, s16 angleY, s16 angleZ);
void func_8009F520(RotMatrix *rotation, Turn *turn);
s32 func_8009F800(void);
void func_800A53C8(s32 index, s32 value);
s32 func_800A53E4(s32 side, TeamUnit *unit, TeamUnit *enemy, s32 terrain);
s32 func_800A57D0(s32 side, s32 entry, s32 enemy, s32 terrain);

/* Makes a vector one unit (0x1000) long. */
#define VEC_NORMALIZE(v)                      \
    do {                                      \
        func_8009D838((v)->x, (v)->y, (v)->z); \
        (v)->x = SCRATCHPAD->normal.vx;       \
        (v)->y = SCRATCHPAD->normal.vy;       \
        (v)->z = SCRATCHPAD->normal.vz;       \
    } while (0)

/* Keeps the direction of a vector and gives it another length. */
#define VEC_SET_LENGTH(v, length)                              \
    do {                                                       \
        func_8009D838((v)->x, (v)->y, (v)->z);                 \
        (v)->x = FixedMul(SCRATCHPAD->normal.vx, (length), 12); \
        (v)->y = FixedMul(SCRATCHPAD->normal.vy, (length), 12); \
        (v)->z = FixedMul(SCRATCHPAD->normal.vz, (length), 12); \
    } while (0)

s32 func_800A6C08(MapPos *to, Mover *mover, MapPos *found, MapPos *last);

#endif
