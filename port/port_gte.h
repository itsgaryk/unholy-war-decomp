#ifndef PORT_GTE_H
#define PORT_GTE_H

#include "types.h"

/*
 * The macros of include/gte.h for the geometry coprocessor (GTE), as functions. They have the same
 * names and effects, on the registers that gte.c keeps. Pointers go to the game's own data.
 * include/gte.h has the instructions each one stands for.
 */

/* Load */
void gte_ldv0(const void *r0);
void gte_ldv01(const void *r0, const void *r1);
void gte_ldv3(const void *r0, const void *r1, const void *r2);
void gte_ldrgb(const void *r0);
void gte_lddp(s32 r0);
void gte_ldsv(const void *r0);

/* One column of a rotation matrix */
void gte_ldclmv(const void *r0);
void gte_ldlzc(s32 r0);
void gte_ldopv1(const void *r0);
void gte_ldopv2SV(const void *r0);

/* Control registers */
void gte_SetRotMatrix(const void *r0);
void gte_SetLightMatrix(const void *r0);

/* Only the first row, and the first value of the second one. */
void gte_SetLightRow(const void *r0);
void gte_SetColorMatrix(const void *r0);
void gte_ldtr(s32 r0, s32 r1, s32 r2);
void gte_SetTransVector(const void *r0);
void gte_SetBackColor(s32 r0, s32 r1, s32 r2);
void gte_SetGeomOffset(s32 r0, s32 r1);
void gte_SetGeomScreen(s32 r0);
void gte_ReadRotMatrix(void *r0);
void gte_ldrotidentity(void);

/* Commands. gte.h also has some of them without the pauses before them (_b). */
#define gte_nop() ((void)0)
void gte_rtps(void);
void gte_rtpt(void);
void gte_nclip(void);
void gte_avsz4(void);
#define gte_avsz4_b() gte_avsz4()
void gte_nccs(void);
void gte_ncct(void);
void gte_op12(void);
void gte_gpf12(void);
void gte_gpl12(void);
#define gte_gpf12_b() gte_gpf12()
#define gte_gpl12_b() gte_gpl12()

/* MVMVA: rotate and translate V0 */
void gte_rt(void);

/* MVMVA: rotate V0 */
void gte_rtv0(void);
#define gte_rtv0_b() gte_rtv0()

/* MVMVA: rotate IR */
void gte_rtir(void);

/* MVMVA: light matrix times IR */
void gte_llir(void);
#define gte_llir_b() gte_llir()

/* Store */
void gte_stsxy(void *r0);
void gte_stsxy01(void *r0, void *r1);
void gte_stsxy3(void *r0, void *r1, void *r2);
void gte_stsxy3_f3(void *r0);
void gte_stsxy3_ft3(void *r0);
void gte_stsxy3_gt3(void *r0);
void gte_strgb(void *r0);
void gte_strgb3(void *r0, void *r1, void *r2);
void gte_strgb3_g3(void *r0);
void gte_strgb3_gt3(void *r0);
void gte_stotz(void *r0);
void gte_stopz(void *r0);
void gte_stsz1(void *r0);
void gte_stlzc(void *r0);
void gte_stflg(void *r0);

void gte_stlvnl0(void *r0);
void gte_stlvnl(void *r0);
void gte_stlvl(void *r0);
void gte_stsv(void *r0);
void gte_stclmv(void *r0);

#endif
