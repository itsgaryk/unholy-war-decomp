/*
 * --draw-test: draws small lists and compares the picture with what the console's rules give.
 * Needs a window, but no disc. DECOMP-302 owns this file with draw_list.c and render_gl.c.
 */
#include "port.h"
#include "renderer.h"
#include "sdk.h"

#define TEXTURE_X 640
#define PALETTE_X 640
#define PALETTE_Y 256
#define PAGE(depth, blend) (((depth) << 7) | ((blend) << 5) | (TEXTURE_X >> 6))
#define CLUT getClut(PALETTE_X, PALETTE_Y)
#define PLACE(x, y) ((u32)(y) << 16 | ((x) & 0xFFFF))
#define COLOR5(r, g, b) ((r) | (g) << 5 | (b) << 10)
#define RED 0xFF /* the lower 24 bits of a command */

static u32 *const g_list = (u32 *)0x80100000; /* any free memory of the game's */
static u32 *g_packet;
static s32 g_failures;

static void Check(const char *what, s32 x, s32 y, s32 wanted)
{
    s32 pixel = Render_GetPixel(x, y);

    if (pixel != wanted && ++g_failures <= 20) {
        Port_Log("draw-test: %s: %04x instead of %04x at %d, %d", what, pixel, wanted, x, y);
    }
}

static void Start(void)
{
    g_packet = g_list;
}

/* Adds a packet with up to 12 words to the list. */
static void Add(s32 count, const u32 *words)
{
    s32 i;

    for (i = 0; i < count; i++) {
        g_packet[i + 1] = words[i];
    }
    g_packet[0] = (u32)&g_packet[count + 1] & 0xFFFFFF;
    setlen(g_packet, count);
    g_packet += count + 1;
}

#define ADD(...)                                              \
    do {                                                      \
        const u32 words_[] = {__VA_ARGS__};                   \
                                                              \
        Add(sizeof(words_) / sizeof(words_[0]), words_);      \
    } while (0)

static void Draw(void)
{
    *g_packet = 0xFFFFFF;
    DrawOTag(g_list);
}

static void Clear(void)
{
    RECT all = {0, 0, PICTURE_WIDTH, PICTURE_HEIGHT};

    ClearImage(&all, 0, 0, 0);
}

static s32 Blend(s32 mode, s32 back, s32 front)
{
    s32 result = mode == 0   ? (back + front) >> 1
                 : mode == 1 ? back + front
                 : mode == 2 ? back - front
                             : back + (front >> 2);

    return result < 0 ? 0 : result > 31 ? 31 : result;
}

/* Every pair of brightnesses in every mode, then darkened by half once more, where a rest that was
 * kept by mistake would show. */
static void TestBlending(void)
{
    s32 mode;
    s32 back;
    s32 front;

    for (mode = 0; mode < 4; mode++) {
        Clear();
        Start();
        ADD(0xE1000000 | PAGE(0, mode));
        for (back = 0; back < 32; back++) {
            ADD(0x60000000 | (back << 3), PLACE(back, 0), PLACE(1, 64));
        }
        for (front = 0; front < 32; front++) {
            ADD(0x62000000 | (front << 3 | 7), PLACE(0, front), PLACE(32, 1));
            ADD(0x62000000 | (front << 3 | 7), PLACE(0, front + 32), PLACE(32, 1));
        }
        ADD(0xE1000000 | PAGE(0, 0));
        ADD(0x62000000, PLACE(0, 32), PLACE(32, 32));
        Draw();
        for (back = 0; back < 32; back++) {
            for (front = 0; front < 32; front++) {
                s32 wanted = Blend(mode, back, front);

                Check("blending", back, front, wanted);
                Check("blending twice", back, front + 32, wanted >> 1);
            }
        }
    }
}

/* The test's texture: 256 x 16 texels, whose value is a pattern of the place. */
static s32 GetTexel(s32 depth, s32 u, s32 v)
{
    s32 value = u + v * 3;

    return depth == 0 ? value & 15 : depth == 1 ? value & 255 : (value * 0x115) & 0xFFFF;
}

static s32 GetPalette(s32 index)
{
    return index == 5 ? 0 : (index * 0x9D3 + 1) & 0xFFFF;
}

