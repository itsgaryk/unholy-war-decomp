/*
 * Checks of gte.c for the self-test: a few results that can be followed by hand, and one checksum over
 * many results from random numbers. The checksum was taken when each function agreed with the
 * original's machine code on a coprocessor of known quality, so a change to it is a mistake.
 */
#include <string.h>

#include "port.h"
#include "sdk.h"
#include "port_gte.h"

s32 TestGte(void);

/* The original's tables of roots, which the disc brings when the game runs */
extern s16 D_800CC550[]; /* 1 / root */
extern s16 D_800CC6DC[]; /* root */

#define TABLE_SIZE 192
#define ROUNDS 20000
#define RESULTS_SIZE 128
#define RANDOM_RESULT 0xC0C277E9

static u32 g_random;
static u32 g_sum;

static s32 GetRoot(s32 square)
{
    s32 root = 0;

    while ((root + 1) * (root + 1) <= square) {
        root++;
    }
    return root;
}

static void MakeTables(void)
{
    s32 i;

    for (i = 0; i < TABLE_SIZE; i++) {
        D_800CC550[i] = GetRoot((1 << 30) / (i + 64));
        D_800CC6DC[i] = GetRoot((i + 64) << 18);
    }
}

static s32 Random(void)
{
    g_random = g_random * 1664525 + 1013904223;
    return g_random >> 16;
}

/* Small and large ones, 0 and 1.0 */
static s32 RandomShort(void)
{
    s32 kind = Random() & 7;

    return kind == 0 ? 0 : kind == 1 ? 0x1000 : (s16)Random() >> (kind - 2);
}

static void AddResult(const void *data, u32 size)
{
    const u8 *byte = data;

    while (size--) {
        g_sum = (g_sum ^ *byte++) * 0x01000193;
    }
}

static void AddRegisters(void)
{
    /* In the game's memory, where gte_ReadRotMatrix fills all of the last word */
    s32 *results = (s32 *)(D_800CC6DC + TABLE_SIZE);

    memset(results, 0, RESULTS_SIZE);
    gte_stsxy3(&results[0], &results[1], &results[2]);
    gte_strgb3(&results[3], &results[4], &results[5]);
    gte_stotz(&results[6]);
    gte_stopz(&results[7]);
    gte_stsz1(&results[8]);
    gte_stlzc(&results[9]);
    gte_stflg(&results[10]);
    gte_stlvnl(&results[11]);
    gte_stlvl(&results[14]);
    gte_ReadRotMatrix(&results[17]);
    AddResult(results, RESULTS_SIZE);
}

static void TestRound(void)
{
    static void (*const commands[])(void) = {gte_rtps, gte_rtpt, gte_nclip, gte_avsz4, gte_nccs,
        gte_ncct, gte_op12, gte_gpf12, gte_gpl12, gte_rt, gte_rtv0, gte_rtir, gte_llir};
    s16 numbers[36];
    MATRIX product;
    VECTOR from;
    VECTOR to;
    SVECTOR normal;
    s32 square;
    s32 i;

    for (i = 0; i < 36; i++) {
        numbers[i] = RandomShort();
    }
    gte_SetRotMatrix(&numbers[0]);
    gte_SetLightMatrix(&numbers[10]);
    gte_SetColorMatrix(&numbers[20]);
    gte_ldv3(&numbers[4], &numbers[14], &numbers[24]);
    gte_ldrgb(&numbers[30]);
    gte_ldsv(&numbers[32]);
    gte_lddp(RandomShort());
    gte_ldtr(RandomShort() * 16, RandomShort() * 16, Random());
    gte_SetBackColor(Random() & 0xFF, Random() & 0xFF, Random() & 0xFF);
    gte_SetGeomOffset(160, 120);
    gte_SetGeomScreen(Random() & 0x3FF);
    gte_ldlzc(RandomShort() * RandomShort());
    for (i = 0; i < (s32)(sizeof(commands) / sizeof(commands[0])); i++) {
        commands[i]();
        AddRegisters();
    }

    from.vx = RandomShort() * 64;
    from.vy = RandomShort() * 64;
    from.vz = RandomShort() * 64;
    ApplyRotMatrixLV(&from, &to);
    AddResult(&to, 3 * sizeof(s32));
    MulRotMatrix0((MATRIX *)&numbers[10], &product);
    MulRotMatrix(&product);
    AddResult(product.m, sizeof(product.m));
    normal.vx = RandomShort() / 2;
    normal.vy = RandomShort() / 2;
    normal.vz = Random() % 0x4000 + 1; /* not all 0 */
    square = VectorNormalSS(&normal, &normal);
    AddResult(&normal, 3 * sizeof(s16));
    AddResult(&square, sizeof(square));
    square = SquareRoot12(square);
    AddResult(&square, sizeof(square));
    AddRegisters();
}

