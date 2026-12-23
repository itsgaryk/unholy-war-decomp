#ifndef GTE_H
#define GTE_H

/*
 * Macros for the geometry coprocessor (GTE), with the names and the effect of the ones in Sony's
 * PSY-Q library. The game's code has $t4-$t6 ($12-$14) as their scratch registers. This is the
 * only place for inline assembly. Add a macro here when a function needs a missing one.
 */

#ifdef PORT
#include "port_gte.h" /* the same macros as C functions, in port/ */
#else
/* Load */
#define gte_ldv0(r0) \
    __asm__ volatile( \
        "lwc2 $0, 0(%0)\n" \
        "lwc2 $1, 4(%0)\n" \
        : \
        : "r"(r0))

#define gte_ldv01(r0, r1) \
    __asm__ volatile( \
        "lwc2 $0, 0(%0)\n" \
        "lwc2 $1, 4(%0)\n" \
        "lwc2 $2, 0(%1)\n" \
        "lwc2 $3, 4(%1)\n" \
        : \
        : "r"(r0), "r"(r1))

#define gte_ldv3(r0, r1, r2) \
    __asm__ volatile( \
        "lwc2 $0, 0(%0)\n" \
        "lwc2 $1, 4(%0)\n" \
        "lwc2 $2, 0(%1)\n" \
        "lwc2 $3, 4(%1)\n" \
        "lwc2 $4, 0(%2)\n" \
        "lwc2 $5, 4(%2)\n" \
        : \
        : "r"(r0), "r"(r1), "r"(r2))

#define gte_ldrgb(r0) \
    __asm__ volatile( \
        "lwc2 $6, 0(%0)\n" \
        : \
        : "r"(r0))

#define gte_lddp(r0) \
    __asm__ volatile( \
        "mtc2 %0, $8\n" \
        : \
        : "r"(r0))

