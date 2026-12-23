#ifndef HOST_H
#define HOST_H

/*
 * The system: window, controllers, sound output and clock. host_sdl.c does it with SDL 3 and
 * host_none.c without anything, for tests. Only these files and render_gl.c know about SDL.
 */

#include "port.h"

#define HOST_SOUND_RATE 44100

void Host_Open(void); /* also with --headless, where only the clock works */
void Host_Close(void);
void Host_ShowError(const char *message);

/* Handles what has happened to the window. Ends the program when the player closed it. */
void Host_PollEvents(void);

u64 Host_GetTime(void); /* microseconds */
void Host_Sleep(u32 microseconds);

/* The buttons held on controller 0 or 1, as bits like in GetPadButtons, or -1 without a controller. */
s32 Host_GetButtons(s32 port);

/* The window for render_gl.c, which has an OpenGL 3.3 core context. */
s32 Host_HasWindow(void);
void Host_GetWindowSize(s32 *width, s32 *height);
void *Host_GetGlFunction(const char *name);
void Host_ShowFrame(void);

/* Sound: pairs of samples to play after those that still wait, and how many pairs do. */
void Host_QueueSound(const s16 *samples, s32 count);
s32 Host_GetQueuedSound(void);

#endif
