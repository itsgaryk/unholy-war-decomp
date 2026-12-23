/*
 * host.h for the comparison: no window, and buttons from a file or by chance. The port asks for each
 * controller once in every blank (60 times a second), so the count of blanks tells the time.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "reference.h"

#define MAX_STEPS 4096

static const struct {
    const char *name;
    u16 bit;
} g_buttons[] = {
    {"l2", 0x1}, {"r2", 0x2}, {"l1", 0x4}, {"r1", 0x8}, {"triangle", 0x10}, {"circle", 0x20}, {"cross", 0x40},
    {"square", 0x80}, {"select", 0x100}, {"l3", 0x200}, {"r3", 0x400}, {"start", 0x800}, {"up", 0x1000},
    {"right", 0x2000}, {"down", 0x4000}, {"left", 0x8000},
};

/* What is held from a blank on */
typedef struct {
    u32 blank;
    s32 port;
    u16 buttons;
} Step;

static Step g_steps[MAX_STEPS];
static s32 g_stepCount;
static u32 g_blanks[2]; /* so far, for each controller */
static u16 g_held[2];

static s32 g_isRandom;
static s32 g_goesOn; /* no triangle and no start, which lead back to the menu */
static u32 g_randomState[2];
static u32 g_randomUntil[2]; /* the blank of the next change */

/* Each line of the file: <blank> <controller, 1 or 2> [names of the buttons held from then on] */
void Script_Load(const char *path)
{
    FILE *file = fopen(path, "r");
    char line[256];

    if (file == NULL) {
        Reference_Fail("can't open %s", path);
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char *word = strtok(line, " \t\r\n");
        Step *step = &g_steps[g_stepCount];
        u32 i;

        if (word == NULL || word[0] == '#') {
            continue;
        }
        if (g_stepCount == MAX_STEPS) {
            Reference_Fail("too many lines in %s", path);
        }
        step->blank = strtoul(word, NULL, 10);
        word = strtok(NULL, " \t\r\n");
        step->port = word != NULL ? atoi(word) - 1 : -1;
        if (step->port != 0 && step->port != 1) {
            Reference_Fail("%s: controller 1 or 2 must follow the blank %u", path, step->blank);
        }
        while ((word = strtok(NULL, " \t\r\n")) != NULL) {
            for (i = 0; i < sizeof(g_buttons) / sizeof(g_buttons[0]); i++) {
                if (strcmp(word, g_buttons[i].name) == 0) {
                    step->buttons |= g_buttons[i].bit;
                    break;
                }
            }
            if (i == sizeof(g_buttons) / sizeof(g_buttons[0])) {
                Reference_Fail("%s: there is no button %s", path, word);
            }
        }
        g_stepCount++;
    }
    fclose(file);
}

void Script_SetRandom(u32 seed)
{
    g_isRandom = 1;
    g_goesOn = seed & 1;
    g_randomState[0] = seed * 2 + 1;
    g_randomState[1] = seed * 0x10001 + 0x5678;
}

static u32 GetRandom(s32 port, u32 limit)
{
    g_randomState[port] = g_randomState[port] * 1103515245 + 12345;
    return (g_randomState[port] >> 16) % limit;
}

/* Holds a direction and one other button, or nothing, for up to half a second. Start is rare, as it
 * stops the fight. */
static void ChooseButtons(s32 port, u32 blank)
{
    static const u16 directions[] = {0, 0x1000, 0x2000, 0x4000, 0x8000, 0x3000, 0x6000, 0xC000, 0x9000};
    static const u16 others[] = {0, 0, 0x40, 0x40, 0x80, 0x20, 0x10, 0x1, 0x2, 0x4, 0x8};

    if (blank < g_randomUntil[port]) {
        return;
    }
    if (g_held[port] != 0 && GetRandom(port, 2) == 0) {
        g_held[port] = 0;
    } else {
        g_held[port] = directions[GetRandom(port, 9)] | others[GetRandom(port, 11)];
        if (GetRandom(port, 40) == 0) {
            g_held[port] = 0x800;
        }
        if (g_goesOn) {
            g_held[port] &= ~(0x10 | 0x800);
        }
    }
    g_randomUntil[port] = blank + 2 + GetRandom(port, 30);
}

s32 Host_GetPad(s32 port, HostPad *pad)
{
    u32 blank = g_blanks[port]++;
    s32 i;

    for (i = 0; i < g_stepCount; i++) {
        if (g_steps[i].port == port && g_steps[i].blank == blank) {
            g_held[port] = g_steps[i].buttons;
            g_isRandom = 0;
        }
    }
    if (g_isRandom) {
        ChooseButtons(port, blank);
    }
    pad->analog = 0;
    pad->buttons = g_held[port];
    return 1;
}

void Host_PollEvents(void)
{
    Reference_Sync();
}

void Host_Open(void)
{
}

void Host_Close(void)
{
}

s32 Host_ChooseDisc(char *path, u32 size)
{
    return 0;
}

void Host_ShowError(const char *message)
{
}

u64 Host_GetTime(void)
{
    return 0; /* the clock is always the fixed one */
}

void Host_Sleep(u32 microseconds)
{
}

s32 Host_HasWindow(void)
{
    return 0;
}

void Host_GetWindowSize(s32 *width, s32 *height)
{
    *width = *height = 0;
}

void *Host_GetGlFunction(const char *name)
{
    return NULL;
}

void Host_ShowFrame(void)
{
}

void Host_QueueSound(const s16 *samples, s32 count)
{
}

s32 Host_GetQueuedSound(void)
{
    return 0;
}
