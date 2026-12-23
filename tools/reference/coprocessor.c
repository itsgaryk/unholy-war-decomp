/*
 * The geometry coprocessor for the interpreter, written from its published description (psx-spx) and not
 * from port/gte.c, so that the two check each other. It has the commands that the game uses.
 */
#include "reference.h"

/* Data registers */
enum {
    VXY0 = 0, RGBC = 6, OTZ = 7, IR0 = 8, IR1 = 9, SXY0 = 12, SXY2 = 14, SXYP = 15, SZ0 = 16, SZ3 = 19,
    RGB0 = 20, MAC0 = 24, MAC1 = 25, IRGB = 28, ORGB = 29, LZCS = 30, LZCR = 31
};
/* Control registers */
enum {
    MATRICES = 32, TRANSLATION = 37, BACK_COLOR = 45, OFX = 56, OFY = 57, H = 58, DQA = 59, DQB = 60, ZSF3 = 61,
    ZSF4 = 62, FLAG = 63
};

static u32 g_r[64];

#define S16(value) ((s32)(s16)(value))
#define FLAG_BIT(bit) (g_r[FLAG] |= 1u << (bit))

static s32 Clamp(s64 value, s32 low, s32 high, s32 bit)
{
    if (value < low || value > high) {
        FLAG_BIT(bit);
        return value < low ? low : high;
    }
    return value;
}

/* One addition for MAC1 to MAC3 (row 0 to 2), which have 44 bits. */
static s64 Add44(s32 row, s64 value)
{
    if (value > 0x7FFFFFFFFFFLL) {
        FLAG_BIT(30 - row);
    }
    if (value < -0x80000000000LL) {
        FLAG_BIT(27 - row);
    }
    value &= 0xFFFFFFFFFFFLL;
    return value & 0x80000000000LL ? value - 0x100000000000LL : value;
}

static void SetMac0(s64 value)
{
    if (value > 0x7FFFFFFFLL) {
        FLAG_BIT(16);
    }
    if (value < -0x80000000LL) {
        FLAG_BIT(15);
    }
    g_r[MAC0] = value;
}

static void SetMacAndIr(s32 row, s64 value, s32 shift, s32 noNegative)
{
    s32 mac = value >> shift;

    g_r[MAC1 + row] = mac;
    g_r[IR1 + row] = Clamp(mac, noNegative ? 0 : -0x8000, 0x7FFF, 24 - row);
}

/* matrix: 0 rotation, 1 light, 2 light color */
static s32 GetElement(s32 matrix, s32 row, s32 column)
{
    s32 index = row * 3 + column;

    return S16(g_r[MATRICES + matrix * 8 + index / 2] >> (index & 1) * 16);
}

/* vector: 0 to 2, or 3 for IR1 to IR3 */
static s32 GetCoordinate(s32 vector, s32 axis)
{
    if (vector == 3) {
        return S16(g_r[IR1 + axis]);
    }
    return S16(axis == 1 ? g_r[VXY0 + vector * 2] >> 16 : g_r[VXY0 + vector * 2 + axis / 2]);
}

static s64 MultiplyRow(s32 matrix, s32 row, const s32 *vector, s32 start)
{
    s64 sum = (s64)start * 0x1000;
    s32 i;

    for (i = 0; i < 3; i++) {
        sum = Add44(row, sum + GetElement(matrix, row, i) * vector[i]);
    }
    return sum;
}

/* start: the first of three registers to add, or -1 */
static void Multiply(s32 matrix, s32 vector, s32 start, s32 shift, s32 noNegative)
{
    s32 from[3];
    s32 i;

    for (i = 0; i < 3; i++) {
        from[i] = GetCoordinate(vector, i);
    }
    for (i = 0; i < 3; i++) {
        SetMacAndIr(i, MultiplyRow(matrix, i, from, start < 0 ? 0 : g_r[start + i]), shift, noNegative);
    }
}

/* H * 0x10000 / SZ3, rounded, as the hardware approximates it */
static u32 Divide(u32 h, u32 z)
{
    u32 shift;
    u32 near;
    u32 divisor;
    s32 table;
    u64 result;

    if (h >= z * 2) {
        FLAG_BIT(17);
        return 0x1FFFF;
    }
    shift = __builtin_clz(z) - 16;
    near = h << shift;
    divisor = z << shift;
    table = (0x40000 / (s32)(((divisor - 0x7FC0) >> 7) + 0x100) + 1) / 2 - 0x101;
    table = (table < 0 ? 0 : table) + 0x101;
    divisor = (0x2000080 - divisor * table) >> 8;
    divisor = (0x80 + divisor * table) >> 8;
    result = ((u64)near * divisor + 0x8000) >> 16;
    return result > 0x1FFFF ? 0x1FFFF : result;
}

