#ifndef RENDERER_H
#define RENDERER_H

/*
 * Between draw_list.c, which reads the game's drawing packets, and render_gl.c, which draws. Without
 * a window (--headless) nothing here is called.
 */

#include "port.h"

void Render_Open(void); /* after Host_Open */

/* Shows the part of the picture memory that the game has on the screen. */
void Render_Show(s32 x, s32 y, s32 width, s32 height);

#endif
