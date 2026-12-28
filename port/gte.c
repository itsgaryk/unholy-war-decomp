/*
 * The geometry coprocessor (GTE) and libgte.
 *
 * The results steer the game, so they are exact: whole numbers with the original's rounding, limits
 * and FLAG bits, no floating point. It only knows the commands that the game uses, in the form it uses
 * them in. gte_test.c checks them.
 */
#include <string.h>

#include "port.h"
#include "in_between.h"
#include "sdk.h"
#include "port_gte.h"

/* The coprocessor's registers, with Sony's names behind them. */
typedef struct {
    s16 vertices[3][3];   /* V0 to V2 */
    u8 color[4];          /* RGB; the last byte goes along to each result */
    u16 averageDepth;     /* OTZ */
    s16 factor;           /* IR0 */
    s16 vector[3];        /* IR1 to IR3 */
    s16 points[3][2];     /* SXY0 to SXY2 */
    u16 depths[4];        /* SZ0 to SZ3 */
    u8 colors[3][4];      /* RGB0 to RGB2 */
    s32 result;           /* MAC0 */
    s32 sums[3];          /* MAC1 to MAC3 */
    s32 leadingBits;      /* LZCR */

    s16 rotation[3][3];
    s32 translation[3];   /* TR */
    s16 light[3][3];
    s32 backColor[3];     /* BK */
    s16 lightColor[3][3];
    s32 offset[2];        /* OFX, OFY: 16 bits behind the point */
    u16 screenDistance;   /* H */
    s16 fadeScale;        /* DQA */
    s32 fadeOffset;       /* DQB */
    s16 averageScale;     /* ZSF4 */
    u32 flags;            /* FLAG */
} Gte;

static Gte g_gte;

/* Only for in_between.c: where vertices were loaded from, and what the three points come from */
static const void *g_vertexFrom[3];
static PointSource g_sources[3];

/* FLAG. Bits for each axis or color start with x or red, the highest. */
#define FLAG_ERROR 0x80000000 /* one of ERRORS */
#define FLAG_SUM_HIGH(axis) (0x40000000 >> (axis))
#define FLAG_SUM_LOW(axis) (0x08000000 >> (axis))
#define FLAG_VECTOR(axis) (0x01000000 >> (axis))
#define FLAG_COLOR(axis) (0x00200000 >> (axis))
#define FLAG_DEPTH 0x00040000
#define FLAG_DIVISION 0x00020000
#define FLAG_RESULT_HIGH 0x00010000
#define FLAG_RESULT_LOW 0x00008000
#define FLAG_POINT(axis) (0x00004000 >> (axis))
#define FLAG_FACTOR 0x00001000
#define ERRORS 0x7F87E000

static s32 Limit(s32 value, s32 low, s32 high, u32 flag)
{
    if (value < low) {
        g_gte.flags |= flag;
        return low;
    }
    if (value > high) {
        g_gte.flags |= flag;
        return high;
    }
    return value;
}

/* The adder for MAC1 to MAC3 has 44 bits. */
static s64 LimitSum(s32 axis, s64 sum)
{
    if (sum >= 1LL << 43) {
        g_gte.flags |= FLAG_SUM_HIGH(axis);
    } else if (sum < -(1LL << 43)) {
        g_gte.flags |= FLAG_SUM_LOW(axis);
    }
    return (s64)((u64)sum << 20) >> 20;
}

static void SetResult(s64 value)
{
    if (value > 0x7FFFFFFF) {
        g_gte.flags |= FLAG_RESULT_HIGH;
    } else if (value < -0x80000000LL) {
        g_gte.flags |= FLAG_RESULT_LOW;
    }
    g_gte.result = value;
}

/* low: -0x8000, or 0 for the commands that cut off negative numbers */
static void SetVector(s32 axis, s64 sum, s32 shift, s32 low)
{
    g_gte.sums[axis] = sum >> shift;
    g_gte.vector[axis] = Limit(g_gte.sums[axis], low, 0x7FFF, FLAG_VECTOR(axis));
}

