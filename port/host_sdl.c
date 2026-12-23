/* host.h with SDL 3. DECOMP-301 owns this file with platform.c and disc.c. */
#include <SDL3/SDL.h>

#include "host.h"
#include "pad.h"

/* The buttons that pad.h has no name for */
#define PAD_L2 0x1
#define PAD_R2 0x2
#define PAD_L1 0x4
#define PAD_R1 0x8
#define PAD_SELECT 0x100
#define PAD_L3 0x200
#define PAD_R3 0x400
#define PAD_START 0x800

#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 720

static SDL_Window *g_window;
static SDL_GLContext g_glContext;
static SDL_AudioStream *g_sound;
static SDL_Gamepad *g_gamepads[2];
static u64 g_lastPoll;
static s32 g_enterTaken; /* Alt+Enter is for the window, until Enter is let go */

/*
 * The keys, by their place on the keyboard, so that they are the same with any layout. They are
 * controller 1, together with the first gamepad.
 */
static const struct {
    SDL_Scancode key;
    u16 button;
} g_keys[] = {
    {SDL_SCANCODE_UP, PAD_UP},
    {SDL_SCANCODE_DOWN, PAD_DOWN},
    {SDL_SCANCODE_LEFT, PAD_LEFT},
    {SDL_SCANCODE_RIGHT, PAD_RIGHT},
    {SDL_SCANCODE_Z, PAD_CROSS},
    {SDL_SCANCODE_X, PAD_CIRCLE},
    {SDL_SCANCODE_A, PAD_SQUARE},
    {SDL_SCANCODE_S, PAD_TRIANGLE},
    {SDL_SCANCODE_Q, PAD_L1},
    {SDL_SCANCODE_W, PAD_R1},
    {SDL_SCANCODE_1, PAD_L2},
    {SDL_SCANCODE_2, PAD_R2},
    {SDL_SCANCODE_RETURN, PAD_START},
    {SDL_SCANCODE_KP_ENTER, PAD_START},
    {SDL_SCANCODE_BACKSPACE, PAD_SELECT},
    {SDL_SCANCODE_RSHIFT, PAD_SELECT},
};

static const struct {
    SDL_GamepadButton from;
    u16 button;
} g_gamepadButtons[] = {
    {SDL_GAMEPAD_BUTTON_DPAD_UP, PAD_UP},
    {SDL_GAMEPAD_BUTTON_DPAD_DOWN, PAD_DOWN},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, PAD_LEFT},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, PAD_RIGHT},
    {SDL_GAMEPAD_BUTTON_SOUTH, PAD_CROSS},
    {SDL_GAMEPAD_BUTTON_EAST, PAD_CIRCLE},
    {SDL_GAMEPAD_BUTTON_WEST, PAD_SQUARE},
    {SDL_GAMEPAD_BUTTON_NORTH, PAD_TRIANGLE},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, PAD_L1},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PAD_R1},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, PAD_L3},
    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, PAD_R3},
    {SDL_GAMEPAD_BUTTON_START, PAD_START},
    {SDL_GAMEPAD_BUTTON_BACK, PAD_SELECT},
};

/* A gamepad takes the first free place and keeps it until it is unplugged. */
static void AddGamepad(SDL_JoystickID id)
{
    s32 port;

    for (port = 0; port < 2; port++) {
        if (g_gamepads[port] != NULL && SDL_GetGamepadID(g_gamepads[port]) == id) {
            return;
        }
    }
    for (port = 0; port < 2; port++) {
        if (g_gamepads[port] == NULL) {
            g_gamepads[port] = SDL_OpenGamepad(id);
            if (g_gamepads[port] != NULL) {
                Port_Log("controller %d: %s", port + 1, SDL_GetGamepadName(g_gamepads[port]));
            }
            return;
        }
    }
}

static void RemoveGamepad(SDL_JoystickID id)
{
    SDL_JoystickID *ids;
    s32 count;
    s32 port;
    s32 i;

    for (port = 0; port < 2; port++) {
        if (g_gamepads[port] != NULL && SDL_GetGamepadID(g_gamepads[port]) == id) {
            SDL_CloseGamepad(g_gamepads[port]);
            g_gamepads[port] = NULL;
            Port_Log("controller %d unplugged", port + 1);
        }
    }
    /* A third one that was waiting can take its place. */
    ids = SDL_GetGamepads(&count);
    for (i = 0; ids != NULL && i < count; i++) {
        if (ids[i] != id) {
            AddGamepad(ids[i]);
        }
    }
    SDL_free(ids);
}

static void ToggleFullscreen(void)
{
    if (SDL_GetWindowFlags(g_window) & SDL_WINDOW_FULLSCREEN) {
        SDL_SetWindowFullscreen(g_window, false);
        SDL_ShowCursor();
    } else {
        SDL_SetWindowFullscreen(g_window, true);
        SDL_HideCursor();
    }
}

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
    /* The game asks far more often than the system has news. */
    if (SDL_GetTicksNS() - g_lastPoll < 1000000) {
        return;
    }
    g_lastPoll = SDL_GetTicksNS();
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            Port_Exit();
        case SDL_EVENT_GAMEPAD_ADDED:
            AddGamepad(event.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            RemoveGamepad(event.gdevice.which);
            break;
        case SDL_EVENT_KEY_DOWN:
            if (event.key.repeat) {
                break;
            }
            if (event.key.scancode == SDL_SCANCODE_RETURN && (event.key.mod & SDL_KMOD_ALT)) {
                g_enterTaken = 1;
                ToggleFullscreen();
            } else if (event.key.scancode == SDL_SCANCODE_F11) {
                ToggleFullscreen();
            }
            break;
        case SDL_EVENT_KEY_UP:
            if (event.key.scancode == SDL_SCANCODE_RETURN) {
                g_enterTaken = 0;
            }
            break;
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

/* 0 to 0xFF from SDL's -0x8000 to 0x7FFF */
static u8 StickByte(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)
{
    return (SDL_GetGamepadAxis(gamepad, axis) + 0x8000) >> 8;
}

s32 Host_GetPad(s32 port, HostPad *pad)
{
    SDL_Gamepad *gamepad = g_gamepads[port];
    u32 i;

    pad->buttons = 0;
    pad->analog = gamepad != NULL;
    if (port == 0 && g_window != NULL) {
        const bool *held = SDL_GetKeyboardState(NULL);

        for (i = 0; i < SDL_arraysize(g_keys); i++) {
            if (held[g_keys[i].key] && !(g_enterTaken && g_keys[i].key == SDL_SCANCODE_RETURN)) {
                pad->buttons |= g_keys[i].button;
            }
        }
    }
    if (gamepad == NULL) {
        return port == 0; /* the keyboard */
    }
    for (i = 0; i < SDL_arraysize(g_gamepadButtons); i++) {
        if (SDL_GetGamepadButton(gamepad, g_gamepadButtons[i].from)) {
            pad->buttons |= g_gamepadButtons[i].button;
        }
    }
    /* The triggers are buttons on the console: held from a quarter of the way. */
    if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 0x2000) {
        pad->buttons |= PAD_L2;
    }
    if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 0x2000) {
        pad->buttons |= PAD_R2;
    }
    pad->rightX = StickByte(gamepad, SDL_GAMEPAD_AXIS_RIGHTX);
    pad->rightY = StickByte(gamepad, SDL_GAMEPAD_AXIS_RIGHTY);
    pad->leftX = StickByte(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
    pad->leftY = StickByte(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
    return 1;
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