static void PushDepth(s64 value)
{
    g_r[SZ0] = g_r[SZ0 + 1];
    g_r[SZ0 + 1] = g_r[SZ0 + 2];
    g_r[SZ0 + 2] = g_r[SZ3];
    g_r[SZ3] = Clamp(value, 0, 0xFFFF, 18);
}

static void Project(s32 vector, s32 shift, s32 noNegative, s32 isLast)
{
    s32 from[3];
    s64 mac[3];
    s32 scale;
    s32 x;
    s32 y;
    s32 i;

    for (i = 0; i < 3; i++) {
        from[i] = GetCoordinate(vector, i);
    }
    for (i = 0; i < 3; i++) {
        mac[i] = MultiplyRow(0, i, from, g_r[TRANSLATION + i]);
    }
    SetMacAndIr(0, mac[0], shift, noNegative);
    SetMacAndIr(1, mac[1], shift, noNegative);
    /* The flag of IR3 looks at the number after a shift by 12, whatever the command says. */
    g_r[MAC1 + 2] = mac[2] >> shift;
    i = g_r[MAC1 + 2];
    g_r[IR1 + 2] = i < (noNegative ? 0 : -0x8000) ? (noNegative ? 0 : -0x8000) : i > 0x7FFF ? 0x7FFF : i;
    Clamp((s32)(mac[2] >> 12), -0x8000, 0x7FFF, 22);
    PushDepth((s32)(mac[2] >> 12));

    scale = Divide(g_r[H] & 0xFFFF, g_r[SZ3]);
    SetMac0((s64)scale * S16(g_r[IR1]) + (s32)g_r[OFX]);
    x = Clamp(((s64)scale * S16(g_r[IR1]) + (s32)g_r[OFX]) >> 16, -0x400, 0x3FF, 14);
    SetMac0((s64)scale * S16(g_r[IR1 + 1]) + (s32)g_r[OFY]);
    y = Clamp(((s64)scale * S16(g_r[IR1 + 1]) + (s32)g_r[OFY]) >> 16, -0x400, 0x3FF, 13);
    g_r[SXY0] = g_r[SXY0 + 1];
    g_r[SXY0 + 1] = g_r[SXY2];
    g_r[SXY2] = (x & 0xFFFF) | (u32)y << 16;
    if (isLast) {
        s64 fade = (s64)scale * S16(g_r[DQA]) + (s32)g_r[DQB];

        SetMac0(fade);
        g_r[IR0] = Clamp(fade >> 12, 0, 0x1000, 12);
    }
}

static void PushColor(void)
{
    u32 color = g_r[RGBC] & 0xFF000000;
    s32 i;

    for (i = 0; i < 3; i++) {
        color |= Clamp((s32)g_r[MAC1 + i] >> 4, 0, 0xFF, 21 - i) << i * 8;
    }
    g_r[RGB0] = g_r[RGB0 + 1];
    g_r[RGB0 + 1] = g_r[RGB0 + 2];
    g_r[RGB0 + 2] = color;
}

/* NCCS and NCCT: the color of a corner with its normal in the light */
static void LightColor(s32 vector, s32 shift, s32 noNegative)
{
    s32 i;

    Multiply(1, vector, -1, shift, noNegative);
    Multiply(2, 3, BACK_COLOR, shift, noNegative);
    for (i = 0; i < 3; i++) {
        SetMacAndIr(i, (s64)((g_r[RGBC] >> i * 8 & 0xFF) * S16(g_r[IR1 + i])) << 4, shift, noNegative);
    }
    PushColor();
}