static s64 MultiplyRow(s32 axis, const s16 *row, const s16 *vector, s32 start)
{
    s64 sum = (s64)start << 12;
    s32 i;

    for (i = 0; i < 3; i++) {
        sum = LimitSum(axis, sum + row[i] * vector[i]);
    }
    return sum;
}

/* start: added to the product, or NULL */
static void Multiply(s16 matrix[3][3], const s16 *from, const s32 *start, s32 shift, s32 low)
{
    s16 vector[3];
    s32 axis;

    memcpy(vector, from, sizeof(vector)); /* it can be the one that gets the result */
    for (axis = 0; axis < 3; axis++) {
        SetVector(axis, MultiplyRow(axis, matrix[axis], vector, start != NULL ? start[axis] : 0),
                  shift, low);
    }
}

static void BeginCommand(void)
{
    g_gte.flags = 0;
}

static void EndCommand(void)
{
    if (g_gte.flags & ERRORS) {
        g_gte.flags |= FLAG_ERROR;
    }
}

/*
 * screenDistance / depth, with 16 bits behind the point. The coprocessor looks up a guess of
 * 1 / depth and improves it once (Newton's method), so the last bits differ from a true division.
 */
static s32 DivideByDepth(s32 depth)
{
    s32 shift;
    s32 guess;
    s32 inverse;
    s64 quotient;

    if (g_gte.screenDistance >= depth * 2) {
        g_gte.flags |= FLAG_DIVISION;
        return 0x1FFFF;
    }
    shift = __builtin_clz(depth) - 16;
    depth <<= shift; /* 0x8000 to 0xFFFF */
    guess = (0x40000 / (((depth - 0x7FC0) >> 7) + 0x100) + 1) / 2;
    if (guess < 0x101) {
        guess = 0x101;
    }
    inverse = (0x2000080 - depth * guess) >> 8;
    inverse = (0x80 + inverse * guess) >> 8;
    quotient = (((s64)g_gte.screenDistance << shift) * inverse + 0x8000) >> 16;
    return quotient < 0x1FFFF ? quotient : 0x1FFFF;
}

/* Rotates, moves and projects one point. */
static void Project(const s16 *vertex, s32 isLast)
{
    s64 fade;
    s64 position;
    s32 quotient;
    s32 i;

    Multiply(g_gte.rotation, vertex, g_gte.translation, 12, -0x8000);
    memmove(g_gte.depths, g_gte.depths + 1, 3 * sizeof(g_gte.depths[0]));
    g_gte.depths[3] = Limit(g_gte.sums[2], 0, 0xFFFF, FLAG_DEPTH);
    quotient = DivideByDepth(g_gte.depths[3]);
    memmove(g_gte.points, g_gte.points + 1, 2 * sizeof(g_gte.points[0]));
    for (i = 0; i < 2; i++) {
        position = (s64)quotient * g_gte.vector[i] + g_gte.offset[i];
        SetResult(position);
        g_gte.points[2][i] = Limit(position >> 16, -0x400, 0x3FF, FLAG_POINT(i));
    }
    if (g_inBetween) {
        s32 number = (vertex - g_gte.vertices[0]) / 3;

        g_sources[0] = g_sources[1];
        g_sources[1] = g_sources[2];
        g_sources[2].matrix = InBetween_GetMatrix(g_gte.rotation[0], g_gte.translation,
                                                  g_gte.screenDistance, g_gte.offset);
        memcpy(g_sources[2].vertex, vertex, sizeof(g_sources[2].vertex));
        g_sources[2].from = g_vertexFrom[number];
    }
    if (isLast) {
        fade = (s64)quotient * g_gte.fadeScale + g_gte.fadeOffset;
        SetResult(fade);
        g_gte.factor = Limit(fade >> 12, 0, 0x1000, FLAG_FACTOR);
    }
}

