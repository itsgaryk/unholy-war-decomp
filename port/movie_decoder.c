/*
 * The pictures of the movies. DECOMP-305.
 *
 * A picture is made of squares of 16 pixels, from top to bottom and then to the right. Each has six
 * blocks of 8 x 8 values, stored as frequencies as in a JPEG: two of colour at half the size, then four
 * of brightness. The frequencies are packed with the codes of MPEG-1.
 */
#include <string.h>

#include "port.h"
#include "movie_decoder.h"

#define BLOCK_SIZE 8
#define BLOCK_VALUES 64

/* The decoder's codes: 6 bits (the scale of a block, or how many zeros come before) and a value of 10 bits */
#define MAKE_CODE(high, value) ((high) << 10 | ((value) & 0x3FF))
#define GET_HIGH(code) ((code) >> 10)
#define GET_VALUE(code) ((s16)((code) << 6) >> 6)
#define END_OF_BLOCK 0xFE00

/* A frame starts with four numbers of 16 bits. */
#define FRAME_HEADER_SIZE 8
#define FRAME_MARK 0x3800
#define FRAME_VERSION 2 /* all of the game's movies have it */

/* The library's tables, which it sent to the decoder: */
extern u8 D_800CCA00[2][BLOCK_VALUES]; /* how coarse each frequency is, for brightness and colour */
extern s16 D_800CCA84[BLOCK_VALUES];   /* the waves of the eight frequencies */

/* MPEG-1's codes for a number of zeros and the value after them. A bit for the sign follows. */
typedef struct {
    u8 length;
    u8 bits;
    u8 zeros;
    u8 value;
} PackedCode;

static const PackedCode g_packedCodes[] = {
    {2, 0x03, 0, 1}, {3, 0x03, 1, 1}, {4, 0x05, 2, 1}, {4, 0x04, 0, 2}, {5, 0x07, 3, 1},
    {5, 0x06, 4, 1}, {5, 0x05, 0, 3}, {6, 0x07, 5, 1}, {6, 0x06, 1, 2}, {6, 0x05, 6, 1},
    {6, 0x04, 7, 1}, {7, 0x07, 8, 1}, {7, 0x06, 0, 4}, {7, 0x05, 9, 1}, {7, 0x04, 2, 2},
    {8, 0x27, 10, 1}, {8, 0x26, 0, 5}, {8, 0x25, 1, 3}, {8, 0x24, 3, 2}, {8, 0x23, 11, 1},
    {8, 0x22, 12, 1}, {8, 0x21, 0, 6}, {8, 0x20, 13, 1}, {10, 0x0F, 4, 2}, {10, 0x0E, 14, 1},
    {10, 0x0D, 15, 1}, {10, 0x0C, 1, 4}, {10, 0x0B, 2, 3}, {10, 0x0A, 0, 7}, {10, 0x09, 5, 2},
    {10, 0x08, 16, 1}, {12, 0x1F, 17, 1}, {12, 0x1E, 6, 2}, {12, 0x1D, 0, 8}, {12, 0x1C, 3, 3},
    {12, 0x1B, 1, 5}, {12, 0x1A, 18, 1}, {12, 0x19, 19, 1}, {12, 0x18, 0, 9}, {12, 0x17, 20, 1},
    {12, 0x16, 21, 1}, {12, 0x15, 7, 2}, {12, 0x14, 2, 4}, {12, 0x13, 0, 10}, {12, 0x12, 4, 3},
    {12, 0x11, 8, 2}, {12, 0x10, 0, 11}, {13, 0x1F, 22, 1}, {13, 0x1E, 23, 1}, {13, 0x1D, 24, 1},
    {13, 0x1C, 25, 1}, {13, 0x1B, 26, 1}, {13, 0x1A, 0, 12}, {13, 0x19, 0, 13}, {13, 0x18, 0, 14},
    {13, 0x17, 0, 15}, {13, 0x16, 1, 6}, {13, 0x15, 1, 7}, {13, 0x14, 2, 5}, {13, 0x13, 3, 4},
    {13, 0x12, 5, 3}, {13, 0x11, 9, 2}, {13, 0x10, 10, 2}, {14, 0x1F, 0, 16}, {14, 0x1E, 0, 17},
    {14, 0x1D, 0, 18}, {14, 0x1C, 0, 19}, {14, 0x1B, 0, 20}, {14, 0x1A, 0, 21}, {14, 0x19, 0, 22},
    {14, 0x18, 0, 23}, {14, 0x17, 0, 24}, {14, 0x16, 0, 25}, {14, 0x15, 0, 26}, {14, 0x14, 0, 27},
    {14, 0x13, 0, 28}, {14, 0x12, 0, 29}, {14, 0x11, 0, 30}, {14, 0x10, 0, 31}, {15, 0x1F, 1, 8},
    {15, 0x1E, 1, 9}, {15, 0x1D, 1, 10}, {15, 0x1C, 1, 11}, {15, 0x1B, 1, 12}, {15, 0x1A, 1, 13},
    {15, 0x19, 1, 14}, {15, 0x18, 0, 32}, {15, 0x17, 0, 33}, {15, 0x16, 0, 34}, {15, 0x15, 0, 35},
    {15, 0x14, 0, 36}, {15, 0x13, 0, 37}, {15, 0x12, 0, 38}, {15, 0x11, 0, 39}, {15, 0x10, 0, 40},
    {16, 0x1F, 27, 1}, {16, 0x1E, 28, 1}, {16, 0x1D, 29, 1}, {16, 0x1C, 30, 1}, {16, 0x1B, 31, 1},
    {16, 0x1A, 11, 2}, {16, 0x19, 12, 2}, {16, 0x18, 13, 2}, {16, 0x17, 14, 2}, {16, 0x16, 15, 2},
    {16, 0x15, 16, 2}, {16, 0x14, 6, 3}, {16, 0x13, 1, 15}, {16, 0x12, 1, 16}, {16, 0x11, 1, 17},
    {16, 0x10, 1, 18},
};

