/*
 * libgpu: the game's drawing packets. DECOMP-302 owns this file with render_gl.c and renderer.h.
 *
 * The game links packets into a list, from the back of the picture to the front, and gives the
 * list to DrawOTag. Each packet holds commands for the console's graphics chip, which become
 * triangles here. The whole list is read at once, so the game is told at its next wait that the
 * picture is done.
 */
#include "port.h"
#include "host.h"
#include "in_between.h"
#include "renderer.h"
#include "sdk.h"

#define PACKET_ADDRESS 0x80000000 /* the upper bits of all packets' addresses */
#define LIST_END 0xFFFFFF
/* More packets than fit into the console's memory: the list goes round in circles. */
#define MAX_PACKETS 0x80000

/* The largest triangle the chip draws. It leaves out larger ones. */
#define MAX_TRIANGLE_WIDTH 1023
#define MAX_TRIANGLE_HEIGHT 511

/* Bits in the upper byte of a command that draws something */
#define COMMAND_UNLIT 0x01
#define COMMAND_BLENDED 0x02
#define COMMAND_TEXTURED 0x04
#define COMMAND_QUAD 0x08      /* polygons */
#define COMMAND_CONNECTED 0x08 /* lines: goes on until an end mark */
#define COMMAND_SHADED 0x10    /* polygons and lines: a colour for each corner */
#define LINE_END 0x50005000

#define PAGE_BITS 0x1FF /* place, blend mode and colour depth of the texture */
#define PAGE_DITHER 0x200 /* mixes colours between those of 5 bits, where they are not flat */

/* What stays set from packet to packet */
static struct {
    s32 page;
    u8 windowMaskU, windowMaskV, windowU, windowV;
    s32 clipLeft, clipTop, clipRight, clipBottom; /* the last ones belong to it */
    s32 offsetX, offsetY;
} g_state;

static void (*g_drawnHandler)(void);
static s32 g_drawing; /* a list was given and the game hasn't been told that it is done */

static DISPENV g_shown;
static s32 g_isShowing;
/* The picture that is put before the game's: see in_between.h. Both are shown from here, as evenly as
 * can be, and not when the game asks for its own. */
#define PICTURE_TIME 16660 /* a little less than half a turn, so that they can't fall behind */
/* The game's turns are 31 or 39 ms long. The pictures of an early one wait this long at most. */
#define LONGEST_WAIT 7900
static s32 g_isMoving;     /* corners are drawn where they are halfway */
static u64 g_nextTime;     /* when the next one is due */
static s32 g_waiting;      /* pictures that are still to be shown: 2, both, or 1, the game's own */
static DISPENV g_waitingArea;
static s32 g_showsBetween; /* what is in the window is not the game's own */

static s32 g_shownChanged; /* it has to be shown again although the game hasn't asked for it */

/* Links the table from its last entry to its first, which ends the list. */
u32 *ClearOTagR(u32 *ot, s32 n)
{
    s32 i;

    ot[0] = LIST_END;
    for (i = 1; i < n; i++) {
        ot[i] = (u32)&ot[i - 1] & 0xFFFFFF;
    }
    return ot;
}

/* The lower bits of a number with a sign */
static s32 GetSigned(u32 value, s32 bits)
{
    return (s32)(value << (32 - bits)) >> (32 - bits);
}

static void SetPlace(RenderVertex *vertex, const u32 *word)
{
    float x;
    float y;

    vertex->x = GetSigned(*word, 11) + g_state.offsetX;
    vertex->y = GetSigned(*word >> 16, 11) + g_state.offsetY;
    if (g_isMoving && InBetween_GetShift(word, &x, &y)) {
        vertex->x += x;
        vertex->y += y;
    }
}

static void SetColor(RenderVertex *vertex, u32 word)
{
    vertex->r = word;
    vertex->g = word >> 8;
    vertex->b = word >> 16;
}

static void SetTexturePlace(RenderVertex *vertex, u32 word)
{
    vertex->u = word & 0xFF;
    vertex->v = (word >> 8) & 0xFF;
}