/* Adds MAC1 to MAC3 to the colors, of which it keeps the last three. */
static void AddColor(void)
{
    s32 i;

    memmove(g_gte.colors, g_gte.colors + 1, 2 * sizeof(g_gte.colors[0]));
    for (i = 0; i < 3; i++) {
        g_gte.colors[2][i] = Limit(g_gte.sums[i] >> 4, 0, 0xFF, FLAG_COLOR(i));
    }
    g_gte.colors[2][3] = g_gte.color[3];
}

/* The color of a point: the lights that its normal faces, the background light, its own color */
static void Light(const s16 *normal)
{
    s32 i;

    Multiply(g_gte.light, normal, NULL, 12, 0);
    Multiply(g_gte.lightColor, g_gte.vector, g_gte.backColor, 12, 0);
    for (i = 0; i < 3; i++) {
        SetVector(i, (s64)(g_gte.color[i] * g_gte.vector[i]) << 4, 12, 0);
    }
    AddColor();
}

/* GPF and GPL: IR times IR0. add: added to what the last command left in MAC1 to MAC3 */
static void Scale(s32 add, s32 shift)
{
    s64 start;
    s32 i;

    BeginCommand();
    for (i = 0; i < 3; i++) {
        start = add ? (s64)g_gte.sums[i] << shift : 0;
        SetVector(i, LimitSum(i, start + g_gte.factor * g_gte.vector[i]), shift, -0x8000);
    }
    AddColor();
    EndCommand();
}

/* MVMVA */
static void Rotate(s16 matrix[3][3], const s16 *from, const s32 *start, s32 shift)
{
    BeginCommand();
    Multiply(matrix, from, start, shift, -0x8000);
    EndCommand();
}

/* Load */

void gte_ldv0(const void *r0)
{
    memcpy(g_gte.vertices[0], r0, sizeof(g_gte.vertices[0]));
    g_vertexFrom[0] = r0;
}

void gte_ldv01(const void *r0, const void *r1)
{
    gte_ldv0(r0);
    memcpy(g_gte.vertices[1], r1, sizeof(g_gte.vertices[1]));
    g_vertexFrom[1] = r1;
}

void gte_ldv3(const void *r0, const void *r1, const void *r2)
{
    gte_ldv01(r0, r1);
    memcpy(g_gte.vertices[2], r2, sizeof(g_gte.vertices[2]));
    g_vertexFrom[2] = r2;
}

void gte_ldrgb(const void *r0)
{
    memcpy(g_gte.color, r0, sizeof(g_gte.color));
}

void gte_lddp(s32 r0)
{
    g_gte.factor = r0;
}

void gte_ldsv(const void *r0)
{
    memcpy(g_gte.vector, r0, sizeof(g_gte.vector));
}

void gte_ldclmv(const void *r0)
{
    const s16 *column = r0;

    g_gte.vector[0] = column[0];
    g_gte.vector[1] = column[3];
    g_gte.vector[2] = column[6];
}

void gte_ldlzc(s32 r0)
{
    u32 bits = r0 < 0 ? ~r0 : r0;

    g_gte.leadingBits = bits != 0 ? __builtin_clz(bits) : 32;
}

void gte_ldopv1(const void *r0)
{
    const s16 *vector = r0;

    /* As 32-bit numbers, so their signs go into the places next to them. */
    g_gte.rotation[0][0] = vector[0];
    g_gte.rotation[0][1] = vector[0] >> 15;
    g_gte.rotation[1][1] = vector[1];
    g_gte.rotation[1][2] = vector[1] >> 15;
    g_gte.rotation[2][2] = vector[2];
}

void gte_ldopv2SV(const void *r0)
{
    gte_ldsv(r0);
}

/* Control registers */

void gte_SetRotMatrix(const void *r0)
{
    memcpy(g_gte.rotation, r0, sizeof(g_gte.rotation));
}