#define CHECK(condition)                                            \
    do {                                                            \
        if (!(condition)) {                                         \
            Port_Log("gte_test: line %d: " #condition, __LINE__);   \
            failures++;                                             \
        }                                                           \
    } while (0)

/* Returns the number of mistakes. */
s32 TestGte(void)
{
    static const s16 points[3][4] = {{0, 0, 0, 0}, {100, 0, 0, 0}, {0, 50, 0, 0}};
    static const s16 xAxis[3] = {0x1000, 0, 0};
    static const s16 yAxis[3] = {0, 0x1000, 0};
    static const s16 dark[3][3];
    static const u8 white[4] = {255, 255, 255, 0x20};
    SVECTOR normal = {300, 0, -400, 0};
    s16 screen[3][2];
    s32 sums[3];
    s32 value;
    s32 failures = 0;
    s32 i;

    MakeTables();
    InitGeom();

    /* Three points at twice the distance of the screen appear at half their size. */
    gte_ldrotidentity();
    gte_SetGeomOffset(160, 120);
    gte_SetGeomScreen(500);
    gte_ldtr(0, 0, 1000);
    gte_ldv3(points[0], points[1], points[2]);
    gte_rtpt();
    gte_stsxy3(screen[0], screen[1], screen[2]);
    CHECK(screen[0][0] == 160 && screen[0][1] == 120);
    CHECK(screen[1][0] == 210 && screen[1][1] == 120);
    CHECK(screen[2][0] == 160 && screen[2][1] == 145);
    gte_nclip();
    gte_stopz(&value);
    CHECK(value == 50 * 25);
    gte_stflg(&value);
    CHECK(value == 0);

    /* A point behind the viewer: errors for its depth and the division, and no fading */
    gte_ldtr(0, 0, -1000);
    gte_rtps();
    gte_stflg(&value);
    CHECK(value == (s32)0x80061000);

    /* The cross product of x and y is z. */
    gte_ldopv1(xAxis);
    gte_ldopv2SV(yAxis);
    gte_op12();
    gte_stlvnl(sums);
    CHECK(sums[0] == 0 && sums[1] == 0 && sums[2] == 0x1000);

    /* Without a lamp, a white point has the background's color, times 255 / 256. */
    gte_ldrgb(white);
    gte_SetLightMatrix(dark);
    gte_SetBackColor(16, 32, 64);
    gte_nccs();
    gte_strgb(&value);
    CHECK(value == 0x203F1F0F);

    CHECK(SquareRoot12(4 << 12) == 2 << 12);
    CHECK(VectorNormalSS(&normal, &normal) == 500 * 500);
    CHECK(normal.vx >= 2440 && normal.vx <= 2458 && normal.vy == 0);

    g_random = 1;
    g_sum = 0x811C9DC5;
    for (i = 0; i < ROUNDS; i++) {
        TestRound();
    }
    if (g_sum != RANDOM_RESULT) {
        Port_Log("gte_test: random numbers gave %08x", g_sum);
        failures++;
    }
    return failures;
}