/* What is the same at all corners. The page is set later, as a polygon can change it. */
static void StartVertices(RenderVertex *vertices, s32 count, u32 command)
{
    s32 bits = command >> 24;
    s32 i;

    for (i = 0; i < count; i++) {
        RenderVertex *vertex = &vertices[i];

        SetColor(vertex, command);
        vertex->u = vertex->v = 0;
        vertex->flags = bits & COMMAND_BLENDED ? DRAW_BLENDED : 0;
        vertex->clut = 0;
        vertex->minU = vertex->minV = 0;
        vertex->maxU = vertex->maxV = 0xFF;
        vertex->windowMaskU = g_state.windowMaskU;
        vertex->windowMaskV = g_state.windowMaskV;
        vertex->windowU = g_state.windowU;
        vertex->windowV = g_state.windowV;
    }
}

static void SetPages(RenderVertex *vertices, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        vertices[i].page = g_state.page & PAGE_BITS;
    }
}

static float GetMin(float a, float b, float c)
{
    a = a < b ? a : b;
    return a < c ? a : c;
}

static float GetMax(float a, float b, float c)
{
    a = a > b ? a : b;
    return a > c ? a : c;
}

/*
 * The chip looks at a pixel's upper left corner, and the picture here at points inside the pixel.
 * Where a texture is mirrored, these lie in the texel before the right one, so it is moved by one.
 */
static void FixMirroredTexture(RenderVertex *v)
{
    float x1 = v[1].x - v[0].x;
    float y1 = v[1].y - v[0].y;
    float x2 = v[2].x - v[0].x;
    float y2 = v[2].y - v[0].y;
    float area = x1 * y2 - x2 * y1;
    float minU = GetMin(v[0].u, v[1].u, v[2].u);
    float minV = GetMin(v[0].v, v[1].v, v[2].v);
    float maxU = GetMax(v[0].u, v[1].u, v[2].u);
    float maxV = GetMax(v[0].v, v[1].v, v[2].v);
    /* How far u and v go on for a step to the right and one down, times area */
    float uRight = (v[1].u - v[0].u) * y2 - (v[2].u - v[0].u) * y1;
    float uDown = (v[2].u - v[0].u) * x1 - (v[1].u - v[0].u) * x2;
    float vRight = (v[1].v - v[0].v) * y2 - (v[2].v - v[0].v) * y1;
    float vDown = (v[2].v - v[0].v) * x1 - (v[1].v - v[0].v) * x2;
    s32 mirrorU = (uRight * area < 0 && uDown == 0) || (uDown * area < 0 && uRight == 0);
    s32 mirrorV = (vRight * area < 0 && vDown == 0) || (vDown * area < 0 && vRight == 0);
    s32 i;

    for (i = 0; i < 3; i++) {
        v[i].minU = minU;
        v[i].minV = minV;
        v[i].maxU = maxU;
        v[i].maxV = maxV;
        v[i].u += mirrorU;
        v[i].v += mirrorV;
    }
}

static s32 IsTooLarge(const RenderVertex *v)
{
    return GetMax(v[0].x, v[1].x, v[2].x) - GetMin(v[0].x, v[1].x, v[2].x) > MAX_TRIANGLE_WIDTH ||
           GetMax(v[0].y, v[1].y, v[2].y) - GetMin(v[0].y, v[1].y, v[2].y) > MAX_TRIANGLE_HEIGHT;
}

static void AddTriangles(const RenderVertex *vertices, s32 count)
{
    if (Host_HasWindow()) {
        Render_AddTriangles(vertices, count);
    }
}

/* Each of these returns the number of words that its command has, which may be more than there are:
 * then it has drawn nothing. */