void gte_SetLightMatrix(const void *r0)
{
    memcpy(g_gte.light, r0, sizeof(g_gte.light));
}

void gte_SetLightRow(const void *r0)
{
    memcpy(g_gte.light, r0, 4 * sizeof(s16));
}

void gte_SetColorMatrix(const void *r0)
{
    memcpy(g_gte.lightColor, r0, sizeof(g_gte.lightColor));
}

void gte_ldtr(s32 r0, s32 r1, s32 r2)
{
    g_gte.translation[0] = r0;
    g_gte.translation[1] = r1;
    g_gte.translation[2] = r2;
}

void gte_SetTransVector(const void *r0)
{
    memcpy(g_gte.translation, r0, sizeof(g_gte.translation));
}

void gte_SetBackColor(s32 r0, s32 r1, s32 r2)
{
    g_gte.backColor[0] = r0 << 4;
    g_gte.backColor[1] = r1 << 4;
    g_gte.backColor[2] = r2 << 4;
}

void gte_SetGeomOffset(s32 r0, s32 r1)
{
    g_gte.offset[0] = r0 << 16;
    g_gte.offset[1] = r1 << 16;
}

void gte_SetGeomScreen(s32 r0)
{
    g_gte.screenDistance = r0;
}

void gte_ReadRotMatrix(void *r0)
{
    s32 last = g_gte.rotation[2][2]; /* fills 32 bits */

    memcpy(r0, g_gte.rotation, 16);
    /* A RotMatrix has only 18 bytes. In the port's own stack, another variable can follow it at once. */
    memcpy((u8 *)r0 + 16, &last, Memory_IsGame(r0) ? 4 : 2);
}

void gte_ldrotidentity(void)
{
    static const s16 identity[3][3] = {{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}};

    gte_SetRotMatrix(identity);
}

/* Commands */

void gte_rtps(void)
{
    BeginCommand();
    Project(g_gte.vertices[0], 1);
    EndCommand();
}

void gte_rtpt(void)
{
    BeginCommand();
    Project(g_gte.vertices[0], 0);
    Project(g_gte.vertices[1], 0);
    Project(g_gte.vertices[2], 1);
    EndCommand();
}

void gte_nclip(void)
{
    s16(*p)[2] = g_gte.points;

    BeginCommand();
    SetResult((s64)p[0][0] * (p[1][1] - p[2][1]) + (s64)p[1][0] * (p[2][1] - p[0][1]) +
              (s64)p[2][0] * (p[0][1] - p[1][1]));
    EndCommand();
}

void gte_avsz4(void)
{
    s32 sum = g_gte.depths[0] + g_gte.depths[1] + g_gte.depths[2] + g_gte.depths[3];
    s64 average = (s64)g_gte.averageScale * sum;

    BeginCommand();
    SetResult(average);
    g_gte.averageDepth = Limit(average >> 12, 0, 0xFFFF, FLAG_DEPTH);
    EndCommand();
}

void gte_nccs(void)
{
    BeginCommand();
    Light(g_gte.vertices[0]);
    EndCommand();
}

void gte_ncct(void)
{
    BeginCommand();
    Light(g_gte.vertices[0]);
    Light(g_gte.vertices[1]);
    Light(g_gte.vertices[2]);
    EndCommand();
}

/* The cross product of the vector from gte_ldopv1 and IR */
void gte_op12(void)
{
    s32 a[3] = {g_gte.rotation[0][0], g_gte.rotation[1][1], g_gte.rotation[2][2]};
    s32 b[3] = {g_gte.vector[0], g_gte.vector[1], g_gte.vector[2]};

    BeginCommand();
    SetVector(0, (s64)a[1] * b[2] - (s64)a[2] * b[1], 12, -0x8000);
    SetVector(1, (s64)a[2] * b[0] - (s64)a[0] * b[2], 12, -0x8000);
    SetVector(2, (s64)a[0] * b[1] - (s64)a[1] * b[0], 12, -0x8000);
    EndCommand();
}