static void LoadTexture(s32 depth)
{
    static u16 pixels[256 * 16];
    s32 width = 64 << depth;
    RECT rect = {TEXTURE_X, 0, width, 16};
    RECT palette = {PALETTE_X, PALETTE_Y, 256, 1};
    s32 bits = 4 << depth;
    s32 perPixel = 16 / bits;
    s32 u;
    s32 v;

    for (u = 0; u < width * 16; u++) {
        pixels[u] = 0;
    }
    for (v = 0; v < 16; v++) {
        for (u = 0; u < 256; u++) {
            pixels[v * width + u / perPixel] |= GetTexel(depth, u, v) << (u % perPixel * bits);
        }
    }
    LoadImage(&rect, (u32 *)pixels);
    DrawSync(0);
    for (u = 0; u < 256; u++) {
        pixels[u] = GetPalette(u);
    }
    LoadImage(&palette, (u32 *)pixels);
}

/* The colour that a texel gives over a grey of 16 */
static s32 GetWanted(s32 depth, s32 u, s32 v, s32 light, s32 blended, s32 mode)
{
    s32 texel = GetTexel(depth, u & 255, v);
    s32 result = 0;
    s32 i;

    if (depth != 2) {
        texel = GetPalette(texel);
    }
    if (texel == 0) {
        return COLOR5(16, 16, 16);
    }
    for (i = 0; i < 15; i += 5) {
        s32 color = (((texel >> i) & 31) * light) >> 7;

        color = color > 31 ? 31 : color;
        result |= (blended && (texel & 0x8000) ? Blend(mode, 16, color) : color) << i;
    }
    return result;
}

static void TestTextures(void)
{
    static const u8 lights[3] = {0x80, 0x35, 0xFF};
    s32 depth;
    s32 mode;
    s32 x;
    s32 y;

    for (depth = 0; depth < 3; depth++) {
        LoadTexture(depth);
        for (mode = 0; mode < 4; mode++) {
            s32 light = lights[mode % 3];
            u32 color = light | light << 8 | light << 16;

            Clear();
            Start();
            ADD(0x60808080, 0, PLACE(320, 100));
            ADD(0xE1000000 | PAGE(depth, mode));
            /* Goes over the texture's right edge, which leads back to the left one */
            ADD(0x66000000 | color, PLACE(3, 0), CLUT << 16 | 128, PLACE(200, 16));
            ADD(0x64000000 | color, PLACE(3, 20), CLUT << 16, PLACE(200, 16));
            /* As a polygon, then mirrored in each direction */
            ADD(0x2C000000 | color, PLACE(0, 40), CLUT << 16 | 10, PLACE(100, 40),
                PAGE(depth, mode) << 16 | 110, PLACE(0, 48), 8 << 8 | 10, PLACE(100, 48),
                8 << 8 | 110);
            ADD(0x2C000000 | color, PLACE(0, 60), CLUT << 16 | 110, PLACE(100, 60),
                PAGE(depth, mode) << 16 | 10, PLACE(0, 68), 8 << 8 | 110, PLACE(100, 68),
                8 << 8 | 10);
            ADD(0x2C000000 | color, PLACE(0, 80), CLUT << 16 | 8 << 8 | 10, PLACE(100, 80),
                PAGE(depth, mode) << 16 | 8 << 8 | 110, PLACE(0, 88), 10, PLACE(100, 88), 110);
            Draw();
            for (y = 0; y < 16; y++) {
                for (x = 0; x < 200; x++) {
                    Check("blended texture", x + 3, y,
                          GetWanted(depth, x + 128, y, light, 1, mode));
                    Check("texture", x + 3, y + 20, GetWanted(depth, x, y, light, 0, 0));
                }
            }
            for (y = 0; y < 8; y++) {
                for (x = 0; x < 100; x++) {
                    Check("polygon", x, y + 40, GetWanted(depth, x + 10, y, light, 0, 0));
                    Check("mirrored to the left", x, y + 60,
                          GetWanted(depth, 110 - x, y, light, 0, 0));
                    Check("mirrored upwards", x, y + 80,
                          GetWanted(depth, x + 10, 8 - y, light, 0, 0));
                }
            }
        }
    }
}

/* Each pixel has one of the two colours around the exact one, and on average they are right. */
static void TestDithering(void)
{
    s32 total = 0;
    s32 mixed = 0;
    s32 x;
    s32 y;

    for (x = 0; x < 256; x++) {
        s32 exact = (2 * x + 1) * 255 / 512;
        s32 least = exact < 4 ? 0 : (exact - 4) >> 3;
        s32 most = exact > 252 ? 31 : (exact + 3) >> 3;

        for (y = 0; y < 8; y++) {
            s32 pixel = Render_GetPixel(x, 111 + y) & 31;

            if (pixel < least || pixel > most) {
                Check("dithering", x, 111 + y, least * COLOR5(1, 1, 1));
            }
            mixed += pixel != exact >> 3;
            total += pixel * 8;
        }
        Check("dithering", x & 15, 130 + (x >> 4), 0);
    }
    total /= 256 * 8;
    /* 127.5, less the 3.5 that are cut off and the 0.5 that the pattern takes away */
    if (total < 121 || total > 126 || mixed < 256) {
        g_failures++;
        Port_Log("draw-test: dithering: average %d, %d pixels changed", total, mixed);
    }
}