static s32 DrawPolygon(const u32 *words, s32 count)
{
    s32 bits = words[0] >> 24;
    s32 corners = bits & COMMAND_QUAD ? 4 : 3;
    s32 length = 1 + corners;
    RenderVertex v[4];
    RenderVertex triangles[6];
    s32 used = 0;
    s32 at = 0;
    s32 i;

    if (bits & COMMAND_TEXTURED) {
        length += corners;
    }
    if (bits & COMMAND_SHADED) {
        length += corners - 1;
    }
    if (length > count) {
        return length;
    }
    StartVertices(v, corners, words[0]);
    for (i = 0; i < corners; i++) {
        if (i == 0 || (bits & COMMAND_SHADED)) {
            SetColor(&v[i], words[at++]);
        }
        SetPlace(&v[i], &words[at++]);
        if (bits & COMMAND_TEXTURED) {
            SetTexturePlace(&v[i], words[at]);
            v[i].flags |= bits & COMMAND_UNLIT ? DRAW_TEXTURED | DRAW_UNLIT : DRAW_TEXTURED;
            if (i == 0) {
                v[0].clut = v[1].clut = v[2].clut = v[corners - 1].clut = words[at] >> 16;
            } else if (i == 1) {
                g_state.page = (g_state.page & ~PAGE_BITS) | ((words[at] >> 16) & PAGE_BITS);
            }
            at++;
        }
    }
    SetPages(v, corners);
    if ((g_state.page & PAGE_DITHER) &&
        ((bits & COMMAND_SHADED) ||
         ((bits & COMMAND_TEXTURED) && !(bits & COMMAND_UNLIT)))) {
        for (i = 0; i < corners; i++) {
            v[i].flags |= DRAW_DITHERED;
        }
    }
    for (i = 0; i < corners - 2; i++) {
        RenderVertex *triangle = &triangles[used];

        triangle[0] = v[i];
        triangle[1] = v[i + 1];
        triangle[2] = v[i + 2];
        if (!IsTooLarge(triangle)) {
            if (bits & COMMAND_TEXTURED) {
                FixMirroredTexture(triangle);
            }
            used += 3;
        }
    }
    if (used != 0) {
        AddTriangles(triangles, used);
    }
    return length;
}

/* Draws the four corners of a parallelogram: 0 and 1 on one side, 2 and 3 on the other. */
static void DrawCorners(const RenderVertex *v)
{
    RenderVertex triangles[6] = {v[0], v[1], v[2], v[1], v[2], v[3]};

    AddTriangles(triangles, 6);
}

static s32 DrawRectangle(const u32 *words, s32 count)
{
    static const u8 sizes[4] = {0, 1, 8, 16};
    s32 bits = words[0] >> 24;
    s32 width = sizes[(bits >> 3) & 3];
    s32 height = width;
    s32 length = 2 + (bits & COMMAND_TEXTURED ? 1 : 0) + (width == 0);
    RenderVertex v[4];
    s32 i;

    if (length > count) {
        return length;
    }
    if (width == 0) {
        width = words[length - 1] & 0x3FF;
        height = (words[length - 1] >> 16) & 0x1FF;
    }
    if (width == 0 || height == 0) {
        return length;
    }
    StartVertices(v, 4, words[0]);
    SetPages(v, 4);
    for (i = 0; i < 4; i++) {
        SetPlace(&v[i], &words[1]);
        if (bits & COMMAND_TEXTURED) {
            SetTexturePlace(&v[i], words[2]);
            v[i].clut = words[2] >> 16;
            v[i].flags |= bits & COMMAND_UNLIT ? DRAW_TEXTURED | DRAW_UNLIT : DRAW_TEXTURED;
        }
        if (i & 1) {
            v[i].x += width;
            v[i].u += width;
        }
        if (i & 2) {
            v[i].y += height;
            v[i].v += height;
        }
    }
    DrawCorners(v);
    return length;
}

/* A line is one of the console's pixels thick, and both of its ends belong to it. */
static void DrawLine(const RenderVertex *from, const RenderVertex *to)
{
    float width = to->x - from->x;
    float height = to->y - from->y;
    float lineWidth = width < 0 ? -width : width;
    float lineHeight = height < 0 ? -height : height;
    RenderVertex v[4];

    if (lineWidth > MAX_TRIANGLE_WIDTH || lineHeight > MAX_TRIANGLE_HEIGHT) {
        return;
    }
    if (lineWidth >= lineHeight) {
        v[0] = v[1] = width >= 0 ? *from : *to;
        v[2] = v[3] = width >= 0 ? *to : *from;
        v[2].x += 1;
        v[3].x += 1;
        v[1].y += 1;
        v[3].y += 1;
    } else {
        v[0] = v[1] = height >= 0 ? *from : *to;
        v[2] = v[3] = height >= 0 ? *to : *from;
        v[2].y += 1;
        v[3].y += 1;
        v[1].x += 1;
        v[3].x += 1;
    }
    DrawCorners(v);
}