void Coprocessor_Run(u32 command)
{
    s32 shift = command & 0x80000 ? 12 : 0;
    s32 noNegative = command >> 10 & 1;
    s32 ir[3];
    s32 i;

    g_r[FLAG] = 0;
    for (i = 0; i < 3; i++) {
        ir[i] = S16(g_r[IR1 + i]);
    }
    switch (command & 0x3F) {
    case 0x01: /* RTPS */
        Project(0, shift, noNegative, 1);
        break;
    case 0x30: /* RTPT */
        Project(0, shift, noNegative, 0);
        Project(1, shift, noNegative, 0);
        Project(2, shift, noNegative, 1);
        break;
    case 0x06: { /* NCLIP */
        s64 x0 = S16(g_r[SXY0]), y0 = S16(g_r[SXY0] >> 16);
        s64 x1 = S16(g_r[SXY0 + 1]), y1 = S16(g_r[SXY0 + 1] >> 16);
        s64 x2 = S16(g_r[SXY2]), y2 = S16(g_r[SXY2] >> 16);

        SetMac0(x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1);
        break;
    }
    case 0x0C: /* OP */
        for (i = 0; i < 3; i++) {
            s32 j = (i + 1) % 3;
            s32 k = (i + 2) % 3;

            SetMacAndIr(i, (s64)ir[k] * GetElement(0, j, j) - (s64)ir[j] * GetElement(0, k, k), shift, noNegative);
        }
        break;
    case 0x12: { /* MVMVA */
        static const s32 starts[4] = {TRANSLATION, BACK_COLOR, -2, -1};
        s32 matrix = command >> 17 & 3;
        s32 start = starts[command >> 13 & 3];

        if (matrix == 3 || start == -2) {
            Reference_Fail("coprocessor: this form of MVMVA is missing: %07x", command);
        }
        Multiply(matrix, command >> 15 & 3, start, shift, noNegative);
        break;
    }
    case 0x1B: /* NCCS */
        LightColor(0, shift, noNegative);
        break;
    case 0x3F: /* NCCT */
        LightColor(0, shift, noNegative);
        LightColor(1, shift, noNegative);
        LightColor(2, shift, noNegative);
        break;
    case 0x28: /* SQR */
        for (i = 0; i < 3; i++) {
            SetMacAndIr(i, (s64)ir[i] * ir[i], shift, noNegative);
        }
        break;
    case 0x2D: /* AVSZ3 */
    case 0x2E: { /* AVSZ4 */
        s32 isFour = (command & 0x3F) == 0x2E;
        s64 sum = (s64)(g_r[SZ0 + 1] + g_r[SZ0 + 2] + g_r[SZ3] + (isFour ? g_r[SZ0] : 0)) *
                  S16(g_r[isFour ? ZSF4 : ZSF3]);

        SetMac0(sum);
        g_r[OTZ] = Clamp(sum >> 12, 0, 0xFFFF, 18);
        break;
    }
    case 0x3D: /* GPF */
    case 0x3E: /* GPL */
        for (i = 0; i < 3; i++) {
            s64 base = (command & 0x3F) == 0x3E ? (s64)(s32)g_r[MAC1 + i] << shift : 0;

            SetMacAndIr(i, Add44(i, base + ir[i] * S16(g_r[IR0])), shift, noNegative);
        }
        PushColor();
        break;
    default:
        Reference_Fail("coprocessor: command %07x is missing", command);
    }
    if (g_r[FLAG] & 0x7F87E000) {
        FLAG_BIT(31);
    }
}

u32 Coprocessor_Read(s32 index)
{
    switch (index) {
    case VXY0 + 1:
    case VXY0 + 3:
    case VXY0 + 5:
    case IR0:
    case IR1:
    case IR1 + 1:
    case IR1 + 2:
    case MATRICES + 4:
    case MATRICES + 12:
    case MATRICES + 20:
    case H: /* has no sign, but reads as if it had */
    case DQA:
    case ZSF3:
    case ZSF4:
        return S16(g_r[index]);
    case OTZ:
    case SZ0:
    case SZ0 + 1:
    case SZ0 + 2:
    case SZ3:
        return g_r[index] & 0xFFFF;
    case SXYP:
        return g_r[SXY2];
    case IRGB:
    case ORGB: {
        u32 color = 0;
        s32 i;

        for (i = 0; i < 3; i++) {
            s32 part = S16(g_r[IR1 + i]) >> 7;

            color |= (part < 0 ? 0 : part > 0x1F ? 0x1F : part) << i * 5;
        }
        return color;
    }
    default:
        return g_r[index];
    }
}

void Coprocessor_Write(s32 index, u32 value)
{
    s32 i;

    switch (index) {
    case SXYP:
        g_r[SXY0] = g_r[SXY0 + 1];
        g_r[SXY0 + 1] = g_r[SXY2];
        g_r[SXY2] = value;
        break;
    case IRGB:
        for (i = 0; i < 3; i++) {
            g_r[IR1 + i] = (value >> i * 5 & 0x1F) << 7;
        }
        break;
    case ORGB:
    case LZCR:
        break;
    case LZCS:
        g_r[LZCS] = value;
        value = (s32)value < 0 ? ~value : value;
        g_r[LZCR] = value == 0 ? 32 : __builtin_clz(value);
        break;
    case FLAG:
        g_r[FLAG] = value & 0x7FFFF000;
        if (value & 0x7F87E000) {
            FLAG_BIT(31);
        }
        break;
    default:
        g_r[index] = value;
    }
}