void gte_gpf12(void)
{
    Scale(0, 12);
}

void gte_gpl12(void)
{
    Scale(1, 12);
}

void gte_rt(void)
{
    Rotate(g_gte.rotation, g_gte.vertices[0], g_gte.translation, 12);
}

void gte_rtv0(void)
{
    Rotate(g_gte.rotation, g_gte.vertices[0], NULL, 12);
}

void gte_rtir(void)
{
    Rotate(g_gte.rotation, g_gte.vector, NULL, 12);
}

void gte_llir(void)
{
    Rotate(g_gte.light, g_gte.vector, NULL, 12);
}

/* Store */

static void StorePoint(void *to, s32 number)
{
    memcpy(to, g_gte.points[number], 4);
    if (g_inBetween) {
        InBetween_StorePoint(to, &g_sources[number]);
    }
}

void gte_stsxy(void *r0)
{
    StorePoint(r0, 2);
}

void gte_stsxy01(void *r0, void *r1)
{
    StorePoint(r0, 0);
    StorePoint(r1, 1);
}

void gte_stsxy3(void *r0, void *r1, void *r2)
{
    StorePoint(r0, 0);
    StorePoint(r1, 1);
    StorePoint(r2, 2);
}

void gte_stsxy3_f3(void *r0)
{
    gte_stsxy3((u8 *)r0 + 8, (u8 *)r0 + 12, (u8 *)r0 + 16);
}

void gte_stsxy3_ft3(void *r0)
{
    gte_stsxy3((u8 *)r0 + 8, (u8 *)r0 + 16, (u8 *)r0 + 24);
}

void gte_stsxy3_gt3(void *r0)
{
    gte_stsxy3((u8 *)r0 + 8, (u8 *)r0 + 20, (u8 *)r0 + 32);
}

void gte_strgb(void *r0)
{
    memcpy(r0, g_gte.colors[2], 4);
}

void gte_strgb3(void *r0, void *r1, void *r2)
{
    memcpy(r0, g_gte.colors[0], 4);
    memcpy(r1, g_gte.colors[1], 4);
    memcpy(r2, g_gte.colors[2], 4);
}

void gte_strgb3_g3(void *r0)
{
    gte_strgb3((u8 *)r0 + 4, (u8 *)r0 + 12, (u8 *)r0 + 20);
}

void gte_strgb3_gt3(void *r0)
{
    gte_strgb3((u8 *)r0 + 4, (u8 *)r0 + 16, (u8 *)r0 + 28);
}

void gte_stotz(void *r0)
{
    *(s32 *)r0 = g_gte.averageDepth;
}

void gte_stopz(void *r0)
{
    *(s32 *)r0 = g_gte.result;
}

void gte_stsz1(void *r0)
{
    *(s32 *)r0 = g_gte.depths[1];
}

void gte_stlzc(void *r0)
{
    *(s32 *)r0 = g_gte.leadingBits;
}

void gte_stflg(void *r0)
{
    *(s32 *)r0 = g_gte.flags;
}

void gte_stlvnl0(void *r0)
{
    *(s32 *)r0 = g_gte.sums[0];
}

void gte_stlvnl(void *r0)
{
    memcpy(r0, g_gte.sums, sizeof(g_gte.sums));
}

void gte_stlvl(void *r0)
{
    s32 *to = r0;

    to[0] = g_gte.vector[0];
    to[1] = g_gte.vector[1];
    to[2] = g_gte.vector[2];
}

void gte_stsv(void *r0)
{
    memcpy(r0, g_gte.vector, sizeof(g_gte.vector));
}

void gte_stclmv(void *r0)
{
    s16 *column = r0;

    column[0] = g_gte.vector[0];
    column[3] = g_gte.vector[1];
    column[6] = g_gte.vector[2];
}

/*
 * libgte, from its machine code. The functions leave the same values in the coprocessor as the
 * original's.
 */