static void TestState(void)
{
    RECT part = {8, 8, 16, 16};
    s32 x;

    LoadTexture(1);
    Clear();
    Start();
    ADD(0xE1000000 | PAGE(1, 0));
    /* Only 16 texels from 32 on are seen, again and again. */
    ADD(0xE2000000 | 0x1E | 4 << 10);
    ADD(0x65000000, PLACE(0, 0), CLUT << 16, PLACE(100, 1));
    ADD(0xE2000000);
    /* An offset and a clip, which includes its last pixels */
    ADD(0xE3000000 | 20 << 10 | 10, 0xE4000000 | 29 << 10 | 19, 0xE5000000 | 20 << 11 | 10);
    ADD(0x60000000 | RED, PLACE(-5, -5), PLACE(100, 100));
    ADD(0xE3000000, 0xE4000000 | 479 << 10 | 319, 0xE5000000);
    /* Too wide: not drawn */
    ADD(0x20000000 | RED, PLACE(-1000, 40), PLACE(100, 40), PLACE(100, 60));
    /* Lines in both directions, with both ends */
    ADD(0x40000000 | RED, PLACE(10, 70), PLACE(20, 70));
    ADD(0x40000000 | RED, PLACE(30, 80), PLACE(30, 70));
    ADD(0x48000000 | RED, PLACE(40, 70), PLACE(50, 70), PLACE(50, 80), 0x55555555);
    /* From black to white, compared in the middle of each pixel */
    ADD(0x38000000, PLACE(0, 90), 0xFFFFFF, PLACE(256, 90), 0, PLACE(0, 100), 0xFFFFFF,
        PLACE(256, 100));
    /* The same with dithering, but not for a rectangle */
    ADD(0xE1000000 | PAGE(1, 0) | 0x200);
    ADD(0x38000000, PLACE(0, 110), 0xFFFFFF, PLACE(256, 110), 0, PLACE(0, 120), 0xFFFFFF,
        PLACE(256, 120));
    ADD(0x60000007, PLACE(0, 130), PLACE(16, 16));
    Draw();
    for (x = 0; x < 100; x++) {
        s32 texel = GetPalette(GetTexel(1, 32 + (x & 15), 0));

        Check("texture window", x, 0, texel & 0x7FFF);
    }
    Check("clip", 9, 20, 0);
    Check("clip", 10, 19, 0);
    Check("clip", 10, 20, 31);
    Check("clip", 19, 29, 31);
    Check("clip", 20, 29, 0);
    Check("clip", 19, 30, 0);
    Check("large triangle", 99, 45, 0);
    for (x = 0; x < 13; x++) {
        s32 on = x >= 1 && x <= 11 ? 31 : 0;

        Check("line", 9 + x, 70, on);
        Check("line", 30, 69 + x, on);
        Check("connected lines", 39 + x, 70, on);
        Check("connected lines", 50, 69 + x, on);
    }
    Check("line", 15, 71, 0);
    Check("line", 31, 75, 0);
    for (x = 0; x < 256; x++) {
        Check("shading", x, 95, ((2 * x + 1) * 255 / 512 >> 3) * COLOR5(1, 1, 1));
    }
    TestDithering();
    MoveImage(&part, 0, 240);
    Check("copy", 2, 252, 31);
    Check("copy", 1, 252, 0);
    Check("copy", 11, 255, 31);
    Check("copy", 12, 256, 0);
}

s32 RunDrawTest(void)
{
    static DRAWENV env = {{0, 0, PICTURE_WIDTH, PICTURE_HEIGHT}};
    static DISPENV shown = {{0, 0, 320, 240}};

    PutDrawEnv(&env);
    TestBlending();
    TestTextures();
    TestState();
    SetDispMask(1);
    PutDispEnv(&shown);
    Port_Log("draw-test: %s, %d wrong pixels", g_failures == 0 ? "passed" : "FAILED", g_failures);
    return g_failures != 0;
}
