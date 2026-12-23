/* host.h with SDL 3. DECOMP-301 owns this file with platform.c and disc.c. */
#include <SDL3/SDL.h>

#include "host.h"

#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 720

static SDL_Window *g_window;
static SDL_GLContext g_glContext;
static SDL_AudioStream *g_sound;

void Host_Open(void)
{
    const SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, HOST_SOUND_RATE};

    if (g_options.headless) {
        return;
    }
    SDL_SetAppMetadata("The Unholy War", NULL, NULL);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        Port_Fail("Can't start the window system: %s", SDL_GetError());
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    g_window = SDL_CreateWindow("The Unholy War", WINDOW_WIDTH, WINDOW_HEIGHT,
                                SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (g_window == NULL || (g_glContext = SDL_GL_CreateContext(g_window)) == NULL) {
        Port_Fail("Can't open a window with OpenGL 3.3: %s", SDL_GetError());
    }
    SDL_GL_SetSwapInterval(0); /* the game keeps its own time */

    /* The game can be played without sound, so that is not an error. */
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        g_sound = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    }
    if (g_sound != NULL) {
        SDL_ResumeAudioStreamDevice(g_sound);
    } else {
        Port_Log("no sound: %s", SDL_GetError());
    }
}

void Host_Close(void)
{
    SDL_Quit();
}

void Host_ShowError(const char *message)
{
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Unholy War", message, g_window);
}

void Host_PollEvents(void)
{
    SDL_Event event;

    if (g_window == NULL) {
        return;
    }
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            Port_Exit();
        }
    }
}

u64 Host_GetTime(void)
{
    return SDL_GetTicksNS() / 1000;
}

void Host_Sleep(u32 microseconds)
{
    SDL_DelayNS((u64)microseconds * 1000);
}

/* No keys yet: a controller on which nothing is held. */
s32 Host_GetButtons(s32 port)
{
    return port == 0 ? 0 : -1;
}

s32 Host_HasWindow(void)
{
    return g_window != NULL;
}

void Host_GetWindowSize(s32 *width, s32 *height)
{
    SDL_GetWindowSizeInPixels(g_window, width, height);
}

void *Host_GetGlFunction(const char *name)
{
    return (void *)SDL_GL_GetProcAddress(name);
}

void Host_ShowFrame(void)
{
    SDL_GL_SwapWindow(g_window);
}

void Host_QueueSound(const s16 *samples, s32 count)
{
    if (g_sound != NULL) {
        SDL_PutAudioStreamData(g_sound, samples, count * 2 * sizeof(s16));
    }
}

s32 Host_GetQueuedSound(void)
{
    return g_sound != NULL ? SDL_GetAudioStreamQueued(g_sound) / (2 * sizeof(s16)) : 0;
}
