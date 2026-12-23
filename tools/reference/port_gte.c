/*
 * port/gte.c, with a way to set its registers. The tool builds this file in the place of that one.
 */
#include "../../port/gte.c"

u32 Coprocessor_Read(s32 index);

#define HALF(index, half) ((s16)(Coprocessor_Read(index) >> (half) * 16))

static void CopyMatrix(s16 matrix[3][3], s32 index)
{
    s32 i;

    for (i = 0; i < 9; i++) {
        matrix[i / 3][i % 3] = HALF(index + i / 2, i & 1);
    }
}

/* A check of a single call starts with the registers that the original's caller left. */
void Coprocessor_GiveToPort(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        g_gte.vertices[i][0] = HALF(i * 2, 0);
        g_gte.vertices[i][1] = HALF(i * 2, 1);
        g_gte.vertices[i][2] = HALF(i * 2 + 1, 0);
        g_gte.vector[i] = Coprocessor_Read(9 + i);
        g_gte.points[i][0] = HALF(12 + i, 0);
        g_gte.points[i][1] = HALF(12 + i, 1);
        g_gte.sums[i] = Coprocessor_Read(25 + i);
        g_gte.translation[i] = Coprocessor_Read(37 + i);
        g_gte.backColor[i] = Coprocessor_Read(45 + i);
        for (j = 0; j < 4; j++) {
            g_gte.colors[i][j] = Coprocessor_Read(20 + i) >> j * 8;
        }
    }
    for (i = 0; i < 4; i++) {
        g_gte.color[i] = Coprocessor_Read(6) >> i * 8;
        g_gte.depths[i] = Coprocessor_Read(16 + i);
    }
    g_gte.averageDepth = Coprocessor_Read(7);
    g_gte.factor = Coprocessor_Read(8);
    g_gte.result = Coprocessor_Read(24);
    g_gte.leadingBits = Coprocessor_Read(31);
    CopyMatrix(g_gte.rotation, 32);
    CopyMatrix(g_gte.light, 40);
    CopyMatrix(g_gte.lightColor, 48);
    g_gte.offset[0] = Coprocessor_Read(56);
    g_gte.offset[1] = Coprocessor_Read(57);
    g_gte.screenDistance = Coprocessor_Read(58);
    g_gte.fadeScale = Coprocessor_Read(59);
    g_gte.fadeOffset = Coprocessor_Read(60);
    g_gte.averageScale = Coprocessor_Read(62);
    g_gte.flags = Coprocessor_Read(63);
}

static u32 Pair(s32 low, s32 high)
{
    return (low & 0xFFFF) | (u32)high << 16;
}

static void ReadMatrix(s16 matrix[3][3], u32 *to)
{
    s32 i;

    for (i = 0; i < 9; i += 2) {
        to[i / 2] = i == 8 ? (u32)matrix[2][2] : Pair(matrix[i / 3][i % 3], matrix[(i + 1) / 3][(i + 1) % 3]);
    }
}

/* The other way. A register that gte.c doesn't keep is left alone. */
void Coprocessor_TakeFromPort(u32 *to)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        to[i * 2] = Pair(g_gte.vertices[i][0], g_gte.vertices[i][1]);
        to[i * 2 + 1] = g_gte.vertices[i][2];
        to[9 + i] = g_gte.vector[i];
        to[12 + i] = Pair(g_gte.points[i][0], g_gte.points[i][1]);
        to[25 + i] = g_gte.sums[i];
        to[37 + i] = g_gte.translation[i];
        to[45 + i] = g_gte.backColor[i];
        memcpy(&to[20 + i], g_gte.colors[i], 4);
    }
    for (i = 0; i < 4; i++) {
        to[16 + i] = g_gte.depths[i];
    }
    memcpy(&to[6], g_gte.color, 4);
    to[7] = g_gte.averageDepth;
    to[8] = g_gte.factor;
    to[24] = g_gte.result;
    to[31] = g_gte.leadingBits;
    ReadMatrix(g_gte.rotation, &to[32]);
    ReadMatrix(g_gte.light, &to[40]);
    ReadMatrix(g_gte.lightColor, &to[48]);
    to[56] = g_gte.offset[0];
    to[57] = g_gte.offset[1];
    to[58] = (s16)g_gte.screenDistance;
    to[59] = g_gte.fadeScale;
    to[60] = g_gte.fadeOffset;
    to[62] = g_gte.averageScale;
    to[63] = g_gte.flags;
}