static s32 DrawLines(const u32 *words, s32 count)
{
    s32 bits = words[0] >> 24;
    s32 step = bits & COMMAND_SHADED ? 2 : 1; /* words for each further corner */
    s32 at = 2;
    RenderVertex v[2];

    if (count < 2 + step) {
        return 2 + step;
    }
    StartVertices(v, 2, words[0]);
    SetPages(v, 2);
    if (g_state.page & PAGE_DITHER) {
        v[0].flags |= DRAW_DITHERED;
        v[1].flags |= DRAW_DITHERED;
    }
    SetPlace(&v[0], &words[1]);
    do {
        if (at + step > count) {
            return at + step;
        }
        if (bits & COMMAND_SHADED) {
            SetColor(&v[1], words[at]);
        }
        SetPlace(&v[1], &words[at + step - 1]);
        DrawLine(&v[0], &v[1]);
        v[0] = v[1];
        at += step;
        if (!(bits & COMMAND_CONNECTED)) {
            return at;
        }
    } while (at < count && (words[at] & 0xF000F000) != LINE_END);
    return at + 1;
}

static void UpdateClip(void)
{
    if (Host_HasWindow()) {
        Render_SetClip(g_state.clipLeft, g_state.clipTop, g_state.clipRight - g_state.clipLeft + 1,
                       g_state.clipBottom - g_state.clipTop + 1);
    }
}

static void SetState(u32 word)
{
    switch (word >> 24) {
    case 0xE1:
        g_state.page = word & (PAGE_BITS | PAGE_DITHER);
        break;
    case 0xE2:
        /* The masks and places are in units of 8. A bit counts only where the mask has it. */
        g_state.windowMaskU = (word & 0x1F) << 3;
        g_state.windowMaskV = ((word >> 5) & 0x1F) << 3;
        g_state.windowU = (((word >> 10) & 0x1F) << 3) & g_state.windowMaskU;
        g_state.windowV = (((word >> 15) & 0x1F) << 3) & g_state.windowMaskV;
        break;
    case 0xE3:
        g_state.clipLeft = word & 0x3FF;
        g_state.clipTop = (word >> 10) & 0x1FF;
        UpdateClip();
        break;
    case 0xE4:
        g_state.clipRight = word & 0x3FF;
        g_state.clipBottom = (word >> 10) & 0x1FF;
        UpdateClip();
        break;
    case 0xE5:
        g_state.offsetX = GetSigned(word, 11);
        g_state.offsetY = GetSigned(word >> 11, 11);
        break;
    case 0xE6: /* rules for the top bit of the picture's pixels, which the game doesn't use */
        if (word & 3) {
            PORT_TODO();
        }
        break;
    }
}

/* Carries out the commands of one packet. */
static void DrawPacket(const u32 *words, s32 count)
{
    while (count > 0) {
        s32 length = 1;

        switch (words[0] >> 29) {
        case 0:
            if (words[0] >> 24 == 2) {
                Port_Log("a list fills an area, which is not done yet");
                return;
            }
            break;
        case 1:
            length = DrawPolygon(words, count);
            break;
        case 2:
            length = DrawLines(words, count);
            break;
        case 3:
            length = DrawRectangle(words, count);
            break;
        case 7:
            SetState(words[0]);
            break;
        default:
            Port_Log("unknown drawing command %08x", words[0]);
            return;
        }
        if (length > count) {
            Port_Log("drawing command %08x is cut off", words[0]);
            return;
        }
        words += length;
        count -= length;
    }
}

/* Draws the faces of the last picture that belong before a packet and are not in this one. */
static void DrawLeaving(const u32 *p)
{
    s32 page = g_state.page;
    u32 *face;

    while ((face = InBetween_GetLeaving(p)) != NULL) {
        DrawPacket(face + 1, *face >> 24);
        g_state.page = page;
    }
}