#define LONGEST_CODE 17 /* with the sign */
#define ESCAPE_LENGTH 6 /* 000001: a code follows as it is */
#define ESCAPE_BITS 1
#define END_LENGTH 2 /* 10: the end of the block */
#define END_BITS 2

/* What the next bits mean, whatever comes after them. The length is 0 if they mean nothing. */
typedef struct {
    u8 length;
    u16 code;
} Meaning;

static Meaning g_meanings[1 << LONGEST_CODE];

static void SetMeaning(s32 length, s32 bits, s32 code)
{
    s32 rest = LONGEST_CODE - length;
    s32 i;

    for (i = 0; i < 1 << rest; i++) {
        g_meanings[bits << rest | i].length = length;
        g_meanings[bits << rest | i].code = code;
    }
}

static void MakeMeanings(void)
{
    u32 i;

    if (g_meanings[END_BITS << (LONGEST_CODE - END_LENGTH)].length != 0) {
        return;
    }
    SetMeaning(END_LENGTH, END_BITS, END_OF_BLOCK);
    for (i = 0; i < sizeof(g_packedCodes) / sizeof(g_packedCodes[0]); i++) {
        const PackedCode *packed = &g_packedCodes[i];

        SetMeaning(packed->length + 1, packed->bits << 1, MAKE_CODE(packed->zeros, packed->value));
        SetMeaning(packed->length + 1, packed->bits << 1 | 1, MAKE_CODE(packed->zeros, -packed->value));
    }
}

/* The bits come in numbers of 16, from the highest bit to the lowest. */
typedef struct {
    const u8 *next;
    const u8 *end;
    u32 bits; /* the next ones, from the top */
    s32 count;
    s32 missing; /* bits that were read after the end */
} BitReader;

static u32 PeekBits(BitReader *reader, s32 count)
{
    while (reader->count <= 16) {
        if (reader->end - reader->next >= 2) {
            reader->bits |= (u32)(reader->next[0] | reader->next[1] << 8) << (16 - reader->count);
            reader->next += 2;
        } else {
            reader->missing += 16;
        }
        reader->count += 16;
    }
    return reader->bits >> (32 - count);
}

static void SkipBits(BitReader *reader, s32 count)
{
    reader->bits <<= count;
    reader->count -= count;
}

static u32 ReadBits(BitReader *reader, s32 count)
{
    u32 bits = PeekBits(reader, count);

    SkipBits(reader, count);
    return bits;
}

