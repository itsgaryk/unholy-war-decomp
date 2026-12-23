#include "common.h"
#include "gte.h"
#include "scratch.h"
#include "u_8009D838.h"

void func_8009D838(s32 x, s32 y, s32 z)
{
    s32 zeros;
    s32 least = 18;

    gte_ldlzc(x);
    gte_nop();
    gte_nop();
    gte_stlzc(&zeros);
    if (zeros < least) {
        least = zeros;
    }
    gte_ldlzc(y);
    gte_nop();
    gte_nop();
    gte_stlzc(&zeros);
    if (zeros < least) {
        least = zeros;
    }
    gte_ldlzc(z);
    gte_nop();
    gte_nop();
    gte_stlzc(&zeros);
    if (zeros < least) {
        least = zeros;
    }
    if (least < 18) {
        zeros = 18 - least;
    } else {
        zeros = 0;
    }
    g_scratch.normal.vx = x >> zeros;
    g_scratch.normal.vy = y >> zeros;
    g_scratch.normal.vz = z >> zeros;
    VectorNormalSS(&g_scratch.normal, &g_scratch.normal);
}

/* Multiplies the matrix by a turn around the x axis. It ends up in the coprocessor. */
void func_8009D924(MATRIX *m, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_X(&g_rotationX, cosine, sine);
    MUL_MATRIX0(&g_rotationX, m);
}

/* The same around the y axis, */
void func_8009D9D8(MATRIX *m, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    MUL_MATRIX0(&g_rotationY, m);
}

/* and around the z axis. */
void func_8009DA88(MATRIX *m, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_Z(&g_rotationZ, cosine, sine);
    MUL_MATRIX0(&g_rotationZ, m);
}

void func_8009DB38(MATRIX *m, s16 angleX, s16 angleY)
{
    s32 cosine;
    s32 sine;

    cosine = func_8005BC24(0x400 - angleY) >> 2;
    sine = func_8005BC24(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    cosine = func_8005BC24(0x400 - angleX) >> 2;
    sine = func_8005BC24(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    MUL_MATRIX(&g_rotationY);
    MUL_MATRIX0(&g_rotationX, m);
}

void func_8009DC84(RotMatrix *rotation, s16 angleX, s16 angleY)
{
    RotMatrix product;
    s32 cosine;
    s32 sine;

    cosine = func_8005BC24(0x400 - angleX) >> 2;
    sine = func_8005BC24(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    cosine = func_8005BC24(0x400 - angleY) >> 2;
    sine = func_8005BC24(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    MulRotMatrix0((MATRIX *)&g_rotationY, (MATRIX *)&product);
    gte_MulMatrix0(&product, &g_rotationX, rotation);
    gte_SetRotMatrix(rotation);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009DE98);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009E338);

void func_8009E4B4(RotMatrix *to, RotMatrix *from, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_Z(&g_rotationZ, cosine, sine);
    gte_MulMatrix0(from, &g_rotationZ, to);
}

void func_8009E638(RotMatrix *to, RotMatrix *from, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_X(&g_rotationX, cosine, sine);
    gte_MulMatrix0(from, &g_rotationX, to);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009E7BC);

void func_8009EAA4(RotMatrix *rotation, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_X(&g_rotationX, cosine, sine);
    *rotation = g_rotationX;
}

void func_8009EB70(RotMatrix *rotation, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    *rotation = g_rotationY;
}

void func_8009EC3C(RotMatrix *rotation, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    SET_ROTATION_Z(&g_rotationZ, cosine, sine);
    *rotation = g_rotationZ;
}

void func_8009ED08(RotMatrix *rotation, s16 angleX, s16 angleY)
{
    s32 cosine;
    s32 sine;

    cosine = func_8005BC24(0x400 - angleY) >> 2;
    sine = func_8005BC24(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    cosine = func_8005BC24(0x400 - angleX) >> 2;
    sine = func_8005BC24(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    gte_MulMatrix0(&g_rotationY, &g_rotationX, rotation);
}

void func_8009EEEC(RotMatrix *rotation, s16 angleX, s16 angleY)
{
    s32 cosine;
    s32 sine;

    cosine = func_8005BC24(0x400 - angleX) >> 2;
    sine = func_8005BC24(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    cosine = func_8005BC24(0x400 - angleY) >> 2;
    sine = func_8005BC24(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    gte_MulMatrix0(&g_rotationX, &g_rotationY, rotation);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F0D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F520);

s32 func_8009F800(void)
{
    return ++SCRATCHPAD->ticks;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F828);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A0CFC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A2018);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A32C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A43B8);

void func_800A53C8(s32 index, s32 value)
{
    D_800DE8AC[index] = value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A53E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A57D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A5CB4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A5ED4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A6C08);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A7284);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A7FF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A81B0);