static void DrawList(u32 *p)
{
    s32 left = MAX_PACKETS;

    while (1) {
        u32 tag = *p;

        if (g_isMoving) {
            DrawLeaving(p);
        }

        DrawPacket(p + 1, tag >> 24);
        if ((tag & 0xFFFFFF) == LIST_END) {
            break;
        }
        if (--left == 0) {
            Port_Fail("The game's drawing list has no end.");
        }
        p = (u32 *)(PACKET_ADDRESS | (tag & 0xFFFFFF));
    }
}

/* For --show-rate */
static void CountRate(s32 turns, s32 pictures)
{
    static u64 start;
    static s32 allTurns;
    static s32 allPictures;
    static s32 longest;
    static u64 last;
    u64 now = Port_GetTime();

    if (!g_options.showRate) {
        return;
    }
    if (now - start >= 1000000) {
        Port_Log("%d turns, %d pictures, %d ms at most between two", allTurns, allPictures,
                 longest / 1000);
        start = now;
        allTurns = allPictures = longest = 0;
    }
    allTurns += turns;
    allPictures += pictures;
    if (pictures != 0) {
        if (now - last > longest) {
            longest = now - last;
        }
        last = now;
    }
}

/* Shows the picture halfway and the game's own, each when it is due. */
static void ShowWaiting(void)
{
    u64 now = Port_GetTime();

    if (g_waiting == 0 || now < g_nextTime) {
        return;
    }
    /* One that is late moves those after it. */
    g_nextTime = (now - g_nextTime > PICTURE_TIME / 2 ? now : g_nextTime) + PICTURE_TIME;
    g_shown = g_waitingArea;
    g_waiting--;
    g_showsBetween = g_waiting != 0;
    if (g_isShowing) {
        CountRate(0, 1);
        Render_Show(g_shown.disp.x, g_shown.disp.y, g_shown.disp.w, g_shown.disp.h, 0,
                    g_showsBetween);
    }
}

/* Has the pictures shown that belong to a list which was drawn into the frame of the clip. */
static void StartWaiting(void)
{
    DISPENV area = {{0}};
    u64 now = Port_GetTime();

    area.disp.x = g_state.clipLeft;
    area.disp.y = g_state.clipTop;
    area.disp.w = g_state.clipRight - g_state.clipLeft + 1;
    area.disp.h = g_state.clipBottom - g_state.clipTop + 1;
    g_waitingArea = area;
    g_waiting = 2;
    if (g_nextTime > now + LONGEST_WAIT) {
        g_nextTime = now + LONGEST_WAIT;
    } else if (g_nextTime + PICTURE_TIME < now) {
        g_nextTime = now;
    }
}

void DrawOTag(u32 *p)
{
    s32 isBetween = g_inBetween && InBetween_Prepare(p);

    CountRate(1, 0);
    g_waiting = 0;
    if (isBetween) {
        s32 page = g_state.page;

        Render_StartBetween();
        g_isMoving = 1;
        DrawList(p);
        g_isMoving = 0;
        Render_EndBetween();
        g_state.page = page;
    }
    DrawList(p);
    if (g_inBetween) {
        InBetween_Finish();
    }
    if (isBetween) {
        StartWaiting();
    }
    g_drawing = 1;
}

static void ShowAgain(void)
{
    g_shownChanged = 0;
    g_showsBetween = 0;
    if (!Host_HasWindow()) {
        return;
    }
    if (g_isShowing && g_shown.disp.w > 0 && g_shown.disp.h > 0) {
        CountRate(0, 1);
        Render_Show(g_shown.disp.x, g_shown.disp.y, g_shown.disp.w, g_shown.disp.h,
                    g_shown.isrgb24, 0);
    } else {
        Render_ShowNothing();
    }
}

void Gpu_Update(void)
{
    static s32 lastWidth;
    static s32 lastHeight;

    if (g_drawing) {
        g_drawing = 0;
        if (g_drawnHandler != NULL) {
            g_drawnHandler();
        }
    }
    ShowWaiting();
    if (Host_HasWindow()) {
        s32 width;
        s32 height;

        Host_GetWindowSize(&width, &height);
        if (g_shownChanged || width != lastWidth || height != lastHeight) {
            lastWidth = width;
            lastHeight = height;
            ShowAgain();
        }
    }
}

