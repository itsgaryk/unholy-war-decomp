#include "common.h"
#include "sdk.h"

/*
 * SLUS_006.76, the program the console starts. It runs the game (CERBERUS.EXE) and the bundled
 * demo (KAIN2.EXE) in turn, forever.
 */

#define SECTOR_SIZE 2048
#define LOAD_TIMEOUT 250 /* frames to wait for the first sector */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern XF_HDR g_exeHeader;

u32 *g_sectorBuffer;
char *g_gamePath;
char *g_demoPath;
s32 g_loadTimeout;
s32 g_args[2];

s32 LoadExecutable(char *path)
{
    CdlFILE file;
    s8 status;
    u32 start;
    u32 end;
    u32 *p;

    status = CdlDiskError;
    if (CdSearchFile(&file, path) == NULL) {
        goto fail;
    }
    while (status != CdlComplete) {
        if (CdControl(CdlSetloc, (u8 *)&file.pos, NULL) == 0) {
            goto fail;
        }
        CdSync(0, (u8 *)&status);
    }
    if (CdRead(1, g_sectorBuffer, CdlModeSpeed) == 0) {
        goto fail;
    }
    do {
        if (CdReadSync(1, (u8 *)&status) == 0) {
            goto headerRead;
        }
        if (status < 0) {
            goto fail;
        }
    } while (g_loadTimeout > 0);

fail:
    return 0;

headerRead:
    g_exeHeader = *(XF_HDR *)g_sectorBuffer;
    CdIntToPos(CdPosToInt(&file.pos) + 1, &file.pos);

    start = MIN(g_exeHeader.exec.t_addr, g_exeHeader.exec.s_addr);
    end = MAX(g_exeHeader.exec.t_addr, g_exeHeader.exec.s_addr);
    for (p = (u32 *)start; p < (u32 *)end; p++) {
        *p = 0;
    }

    status = CdlDiskError;
    CdSync(0, NULL);
    while (status != CdlComplete) {
        if (CdControl(CdlSetloc, (u8 *)&file.pos, NULL) == 0) {
            goto fail;
        }
        CdSync(0, (u8 *)&status);
    }
    if (CdRead((g_exeHeader.exec.t_size + SECTOR_SIZE - 1) / SECTOR_SIZE,
               (u32 *)g_exeHeader.exec.t_addr, CdlModeSpeed) == 0) {
        goto fail;
    }
    CdReadSync(0, (u8 *)&status);
    return status >= 0;
}

void OnVSync(void);

int main(void)
{
    char *path;

    ResetCallback();
    path = g_gamePath;
    g_args[0] = 0;
    g_args[1] = 60;
    CdInit();
    VSyncCallback(OnVSync);
    g_loadTimeout = LOAD_TIMEOUT;
    while (LoadExecutable(path) == 0) {
        CdInit();
        VSync(6);
        CdSync(0, NULL);
        g_loadTimeout = LOAD_TIMEOUT;
    }
    VSyncCallback(NULL);
    StopCallback();
    VSync(0);
    EnterCriticalSection();
    Exec(&g_exeHeader.exec, 2, (char **)g_args);
    ExitCriticalSection();
    CdReset(2);

    while (1) {
        path = g_demoPath;
        g_args[0] = 0;
        g_args[1] = 60;
        CdInit();
        VSyncCallback(OnVSync);
        while (g_loadTimeout = LOAD_TIMEOUT, LoadExecutable(path) == 0) {
            CdInit();
            VSync(6);
            CdSync(0, NULL);
        }
        VSyncCallback(NULL);
        StopCallback();
        VSync(0);
        EnterCriticalSection();
        Exec(&g_exeHeader.exec, 2, (char **)g_args);
        ExitCriticalSection();
        CdReset(2);

        path = g_gamePath;
        g_args[0] = 1;
        g_args[1] = 60;
        CdInit();
        VSyncCallback(OnVSync);
        while (g_loadTimeout = LOAD_TIMEOUT, LoadExecutable(path) == 0) {
            CdInit();
            VSync(6);
            CdSync(0, NULL);
        }
        VSyncCallback(NULL);
        StopCallback();
        VSync(0);
        EnterCriticalSection();
        Exec(&g_exeHeader.exec, 2, (char **)g_args);
        ExitCriticalSection();
        CdReset(2);
    }
}

void OnVSync(void)
{
    g_loadTimeout--;
}

INCLUDE_RODATA("build/boot/asm/nonmatchings/main", D_80010000);
