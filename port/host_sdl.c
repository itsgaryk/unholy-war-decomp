/* host.h with SDL 3. DECOMP-301 owns this file with platform.c and disc.c. */
#include <SDL3/SDL.h>

#include "host.h"
#include "pad.h"
#include "settings.h"

/* The buttons that pad.h has no name for */
#define PAD_L2 0x1
#define PAD_R2 0x2
#define PAD_L1 0x4
#define PAD_R1 0x8
#define PAD_SELECT 0x100
#define PAD_L3 0x200
#define PAD_R3 0x400
#define PAD_START 0x800

#define MOST_KEYS 32

static SDL_Window *g_window;
static SDL_GLContext g_glContext;
static SDL_AudioStream *g_sound;
static SDL_Gamepad *g_gamepads[2];
static u64 g_lastPoll;
static s32 g_enterTaken; /* Alt+Enter is for the window, until Enter is let go */

/*
 * The keys, by their place on the keyboard, so that they are the same with any layout. They are
 * controller 1, together with the first gamepad. ReadKeys takes them from the settings.
 */
static struct {
    SDL_Scancode key;
    u16 button;
} g_keys[MOST_KEYS];

static u32 g_keyCount;

static const struct {
    const char *setting;
    u16 button;
} g_keySettings[] = {
    {"key_up", PAD_UP},           {"key_down", PAD_DOWN},     {"key_left", PAD_LEFT},
    {"key_right", PAD_RIGHT},     {"key_cross", PAD_CROSS},   {"key_circle", PAD_CIRCLE},
    {"key_square", PAD_SQUARE},   {"key_triangle", PAD_TRIANGLE},
    {"key_l1", PAD_L1},           {"key_r1", PAD_R1},         {"key_l2", PAD_L2},
    {"key_r2", PAD_R2},           {"key_start", PAD_START},   {"key_select", PAD_SELECT},
};

static void ReadKeys(void)
{
    u32 i;

    g_keyCount = 0;
    for (i = 0; i < SDL_arraysize(g_keySettings); i++) {
        char names[SETTING_SIZE];
        char *rest = names;
        char *name;

        SDL_strlcpy(names, Settings_Get(g_keySettings[i].setting), sizeof(names));
        while ((name = SDL_strtok_r(NULL, ",", &rest)) != NULL && g_keyCount < MOST_KEYS) {
            SDL_Scancode key;
            char *end;

            while (*name == ' ') {
                name++;
            }
            for (end = name + SDL_strlen(name); end > name && end[-1] == ' '; end--) {
                end[-1] = 0;
            }
            key = SDL_GetScancodeFromName(name);
            if (key == SDL_SCANCODE_UNKNOWN) {
                Port_Log("settings: %s: there is no key \"%s\"", g_keySettings[i].setting, name);
                continue;
            }
            g_keys[g_keyCount].key = key;
            g_keys[g_keyCount].button = g_keySettings[i].button;
            g_keyCount++;
        }
    }
}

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
    g_window = SDL_CreateWindow("The Unholy War",
                                Settings_GetNumber("window_width", 320, 16384),
                                Settings_GetNumber("window_height", 240, 16384),
                                SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (g_window == NULL || (g_glContext = SDL_GL_CreateContext(g_window)) == NULL) {
        Port_Fail("Can't open a window with OpenGL 3.3: %s", SDL_GetError());
    }
    SDL_GL_SetSwapInterval(0); /* the game keeps its own time */
    ReadKeys();
    if (Settings_GetNumber("fullscreen", 0, 1)) {
        ToggleFullscreen();
    }

    /* The game can be played without sound, so that is not an error. */
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        g_sound = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    }
    if (g_sound != NULL) {
        SDL_SetAudioStreamGain(g_sound, Settings_GetNumber("volume", 0, 100) / 100.0f);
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

/* What the file dialog has answered. It may answer from another thread. */
typedef struct {
    char *path;
    u32 size;
    SDL_AtomicInt done;
} Choice;

static void SDLCALL TakeChoice(void *data, const char *const *files, int filter)
{
    Choice *choice = data;

    if (files == NULL) {
        Port_Log("can't ask for the disc image: %s", SDL_GetError());
    } else if (files[0] != NULL) {
        SDL_strlcpy(choice->path, files[0], choice->size);
    }
    SDL_SetAtomicInt(&choice->done, 1);
}

s32 Host_ChooseDisc(char *path, u32 size)
{
    static const SDL_DialogFileFilter filters[] = {
        {"Disc images (.cue, .bin, .iso)", "cue;bin;iso"},
        {"All files", "*"},
    };
    static Choice choice;

    path[0] = 0;
    choice.path = path;
    choice.size = size;
    SDL_SetAtomicInt(&choice.done, 0);
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return 0;
    }
    SDL_ShowOpenFileDialog(TakeChoice, &choice, NULL, filters, SDL_arraysize(filters), NULL, false);
    while (!SDL_GetAtomicInt(&choice.done)) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    return path[0] != 0;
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

        for (i = 0; i < g_keyCount; i++) {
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