s32 DrawSync(s32 mode)
{
    Gpu_Update();
    return 0;
}

u32 DrawSyncCallback(void (*func)(void))
{
    g_drawnHandler = func;
    return 0;
}

DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h)
{
    DISPENV new = {{x, y, w, h}};

    *env = new;
    return env;
}

/* Shows the picture that the game has finished. */
DISPENV *PutDispEnv(DISPENV *env)
{
    /* The picture may already be on its way. */
    if (g_waiting != 0 && env->disp.y == g_waitingArea.disp.y && !env->isrgb24) {
        return env;
    }
    if (g_inBetween && env->disp.y == g_shown.disp.y && env->disp.x == g_shown.disp.x &&
        env->isrgb24 == g_shown.isrgb24 && !g_shownChanged && !g_showsBetween) {
        return env;
    }
    g_waiting = 0;
    g_shown = *env;
    ShowAgain();
    return env;
}

DRAWENV *PutDrawEnv(DRAWENV *env)
{
    g_state.clipLeft = env->clip.x;
    g_state.clipTop = env->clip.y;
    g_state.clipRight = env->clip.x + env->clip.w - 1;
    g_state.clipBottom = env->clip.y + env->clip.h - 1;
    UpdateClip();
    g_state.offsetX = env->ofs[0];
    g_state.offsetY = env->ofs[1];
    g_state.page = (env->tpage & PAGE_BITS) | (env->dtd ? PAGE_DITHER : 0);
    /* The game never sets a texture window here, nor a colour to clear the frame with. */
    g_state.windowMaskU = g_state.windowMaskV = g_state.windowU = g_state.windowV = 0;
    if (env->tw.w != 0 || env->tw.h != 0 || env->isbg) {
        PORT_TODO();
    }
    return env;
}

/* 0 starts the chip anew, with nothing on the screen. The game's other mode only stops drawing. */
s32 ResetGraph(s32 mode)
{
    if (mode == 0) {
        SetDispMask(0);
    }
    return 0;
}

void SetDispMask(s32 mask)
{
    g_isShowing = mask;
    g_shownChanged = 1;
}

/* Is the area in the picture memory? One that isn't is a mistake somewhere before. */
static s32 CheckArea(const char *function, s32 x, s32 y, s32 width, s32 height)
{
    if (width == 0 || height == 0) {
        return 0;
    }
    if (x < 0 || y < 0 || width < 0 || height < 0 || x + width > VRAM_WIDTH ||
        y + height > VRAM_HEIGHT) {
        Port_Log("%s: no such area: %d, %d, size %d, %d", function, x, y, width, height);
        return 0;
    }
    /* What is on the screen can change without another call of PutDispEnv. */
    if (x < g_shown.disp.x + g_shown.disp.w && x + width > g_shown.disp.x &&
        y < g_shown.disp.y + g_shown.disp.h && y + height > g_shown.disp.y) {
        g_shownChanged = 1;
    }
    return Host_HasWindow();
}

s32 ClearImage(RECT *rect, u8 r, u8 g, u8 b)
{
    if (CheckArea(__func__, rect->x, rect->y, rect->w, rect->h)) {
        Render_Fill(rect->x, rect->y, rect->w, rect->h, r >> 3 | (g >> 3) << 5 | (b >> 3) << 10);
    }
    return 0;
}

s32 LoadImage(RECT *rect, u32 *p)
{
    if (CheckArea(__func__, rect->x, rect->y, rect->w, rect->h)) {
        Render_Load(rect->x, rect->y, rect->w, rect->h, (const u16 *)p);
    }
    return 0;
}

/* The game copies only from one frame to the other. */
s32 MoveImage(RECT *rect, s32 x, s32 y)
{
    if (CheckArea(__func__, x, y, rect->w, rect->h)) {
        Render_Move(rect->x, rect->y, rect->w, rect->h, x, y);
    }
    return 0;
}
