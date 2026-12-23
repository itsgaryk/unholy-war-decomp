#include "common.h"
#include "main_loop.h"
#include "sdk.h"
#include "scratch.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "draw_2d.h"
#include "frame.h"
#include "pad.h"
#include "package_file.h"
#include "sound_memory.h"
#include "timer.h"

u32 g_lastFrameTicks;
s32 g_frameRemainder;
s32 g_updateDuration;
u8 *g_loadBuffer;

void InitGame(s8 demo)
{
    s32 mode;

    g_flags = 0;
    mode = -1;
    if (demo != 0) {
        mode = 1;
    }
    FlushCache();
    ResetCallback();
    if (g_loadBuffer == NULL) {
        g_loadBuffer = HEAP_START;
        printf("memory available: %d bytes at %08x\n", HEAP_SIZE, HEAP_START);
        EnterCriticalSection();
        InitHeap3(g_loadBuffer, HEAP_SIZE);
        ExitCriticalSection();
    }
    InitGeom();
    gte_SetGeomOffset(160, 146);
    InitSound();
    InitFrameBuffers(mode);
    CdInit();
    StartTimer();
    InitControllers();
    InitMemoryCard();
    SeedRandom(GetRCnt(RCntCNT2));
    g_loadBuffer = malloc3(BIG_BUFFER_SIZE);
    printf("big buffer: %d bytes at %08x\n", BIG_BUFFER_SIZE, g_loadBuffer);
    if (demo != 0) {
        LoadSavedGame(0);
        StartDisplay(1);
        PlayMovie(1, 0, 0);
        PlayMovie(0, 0, 0);
        PlayMovie(2, 0xFFFFFF, 1);
    } else {
        ApplySettings((void *)0x80018458);
    }
    OpenPackage();
    if (demo == 0) {
        StartDisplay(1);
    }
    InstallObjectHandlers();
    LoadCommonFiles();
}

s8 RunFrame(void)
{
    u32 last = g_lastFrameTicks;
    s32 blanks = 4;
    u32 start;

    g_frameRemainder -= 8;
    if (g_frameRemainder <= 0) {
        blanks = 5;
        g_frameRemainder += 30;
    }
    while (SCRATCHPAD->ticks < last + blanks) {
        WAIT_TICK();
    }
    SCRATCHPAD->ticks;
    g_lastFrameTicks = SCRATCHPAD->ticks;
    start = GET_TIME();
    RunGameTurn();
    g_updateDuration = GET_TIME() - start;
    if (g_flags & 0x40000000) {
        return 0;
    }
    return 1;
}

/* Correct a pointer into data that has been moved down by distance bytes. */
#define RELOCATE(pointer, distance)  \
    do {                             \
        s32 distance_ = (distance);  \
        (pointer) -= distance_;      \
    } while (0)

int main(int argc, s32 *argv)
{
    s8 demo;

    memcpy(SCRATCHPAD, D_8001C268, 0x400);
    RELOCATE(D_8001C26C, D_8001C268 - (u8 *)SCRATCHPAD);
    printf("The Unholy War: %d,%d\n", argc, argv[0]);
    demo = argv[0] == 0;
    if (demo) {
        g_fadeColor = 0xFFFFFF;
    } else {
        g_fadeColor = 0;
    }
    InitGame(demo);
    g_frameRemainder = 30;
    g_flags |= 0x8000;
    g_lastFrameTicks = SCRATCHPAD->ticks;
    while (RunFrame()) {
    }
    KeyOffSfxVoices();
    FreeCommonFiles();
    func_8005D8BC();
    func_8009D0B4();
    free3(g_loadBuffer);
    func_8009794C();
    StopControllers();
    StopTimer();
    CdControlB(9, NULL, NULL);
    CdSync(0, NULL);
    ResetDisplay();
    ShutdownSound();
    StopCallback();
    printf("The Unholy War: end of demo\n");
    return 0;
}