/* Tables in the game's memory, for numbers from 1.0 to 4.0 in steps of 1 / 64, with 12 bits behind
 * the point */
extern s16 D_800CC550[]; /* 1 / root */
extern s16 D_800CC6DC[]; /* root */

/*
 * The place of a number in the tables, from the 8 highest bits that it uses. bits: how many it doesn't
 * use, rounded down to an even number. The original looks before the table for 0 and for negative
 * numbers, and so does this; the game doesn't use such a result.
 */
static s32 GetRootIndex(s32 value, s32 bits)
{
    return (bits >= 24 ? value << (bits - 24) : value >> (24 - bits)) - 0x40;
}

void InitGeom(void)
{
    g_gte.averageScale = 0x100;
    g_gte.screenDistance = 1000;
    g_gte.fadeScale = -0x1062;
    g_gte.fadeOffset = 0x1400000;
    gte_SetGeomOffset(0, 0);
}

/* The root of a number with 12 bits behind the point */
s32 SquareRoot12(s32 a)
{
    s32 bits;
    s32 shift;
    s32 root;

    gte_ldlzc(a);
    if (g_gte.leadingBits == 32) {
        return 0;
    }
    bits = g_gte.leadingBits & ~1;
    shift = (19 - bits) >> 1;
    root = D_800CC6DC[GetRootIndex(a, bits)];
    return shift >= 0 ? root << shift : (u32)root >> -shift;
}

/* m1 = the matrix in the coprocessor * m0 */
MATRIX *MulRotMatrix0(MATRIX *m0, MATRIX *m1)
{
    s16 result[3][3];
    s32 last;
    s32 i;

    for (i = 0; i < 3; i++) {
        g_gte.vertices[0][0] = m0->m[0][i];
        g_gte.vertices[0][1] = m0->m[1][i];
        g_gte.vertices[0][2] = m0->m[2][i];
        gte_rtv0();
        gte_stclmv(&result[0][i]);
    }
    last = result[2][2]; /* fills 32 bits */
    memcpy(m1, result, 16);
    memcpy((u8 *)m1 + 16, &last, 4);
    return m1;
}

MATRIX *MulRotMatrix(MATRIX *m0)
{
    return MulRotMatrix0(m0, m0);
}

/* Rotates a vector of 32-bit numbers, in two parts: the coprocessor takes only 16 bits. */
VECTOR *ApplyRotMatrixLV(VECTOR *v0, VECTOR *v1)
{
    s32 from[3] = {v0->vx, v0->vy, v0->vz};
    s32 high[3];
    s32 i;

    for (i = 0; i < 3; i++) {
        g_gte.vector[i] = from[i] / 0x8000;
    }
    Rotate(g_gte.rotation, g_gte.vector, NULL, 0);
    gte_stlvnl(high);
    for (i = 0; i < 3; i++) {
        g_gte.vector[i] = from[i] % 0x8000;
    }
    gte_rtir();
    v1->vx = g_gte.sums[0] + high[0] * 8;
    v1->vy = g_gte.sums[1] + high[1] * 8;
    v1->vz = g_gte.sums[2] + high[2] * 8;
    return v1;
}

/* Makes the vector's length 1.0 (0x1000). Returns the square of the length it had. */
s32 VectorNormalSS(SVECTOR *v0, SVECTOR *v1)
{
    s32 square = v0->vx * v0->vx + v0->vy * v0->vy + v0->vz * v0->vz;
    s32 bits;
    s32 shift;

    gte_ldlzc(square);
    bits = g_gte.leadingBits & ~1;
    shift = ((31 - bits) >> 1) & 31;
    gte_lddp(D_800CC550[GetRootIndex(square, bits)]);
    gte_ldsv(v0);
    Scale(0, 0);
    v1->vx = g_gte.sums[0] >> shift;
    v1->vy = g_gte.sums[1] >> shift;
    v1->vz = g_gte.sums[2] >> shift;
    return square;
}
