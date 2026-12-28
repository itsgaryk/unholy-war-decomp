/*
 * The settings file: lines of "name = value", where # starts a comment line. All settings and their
 * defaults are in the table below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "settings.h"

typedef struct {
    const char *name;
    const char *initial;
    const char *comment; /* written above it, or NULL */
    char value[SETTING_SIZE]; /* empty: the initial one */
} Setting;

static Setting g_settings[] = {
    {"disc", "", "Your disc image (.cue, .bin or .iso). Empty: the game asks for it."},
    {"fullscreen", "0", "1 starts in full screen. F11 or Alt+Enter switches while the game runs."},
    {"window_width", "960", "The window's size, when it isn't full screen."},
    {"window_height", "720", NULL},
    {"frame_rate", "60",
     "60 adds a picture between each two of the game, for smoother movement. 30 is as on the console.\n"
     "# The game's speed is the same."},
    {"volume", "100", "0 (silent) to 100"},
    {"key_up", "Up",
     "The keys of controller 1, by their names on a US keyboard. They go by the place of the key,\n"
     "# so another layout needs no change. Two keys for one button are separated by a comma."},
    {"key_down", "Down", NULL},
    {"key_left", "Left", NULL},
    {"key_right", "Right", NULL},
    {"key_cross", "Z", NULL},
    {"key_circle", "X", NULL},
    {"key_square", "A", NULL},
    {"key_triangle", "S", NULL},
    {"key_l1", "Q", NULL},
    {"key_r1", "W", NULL},
    {"key_l2", "1", NULL},
    {"key_r2", "2", NULL},
    {"key_start", "Return, Keypad Enter", NULL},
    {"key_select", "Backspace, Right Shift", NULL},
};

#define SETTING_COUNT (sizeof(g_settings) / sizeof(g_settings[0]))

static char g_path[SETTING_SIZE]; /* empty: not loaded, so nothing is saved */

static Setting *Find(const char *name)
{
    u32 i;

    for (i = 0; i < SETTING_COUNT; i++) {
        if (strcmp(g_settings[i].name, name) == 0) {
            return &g_settings[i];
        }
    }
    return NULL;
}

const char *Settings_Get(const char *name)
{
    Setting *setting = Find(name);

    if (setting == NULL) {
        return "";
    }
    return setting->value[0] != 0 ? setting->value : setting->initial;
}

s32 Settings_GetNumber(const char *name, s32 least, s32 most)
{
    const char *value = Settings_Get(name);
    char *end;
    long number = strtol(value, &end, 10);

    if (end == value || *end != 0 || number < least || number > most) {
        Port_Log("settings: %s should be a number from %d to %d, not \"%s\"", name, (int)least,
                 (int)most, value);
        number = strtol(Find(name)->initial, NULL, 10);
    }
    return number;
}

void Settings_Set(const char *name, const char *value)
{
    Setting *setting = Find(name);

    if (setting != NULL) {
        snprintf(setting->value, sizeof(setting->value), "%s", value);
    }
}

static void FindFile(void)
{
    const char *given = getenv("UNHOLY_WAR_SETTINGS");
    char program[SETTING_SIZE];
    char *end;
    s32 length;

    if (given != NULL) {
        snprintf(g_path, sizeof(g_path), "%s", given);
        return;
    }
#ifdef _WIN32
    length = GetModuleFileNameA(NULL, program, sizeof(program));
#else
    length = readlink("/proc/self/exe", program, sizeof(program));
#endif
    if (length <= 0 || length >= (s32)sizeof(program)) {
        length = 0;
    }
    program[length] = 0;
    for (end = program + length; end > program && end[-1] != '/' && end[-1] != '\\'; end--) {
    }
    *end = 0;
    snprintf(g_path, sizeof(g_path), "%.*sunholy-war.ini", (int)(sizeof(g_path) - 16), program);
}

/* Takes away the spaces and line ends around a text. */
static char *Trim(char *text)
{
    char *end = text + strlen(text);

    while (end > text && strchr(" \t\r\n", end[-1]) != NULL) {
        *--end = 0;
    }
    return text + strspn(text, " \t");
}

void Settings_Load(void)
{
    char line[SETTING_SIZE + 64];
    FILE *file;
    s32 first = 1;

    FindFile();
    file = fopen(g_path, "r");
    if (file == NULL) {
        Settings_Save();
        return;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char *name = line;
        char *value;

        /* Notepad may put a byte order mark in front. */
        if (first && strncmp(name, "\xEF\xBB\xBF", 3) == 0) {
            name += 3;
        }
        first = 0;
        name = Trim(name);
        if (*name == 0 || *name == '#') {
            continue;
        }
        value = strchr(name, '=');
        if (value != NULL) {
            *value++ = 0;
            name = Trim(name);
        }
        if (value == NULL || Find(name) == NULL) {
            Port_Log("settings: don't know what \"%s\" means", name);
            continue;
        }
        Settings_Set(name, Trim(value));
    }
    fclose(file);
}

void Settings_Save(void)
{
    FILE *file;
    u32 i;

    if (g_path[0] == 0) {
        return;
    }
    file = fopen(g_path, "w");
    if (file == NULL) {
        Port_Log("can't write %s: the settings are not kept", g_path);
        return;
    }
    fprintf(file, "# The Unholy War. Delete this file to get the defaults back.\n");
    for (i = 0; i < SETTING_COUNT; i++) {
        if (g_settings[i].comment != NULL) {
            fprintf(file, "\n# %s\n", g_settings[i].comment);
        }
        fprintf(file, "%s = %s\n", g_settings[i].name, Settings_Get(g_settings[i].name));
    }
    fclose(file);
}
