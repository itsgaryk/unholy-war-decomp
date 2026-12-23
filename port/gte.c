/*
 * The geometry coprocessor (GTE) and libgte. Everything here is empty for now: DECOMP-298.
 *
 * The results steer the game, so they have to be exact: whole numbers with the original's rounding,
 * limits and FLAG bits, no floating point. The empty versions store zeros, so that a run repeats.
 */
#include <string.h>

#include "port.h"
#include "sdk.h"
#include "port_gte.h"

void gte_ldv0(const void *r0)
{
    PORT_TODO();
}

void gte_ldv01(const void *r0, const void *r1)
{
    PORT_TODO();
}

void gte_ldv3(const void *r0, const void *r1, const void *r2)
{
    PORT_TODO();
}

void gte_ldrgb(const void *r0)
{
    PORT_TODO();
}

void gte_lddp(s32 r0)
{
    PORT_TODO();
}

void gte_ldsv(const void *r0)
{
    PORT_TODO();
}

void gte_ldclmv(const void *r0)
{
    PORT_TODO();
}

void gte_ldlzc(s32 r0)
{
    PORT_TODO();
}

void gte_ldopv1(const void *r0)
{
    PORT_TODO();
}

void gte_ldopv2SV(const void *r0)
{
    PORT_TODO();
}

void gte_SetRotMatrix(const void *r0)
{
    PORT_TODO();
}

void gte_SetLightMatrix(const void *r0)
{
    PORT_TODO();
}

void gte_SetLightRow(const void *r0)
{
    PORT_TODO();
}

void gte_SetColorMatrix(const void *r0)
{
    PORT_TODO();
}

void gte_ldtr(s32 r0, s32 r1, s32 r2)
{
    PORT_TODO();
}

void gte_SetTransVector(const void *r0)
{
    PORT_TODO();
}

void gte_SetBackColor(s32 r0, s32 r1, s32 r2)
{
    PORT_TODO();
}

void gte_SetGeomOffset(s32 r0, s32 r1)
{
    PORT_TODO();
}

void gte_SetGeomScreen(s32 r0)
{
    PORT_TODO();
}

void gte_ReadRotMatrix(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 20);
}

void gte_ldrotidentity(void)
{
    PORT_TODO();
}

void gte_rtps(void)
{
    PORT_TODO();
}

void gte_rtpt(void)
{
    PORT_TODO();
}

void gte_nclip(void)
{
    PORT_TODO();
}

void gte_avsz4(void)
{
    PORT_TODO();
}

void gte_nccs(void)
{
    PORT_TODO();
}

void gte_ncct(void)
{
    PORT_TODO();
}

void gte_op12(void)
{
    PORT_TODO();
}

void gte_gpf12(void)
{
    PORT_TODO();
}

void gte_gpl12(void)
{
    PORT_TODO();
}

void gte_rt(void)
{
    PORT_TODO();
}

void gte_rtv0(void)
{
    PORT_TODO();
}

void gte_rtir(void)
{
    PORT_TODO();
}

void gte_llir(void)
{
    PORT_TODO();
}

void gte_stsxy(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stsxy01(void *r0, void *r1)
{
    PORT_TODO();
    memset(r0, 0, 4);
    memset(r1, 0, 4);
}

void gte_stsxy3(void *r0, void *r1, void *r2)
{
    PORT_TODO();
    memset(r0, 0, 4);
    memset(r1, 0, 4);
    memset(r2, 0, 4);
}

void gte_stsxy3_f3(void *r0)
{
    PORT_TODO();
}

void gte_stsxy3_ft3(void *r0)
{
    PORT_TODO();
}

void gte_stsxy3_gt3(void *r0)
{
    PORT_TODO();
}

void gte_strgb(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_strgb3(void *r0, void *r1, void *r2)
{
    PORT_TODO();
    memset(r0, 0, 4);
    memset(r1, 0, 4);
    memset(r2, 0, 4);
}

void gte_strgb3_g3(void *r0)
{
    PORT_TODO();
}

void gte_strgb3_gt3(void *r0)
{
    PORT_TODO();
}

void gte_stotz(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stopz(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stsz1(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stlzc(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stflg(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stlvnl0(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 4);
}

void gte_stlvnl(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 12);
}

void gte_stlvl(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 12);
}

void gte_stsv(void *r0)
{
    PORT_TODO();
    memset(r0, 0, 6);
}

void gte_stclmv(void *r0)
{
    PORT_TODO();
    ((s16 *)r0)[0] = ((s16 *)r0)[3] = ((s16 *)r0)[6] = 0;
}

/* libgte */

void InitGeom(void)
{
    PORT_TODO();
}

s32 SquareRoot12(s32 a)
{
    PORT_TODO();
    return 0x1000; /* 1.0: the game divides by it */
}

MATRIX *MulRotMatrix0(MATRIX *m0, MATRIX *m1)
{
    PORT_TODO();
    memset(m1, 0, 18);
    return m1;
}

MATRIX *MulRotMatrix(MATRIX *m0)
{
    PORT_TODO();
    return m0;
}

VECTOR *ApplyRotMatrixLV(VECTOR *v0, VECTOR *v1)
{
    PORT_TODO();
    memset(v1, 0, 12);
    return v1;
}

s32 VectorNormalSS(SVECTOR *v0, SVECTOR *v1)
{
    PORT_TODO();
    memset(v1, 0, 6);
    return 0;
}
