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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009D924);
#else
/* What is left: the matrix address goes through $v1 instead of straight into $a0. Tried a local for
 * the matrix, for the result and for the negated sine, and s16 locals. */
void func_8009D924(MATRIX *m, s16 angle)
{
    s32 cosine = func_8005BC24(0x400 - angle) >> 2;
    s32 sine = func_8005BC24(angle) >> 2;

    g_scratch.rotationX.m[1][1] = cosine;
    g_scratch.rotationX.m[2][1] = sine;
    g_scratch.rotationX.m[1][2] = -sine;
    g_scratch.rotationX.m[2][2] = cosine;
    gte_SetRotMatrix(MulRotMatrix0((MATRIX *)&g_scratch.rotationX, m));
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009D9D8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009DA88);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009DB38);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009DC84);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009DE98);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009E338);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009E4B4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009E638);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009E7BC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009EAA4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009EB70);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009EC3C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009ED08);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009EEEC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F0D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F520);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F800);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_8009F828);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A0CFC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A2018);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A32C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A43B8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A53C8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A53E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A57D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A5CB4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A5ED4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A6C08);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A7284);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A7FF4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009D838", func_800A81B0);
