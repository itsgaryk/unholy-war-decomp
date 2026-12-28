/*
 * The program: reads the command line, gets the memory and the disc ready and calls the game's main.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "port.h"
#include "host.h"
#include "disc.h"
#include "in_between.h"
#include "renderer.h"
#include "settings.h"

int GameMain(int argc, s32 *argv); /* main in src/cerberus/main_loop.c, renamed by CMakeLists.txt */
s32 RunSelfTest(void);
s32 RunDrawTest(void); /* render_test.c */

Options g_options;

void Port_Log(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void Port_Fail(const char *format, ...)
{
    char message[1024];
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    fprintf(stderr, "%s\n", message);
    if (!g_options.headless) {
        Host_ShowError(message);
    }
    exit(1);
}

void Port_Exit(void)
{
    Host_Close();
    exit(0);
}

static const char g_usage[] =
    "usage: unholy-war [options] <disc image: .cue, .bin or .iso>\n"
    "  --headless      no window and no sound\n"
    "  --fixed-clock   time moves by fixed steps, so that each run is the same\n"
    "  --stop-after N  end after N ticks (128 a second)\n"
    "  --write-sound F write the sound to the .wav file F\n"
    "  --no-movies     leave the movies out\n"
    "  --choose-disc   ask for the disc image again\n"
    "  --show-rate     say each second how many turns the game made and how many pictures were shown\n"
    "  --verbose       say which library functions are not done yet\n"
    "  --self-test     check the program without a disc\n"
    "  --draw-test     check the drawing, in a window but without a disc\n";

static s32 CanRead(const char *path)
{
    FILE *file = fopen(path, "rb");

    if (file != NULL) {
        fclose(file);
    }
    return file != NULL;
}

/* Ends with a clear message for the kinds of files that players often have instead of an image. */
static void CheckFileKind(const char *path)
{
    static const char *const kinds[] = {".zip", ".rar", ".7z", ".chd", ".pbp", ".ecm"};
    const char *dot = strrchr(path, '.');
    u32 i;

    for (i = 0; dot != NULL && i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        if (strcasecmp(dot, kinds[i]) == 0) {
            Port_Fail("%s\n\nThe game can't read %s files. Unpack or convert it to .cue and .bin files "
                      "first.", path, kinds[i]);
        }
    }
}

/*
 * The disc image: the one on the command line, or else the one of last time, or else the player is
 * asked.
 */
static const char *FindDisc(s32 ask)
{
    static char chosen[SETTING_SIZE];
    const char *saved = Settings_Get("disc");

    if (g_options.disc != NULL) {
        return g_options.disc;
    }
    if (!ask && saved[0] != 0 && CanRead(saved)) {
        return saved;
    }
    if (!g_options.headless) {
        Port_Log("choose your disc image of The Unholy War (.cue, .bin or .iso)");
        if (Host_ChooseDisc(chosen, sizeof(chosen))) {
            return chosen;
        }
    }
    fputs(g_usage, stderr);
    Port_Fail("The Unholy War needs your own disc image of the game, American version "
              "(SLUS-00676).\n\nStart the game again and choose its .cue file. The .bin file must be "
              "in the same folder.");
}

/* Keeps the disc image for the next start. */
static void KeepDisc(const char *path)
{
    char full[SETTING_SIZE];

#ifdef _WIN32
    if (_fullpath(full, path, sizeof(full)) == NULL) {
        return;
    }
#else
    char *real = realpath(path, NULL);

    if (real == NULL) {
        return;
    }
    snprintf(full, sizeof(full), "%s", real);
    free(real);
#endif
    if (strcmp(full, Settings_Get("disc")) != 0) {
        Settings_Set("disc", full);
        Settings_Save();
    }
}

int main(int argc, char **argv)
{
    /* The boot program starts the game with these. The first is 0 only the first time, when the game
     * shows its movies before the title. */
    s32 args[2] = {0, 60};
    s32 selfTest = 0;
    s32 drawTest = 0;
    s32 chooseDisc = 0;
    s32 i;

    setvbuf(stdout, NULL, _IONBF, 0);
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--headless") == 0) {
            g_options.headless = 1;
        } else if (strcmp(argv[i], "--fixed-clock") == 0) {
            g_options.fixedClock = 1;
        } else if (strcmp(argv[i], "--stop-after") == 0 && i + 1 < argc) {
            g_options.stopAfter = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--write-sound") == 0 && i + 1 < argc) {
            g_options.writeSound = argv[++i];
        } else if (strcmp(argv[i], "--no-movies") == 0) {
            g_options.noMovies = 1;
        } else if (strcmp(argv[i], "--choose-disc") == 0) {
            chooseDisc = 1;
        } else if (strcmp(argv[i], "--help") == 0) {
            fputs(g_usage, stdout);
            return 0;
        } else if (strcmp(argv[i], "--verbose") == 0) {
            g_options.verbose = 1;
        } else if (strcmp(argv[i], "--show-rate") == 0) {
            g_options.showRate = 1;
        } else if (strcmp(argv[i], "--self-test") == 0) {
            selfTest = 1;
        } else if (strcmp(argv[i], "--draw-test") == 0) {
            drawTest = 1;
        } else if (argv[i][0] != '-' && g_options.disc == NULL) {
            g_options.disc = argv[i];
        } else {
            fputs(g_usage, stderr);
            return 2;
        }
    }
    Memory_Reserve();
    if (selfTest) {
        return RunSelfTest();
    }
    if (drawTest) {
        Host_Open();
        if (!Host_HasWindow()) {
            Port_Fail("The drawing can't be checked without a window.");
        }
        Render_Open();
        return RunDrawTest();
    }
    if (!g_options.headless) {
        Settings_Load();
    }
    g_options.disc = FindDisc(chooseDisc);
    CheckFileKind(g_options.disc);
    Disc_Open(g_options.disc);
    Host_Open();
    if (Host_HasWindow()) {
        Render_Open();
        g_inBetween = Settings_GetNumber("frame_rate", 30, 60) > 30;
    }
    while (1) {
        Memory_LoadGame();
        if (!g_options.headless) {
            KeepDisc(g_options.disc); /* only now, when it has proved to be the game */
        }
        GameMain(2, args);
        args[0] = 1;
    }
}
