#ifndef RENDERER_H
#define RENDERER_H

/*
 * Between draw_list.c, which reads the game's drawing packets, and render_gl.c, which draws.
 * Without a window (--headless) nothing here is called.
 *
 * The console's picture memory has 1024 x 512 pixels of 16 bits. Here it is in two parts.
 * Textures, palettes and movies stay as the game loads them. The part that the game draws into,
 * with its two frames one below the other, is a picture of its own with more pixels, so that edges
 * are sharp at the window's size. An image that the game loads into that part goes to both.
 * Nothing goes from the picture back to the textures, as the game never uses a drawn frame as one.
 */

#include "port.h"

#define VRAM_WIDTH 1024
#define VRAM_HEIGHT 512

/* The part that is drawn into, from 0, 0 on */
#define PICTURE_WIDTH 320
#define PICTURE_HEIGHT 480

/* How a triangle is drawn */
#define DRAW_TEXTURED 1
#define DRAW_UNLIT 2   /* the texture's own colours */
#define DRAW_BLENDED 4 /* half-transparent; in a texture only colours with the top bit set */
#define DRAW_DITHERED 8
#define DRAW_COPY 16   /* render_gl.c only: u and v are a place in the picture memory */

/* Places are in the console's pixels, colours and texture places in its units. */
typedef struct {
    float x, y;
    float u, v;
    u8 r, g, b;
    u8 flags;
    u16 page; /* as in a packet: place, blend mode and colour depth of the texture */
    u16 clut;
    u8 minU, minV, maxU, maxV;                   /* the texture's part that may be seen */
    u8 windowMaskU, windowMaskV, windowU, windowV; /* these bits of u and v are always as given */
} RenderVertex;

#define GET_BLEND_MODE(page) (((page) >> 5) & 3)
#define BLEND_SUBTRACT 2

void Render_Open(void); /* after Host_Open */

/* The part that the following triangles may change */
void Render_SetClip(s32 x, s32 y, s32 width, s32 height);

/* Draws a triangle, or two that don't overlap (count is 3 or 6). */
void Render_AddTriangles(const RenderVertex *vertices, s32 count);

/* These ignore the clip. */
void Render_Fill(s32 x, s32 y, s32 width, s32 height, u16 color);
void Render_Load(s32 x, s32 y, s32 width, s32 height, const u16 *pixels);
void Render_Move(s32 x, s32 y, s32 width, s32 height, s32 toX, s32 toY); /* within the picture */

/* What is drawn between these two goes to a second picture, which starts as a copy of the first one's part
 * inside the clip. */
void Render_StartBetween(void);
void Render_EndBetween(void);

/* Shows a part of the picture memory in the window, or of the second picture. With rgb24 it holds colours
 * of three bytes. */
void Render_Show(s32 x, s32 y, s32 width, s32 height, s32 rgb24, s32 between);
void Render_ShowNothing(void);

/* One of the console's pixels of the picture, for tests */
u16 Render_GetPixel(s32 x, s32 y);

#endif
