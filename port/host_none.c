/* host.h without a window or sound: the Linux program, which is for tests. */
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "host.h"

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

void Host_PollEvents(void)
{
}

u64 Host_GetTime(void)
{
    static u64 start;
    struct timespec now;
    u64 time;

    clock_gettime(CLOCK_MONOTONIC, &now);
    time = (u64)now.tv_sec * 1000000 + now.tv_nsec / 1000;
    if (start == 0) {
        start = time;
    }
    return time - start;
}

void Host_Sleep(u32 microseconds)
{
    usleep(microseconds);
}

/* A digital controller on which nothing is held. */
s32 Host_GetPad(s32 port, HostPad *pad)
{
    pad->buttons = 0;
    pad->analog = 0;
    return port == 0;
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