#define gte_ldsv(r0) \
    __asm__ volatile( \
        "lhu $12, 0(%0)\n" \
        "lhu $13, 2(%0)\n" \
        "lhu $14, 4(%0)\n" \
        "mtc2 $12, $9\n" \
        "mtc2 $13, $10\n" \
        "mtc2 $14, $11\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

/* One column of a rotation matrix */
#define gte_ldclmv(r0) \
    __asm__ volatile( \
        "lhu $12, 0(%0)\n" \
        "lhu $13, 6(%0)\n" \
        "lhu $14, 12(%0)\n" \
        "mtc2 $12, $9\n" \
        "mtc2 $13, $10\n" \
        "mtc2 $14, $11\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

#define gte_ldlzc(r0) \
    __asm__ volatile( \
        "mtc2 %0, $30\n" \
        : \
        : "r"(r0))

#define gte_ldopv1(r0) \
    __asm__ volatile( \
        "lh $12, 0(%0)\n" \
        "lh $13, 2(%0)\n" \
        "ctc2 $12, $0\n" \
        "lh $14, 4(%0)\n" \
        "ctc2 $13, $2\n" \
        "ctc2 $14, $4\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

#define gte_ldopv2SV(r0) \
    __asm__ volatile( \
        "lh $12, 0(%0)\n" \
        "lh $13, 2(%0)\n" \
        "lh $14, 4(%0)\n" \
        "mtc2 $12, $9\n" \
        "mtc2 $13, $10\n" \
        "mtc2 $14, $11\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

/* Control registers */
#define gte_SetRotMatrix(r0) \
    __asm__ volatile( \
        "lw $12, 0(%0)\n" \
        "lw $13, 4(%0)\n" \
        "ctc2 $12, $0\n" \
        "ctc2 $13, $1\n" \
        "lw $12, 8(%0)\n" \
        "lw $13, 12(%0)\n" \
        "lw $14, 16(%0)\n" \
        "ctc2 $12, $2\n" \
        "ctc2 $13, $3\n" \
        "ctc2 $14, $4\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

#define gte_SetLightMatrix(r0) \
    __asm__ volatile( \
        "lw $12, 0(%0)\n" \
        "lw $13, 4(%0)\n" \
        "ctc2 $12, $8\n" \
        "ctc2 $13, $9\n" \
        "lw $12, 8(%0)\n" \
        "lw $13, 12(%0)\n" \
        "lw $14, 16(%0)\n" \
        "ctc2 $12, $10\n" \
        "ctc2 $13, $11\n" \
        "ctc2 $14, $12\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

/* Only the first row, and the first value of the second one. */
#define gte_SetLightRow(r0) \
    __asm__ volatile( \
        "lw $12, 0(%0)\n" \
        "lw $13, 4(%0)\n" \
        "ctc2 $12, $8\n" \
        "ctc2 $13, $9\n" \
        : \
        : "r"(r0) \
        : "$12", "$13")

#define gte_SetColorMatrix(r0) \
    __asm__ volatile( \
        "lw $12, 0(%0)\n" \
        "lw $13, 4(%0)\n" \
        "ctc2 $12, $16\n" \
        "ctc2 $13, $17\n" \
        "lw $12, 8(%0)\n" \
        "lw $13, 12(%0)\n" \
        "lw $14, 16(%0)\n" \
        "ctc2 $12, $18\n" \
        "ctc2 $13, $19\n" \
        "ctc2 $14, $20\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

#define gte_ldtr(r0, r1, r2) \
    __asm__ volatile( \
        "ctc2 %0, $5\n" \
        "ctc2 %1, $6\n" \
        "ctc2 %2, $7\n" \
        : \
        : "r"(r0), "r"(r1), "r"(r2))

#define gte_SetTransVector(r0) \
    __asm__ volatile( \
        "lw $12, 0(%0)\n" \
        "lw $13, 4(%0)\n" \
        "lw $14, 8(%0)\n" \
        "ctc2 $12, $5\n" \
        "ctc2 $13, $6\n" \
        "ctc2 $14, $7\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14")

#define gte_SetBackColor(r0, r1, r2) \
    __asm__ volatile( \
        "sll $12, %0, 4\n" \
        "sll $13, %1, 4\n" \
        "sll $14, %2, 4\n" \
        "ctc2 $12, $13\n" \
        "ctc2 $13, $14\n" \
        "ctc2 $14, $15\n" \
        : \
        : "r"(r0), "r"(r1), "r"(r2) \
        : "$12", "$13", "$14")

#define gte_SetGeomOffset(r0, r1) \
    __asm__ volatile( \
        "sll $12, %0, 16\n" \
        "sll $13, %1, 16\n" \
        "ctc2 $12, $24\n" \
        "ctc2 $13, $25\n" \
        : \
        : "r"(r0), "r"(r1) \
        : "$12", "$13")

#define gte_SetGeomScreen(r0) \
    __asm__ volatile( \
        "ctc2 %0, $26\n" \
        : \
        : "r"(r0))

#define gte_ReadRotMatrix(r0) \
    __asm__ volatile( \
        "cfc2 $12, $0\n" \
        "cfc2 $13, $1\n" \
        "sw $12, 0(%0)\n" \
        "sw $13, 4(%0)\n" \
        "cfc2 $12, $2\n" \
        "cfc2 $13, $3\n" \
        "cfc2 $14, $4\n" \
        "sw $12, 8(%0)\n" \
        "sw $13, 12(%0)\n" \
        "sw $14, 16(%0)\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14", "memory")

#define gte_ldrotidentity() \
    __asm__ volatile( \
        "ori $12, $0, 0x1000\n" \
        "ori $13, $0, 0\n" \
        "ctc2 $12, $0\n" \
        "ctc2 $13, $1\n" \
        "ori $14, $0, 0x1000\n" \
        "ctc2 $12, $2\n" \
        "ctc2 $13, $3\n" \
        "ctc2 $14, $4\n" \
        : \
        :  \
        : "$12", "$13", "$14")

/* Commands. The coprocessor needs two instructions between a load and a command. */
#define gte_nop() __asm__ volatile("nop")

#define gte_rtps() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x0180001\n")

#define gte_rtpt() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x0280030\n")

#define gte_nclip() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x1400006\n")

#define gte_avsz4() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x168002E\n")

/* The same, where other instructions already give the coprocessor its time. */
#define gte_avsz4_b() __asm__ volatile("cop2 0x168002E")

#define gte_nccs() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x108041B\n")

#define gte_ncct() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x118043F\n")

#define gte_op12() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x178000C\n")

#define gte_gpf12() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x198003D\n")

#define gte_gpl12() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x1A8003E\n")

#define gte_gpf12_b() __asm__ volatile("cop2 0x198003D")

#define gte_gpl12_b() __asm__ volatile("cop2 0x1A8003E")

/* MVMVA: rotate and translate V0 */
#define gte_rt() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x0480012\n")

/* MVMVA: rotate V0 */
#define gte_rtv0() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x0486012\n")

/* without the pauses: the instructions before it stand in for them */
#define gte_rtv0_b() __asm__ volatile("cop2 0x0486012")

/* MVMVA: rotate IR */
#define gte_rtir() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x049E012\n")

/* MVMVA: light matrix times IR */
/* gte_llir without the pause before it */
#define gte_llir_b() __asm__ volatile("cop2 0x04BE012")

#define gte_llir() \
    __asm__ volatile( \
        "nop\n" \
        "nop\n" \
        "cop2 0x04BE012\n")

/* Store */
#define gte_stsxy(r0) \
    __asm__ volatile( \
        "swc2 $14, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stsxy01(r0, r1) \
    __asm__ volatile( \
        "swc2 $12, 0(%0)\n" \
        "swc2 $13, 0(%1)\n" \
        : \
        : "r"(r0), "r"(r1) \
        : "memory")

#define gte_stsxy3(r0, r1, r2) \
    __asm__ volatile( \
        "swc2 $12, 0(%0)\n" \
        "swc2 $13, 0(%1)\n" \
        "swc2 $14, 0(%2)\n" \
        : \
        : "r"(r0), "r"(r1), "r"(r2) \
        : "memory")

#define gte_stsxy3_f3(r0) \
    __asm__ volatile( \
        "swc2 $12, 8(%0)\n" \
        "swc2 $13, 12(%0)\n" \
        "swc2 $14, 16(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stsxy3_ft3(r0) \
    __asm__ volatile( \
        "swc2 $12, 8(%0)\n" \
        "swc2 $13, 16(%0)\n" \
        "swc2 $14, 24(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stsxy3_gt3(r0) \
    __asm__ volatile( \
        "swc2 $12, 8(%0)\n" \
        "swc2 $13, 20(%0)\n" \
        "swc2 $14, 32(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_strgb(r0) \
    __asm__ volatile( \
        "swc2 $22, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_strgb3(r0, r1, r2) \
    __asm__ volatile( \
        "swc2 $20, 0(%0)\n" \
        "swc2 $21, 0(%1)\n" \
        "swc2 $22, 0(%2)\n" \
        : \
        : "r"(r0), "r"(r1), "r"(r2) \
        : "memory")

#define gte_strgb3_g3(r0) \
    __asm__ volatile( \
        "swc2 $20, 4(%0)\n" \
        "swc2 $21, 12(%0)\n" \
        "swc2 $22, 20(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_strgb3_gt3(r0) \
    __asm__ volatile( \
        "swc2 $20, 4(%0)\n" \
        "swc2 $21, 16(%0)\n" \
        "swc2 $22, 28(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stotz(r0) \
    __asm__ volatile( \
        "swc2 $7, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stopz(r0) \
    __asm__ volatile( \
        "swc2 $24, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stsz1(r0) \
    __asm__ volatile( \
        "swc2 $17, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stlzc(r0) \
    __asm__ volatile( \
        "swc2 $31, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stflg(r0) \
    __asm__ volatile( \
        "cfc2 $12, $31\n" \
        "nop\n" \
        "sw $12, 0(%0)\n" \
        : \
        : "r"(r0) \
        : "$12", "memory")

/* Without the "memory" that the others have: DrawPartShadow doesn't notice what it stores. */
#define gte_stlvnl0(r0) \
    __asm__ volatile( \
        "swc2 $25, 0(%0)\n" \
        : \
        : "r"(r0))

#define gte_stlvnl(r0) \
    __asm__ volatile( \
        "swc2 $25, 0(%0)\n" \
        "swc2 $26, 4(%0)\n" \
        "swc2 $27, 8(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stlvl(r0) \
    __asm__ volatile( \
        "swc2 $9, 0(%0)\n" \
        "swc2 $10, 4(%0)\n" \
        "swc2 $11, 8(%0)\n" \
        : \
        : "r"(r0) \
        : "memory")

#define gte_stsv(r0) \
    __asm__ volatile( \
        "mfc2 $12, $9\n" \
        "mfc2 $13, $10\n" \
        "mfc2 $14, $11\n" \
        "sh $12, 0(%0)\n" \
        "sh $13, 2(%0)\n" \
        "sh $14, 4(%0)\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14", "memory")

#define gte_stclmv(r0) \
    __asm__ volatile( \
        "mfc2 $12, $9\n" \
        "mfc2 $13, $10\n" \
        "mfc2 $14, $11\n" \
        "sh $12, 0(%0)\n" \
        "sh $13, 6(%0)\n" \
        "sh $14, 12(%0)\n" \
        : \
        : "r"(r0) \
        : "$12", "$13", "$14", "memory")

#endif /* PORT */

/* Matrix product, to = a * b. Leaves a in the coprocessor. The do-while is needed
 * to match MakeRotationYX. */
#define gte_MulMatrix0(a, b, to)                                              \
    do {                                                                      \
        gte_SetRotMatrix(a);                                                  \
        gte_ldclmv(b);                                                        \
        gte_rtir();                                                           \
        gte_stclmv(to);                                                       \
        gte_ldclmv((s16 *)(b) + 1);                                           \
        gte_rtir();                                                           \
        gte_stclmv((s16 *)(to) + 1);                                          \
        gte_ldclmv((s16 *)(b) + 2);                                           \
        gte_rtir();                                                           \
        gte_stclmv((s16 *)(to) + 2);                                          \
    } while (0)

/* The inverse of a rotation, which is the matrix with rows and columns exchanged. */
#define TRANSPOSE(from, to)                                                                    \
    {                                                                                          \
        s32 swap;                                                                              \
                                                                                               \
        if (from == to) {                                                                      \
            swap = (to)->m[0][1];                                                              \
            (to)->m[0][1] = (from)->m[1][0];                                                   \
            (to)->m[1][0] = swap;                                                              \
            swap = (to)->m[0][2];                                                              \
            (to)->m[0][2] = (from)->m[2][0];                                                   \
            (to)->m[2][0] = swap;                                                              \
            swap = (to)->m[1][2];                                                              \
            (to)->m[1][2] = (from)->m[2][1];                                                   \
            (to)->m[2][1] = swap;                                                              \
        } else {                                                                               \
            s32 a = (u16)(from)->m[0][0] | ((from)->m[1][0] << 16);                            \
            s32 b = (u16)(from)->m[2][0] | ((from)->m[0][1] << 16);                            \
            s32 c = (u16)(from)->m[1][1] | ((from)->m[2][1] << 16);                            \
            s32 d = (u16)(from)->m[0][2] | ((from)->m[1][2] << 16);                            \
            u16 e = (from)->m[2][2];                                                           \
                                                                                               \
            ((s32 *)(to))[0] = a;                                                              \
            ((s32 *)(to))[1] = b;                                                              \
            ((s32 *)(to))[2] = c;                                                              \
            ((s32 *)(to))[3] = d;                                                              \
            (to)->m[2][2] = e;                                                                 \
        }                                                                                      \
    }

#define TRANSPOSE_MATRIX(from, to)                                                             \
    do {                                                                                       \
        TRANSPOSE(from, to);                                                                   \
    } while (0)

/* Rotates a vector and puts back the matrix that was in use, which saved holds meanwhile. */
#define ROTATE_VECTOR(matrix, from, to, saved)                                                 \
    do {                                                                                       \
        do {                                                                                   \
            gte_ReadRotMatrix(saved);                                                          \
        } while (0);                                                                           \
        do {                                                                                   \
            gte_SetRotMatrix(matrix);                                                          \
        } while (0);                                                                           \
        ApplyRotMatrixLV((VECTOR *)(from), (VECTOR *)(to));                                    \
        gte_SetRotMatrix(saved);                                                               \
    } while (0)

#endif