s32 Movie_UnpackFrame(const u8 *data, s32 size, s32 blocks, u16 *codes, s32 mostCodes)
{
    BitReader reader = {data + FRAME_HEADER_SIZE, data + size, 0, 0, 0};
    s32 count = 0;
    s32 scale;

    if (size < FRAME_HEADER_SIZE || (data[2] | data[3] << 8) != FRAME_MARK ||
        (data[6] | data[7] << 8) != FRAME_VERSION) {
        return 0;
    }
    MakeMeanings();
    scale = data[4] & 0x3F;
    for (; blocks > 0; blocks--) {
        u16 code = MAKE_CODE(scale, ReadBits(&reader, 10));

        for (;;) {
            if (count == mostCodes) {
                return 0;
            }
            codes[count++] = code;
            if (code == END_OF_BLOCK) {
                break;
            }
            if (PeekBits(&reader, ESCAPE_LENGTH) == ESCAPE_BITS) {
                SkipBits(&reader, ESCAPE_LENGTH);
                code = ReadBits(&reader, 16);
            } else {
                const Meaning *meaning = &g_meanings[PeekBits(&reader, LONGEST_CODE)];

                if (meaning->length == 0) {
                    return 0;
                }
                SkipBits(&reader, meaning->length);
                code = meaning->code;
            }
        }
    }
    return reader.missing > reader.count ? 0 : count;
}

/* Where the frequencies go, which are stored from low to high */
static const u8 g_zigzag[BLOCK_VALUES] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

#define CLAMP(x, low, high) ((x) < (low) ? (low) : (x) > (high) ? (high) : (x))

/* Adds up the waves along the columns of from, and turns the result on its side. */
static void AddWaves(const s32 *from, s32 *to)
{
    s32 column;
    s32 place;
    s32 i;

    for (column = 0; column < BLOCK_SIZE; column++) {
        for (place = 0; place < BLOCK_SIZE; place++) {
            s32 sum = 0;

            for (i = 0; i < BLOCK_SIZE; i++) {
                sum += from[i * BLOCK_SIZE + column] * D_800CCA84[i * BLOCK_SIZE + place];
            }
            to[column * BLOCK_SIZE + place] = (sum + 0x8000) >> 16;
        }
    }
}

/* Makes the values of a block, -128 to 127. Returns where its codes end. */
static const u16 *DrawBlock(const u16 *code, const u16 *end, const u8 *steps, s32 *values)
{
    s32 frequencies[BLOCK_VALUES];
    s32 half[BLOCK_VALUES];
    s32 scale;
    s32 place = 0;
    s32 i;

    memset(frequencies, 0, sizeof(frequencies));
    if (code < end) {
        scale = GET_HIGH(*code);
        frequencies[0] = CLAMP(GET_VALUE(*code) * steps[0], -0x400, 0x3FF);
        code++;
        while (code < end && *code != END_OF_BLOCK) {
            s32 value;

            place += GET_HIGH(*code) + 1;
            if (place < BLOCK_VALUES) {
                value = (GET_VALUE(*code) * steps[place] * scale + 4) >> 3;
                frequencies[g_zigzag[place]] = CLAMP(value, -0x400, 0x3FF);
            }
            code++;
        }
        code++;
    }
    AddWaves(frequencies, half);
    AddWaves(half, values);
    for (i = 0; i < BLOCK_VALUES; i++) {
        values[i] = CLAMP(values[i], -128, 127);
    }
    return code;
}

static u8 GetPixel(s32 brightness, s32 change)
{
    s32 value = brightness + ((change + 0x80) >> 8);

    return CLAMP(value, -128, 127) + 128;
}

void Movie_DrawFrame(const u16 *codes, s32 count, s32 width, s32 height, u8 *pixels)
{
    const u16 *end = codes + count;
    s32 values[MACROBLOCK_BLOCKS][BLOCK_VALUES];
    s32 left;
    s32 top;
    s32 x;
    s32 y;
    s32 i;

    for (left = 0; left < width; left += MACROBLOCK_SIZE) {
        for (top = 0; top < height; top += MACROBLOCK_SIZE) {
            for (i = 0; i < MACROBLOCK_BLOCKS; i++) {
                codes = DrawBlock(codes, end, D_800CCA00[i < 2], values[i]);
            }
            for (y = 0; y < MACROBLOCK_SIZE; y++) {
                u8 *pixel = pixels + ((top + y) * width + left) * 3;

                for (x = 0; x < MACROBLOCK_SIZE; x++, pixel += 3) {
                    s32 colorAt = y / 2 * BLOCK_SIZE + x / 2;
                    s32 red = values[0][colorAt];
                    s32 blue = values[1][colorAt];
                    s32 brightness = values[2 + y / BLOCK_SIZE * 2 + x / BLOCK_SIZE]
                                           [y % BLOCK_SIZE * BLOCK_SIZE + x % BLOCK_SIZE];

                    /* Parts of 256: 1.402, 0.3437, 0.7143 and 1.772 */
                    pixel[0] = GetPixel(brightness, 359 * red);
                    pixel[1] = GetPixel(brightness, -88 * blue - 183 * red);
                    pixel[2] = GetPixel(brightness, 454 * blue);
                }
            }
        }
    }
}
