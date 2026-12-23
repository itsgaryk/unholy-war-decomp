#include "common.h"
#include "card_menu.h"
#include "sdk.h"
#include "u_8005CCB0.h"
#include "movie.h"
#include "package_file.h"
#include "main_loop.h"

volatile s32 g_movieFrameDone; /* HW: set by the interrupt of the movie decoder */
FILE_STATIC ScreenPoint g_movieOrigins[2]; /* where each of the two frame buffers starts */
u16 g_movieWidth;
u16 g_movieHeight;
u16 g_movieX;
u16 g_movieY;
u8 g_movieBuffer;
u8 g_movieCodeBuffer;
u32 *g_movieSlice;
u32 *g_movieFrameData;
FILE_STATIC RECT g_movieSliceRect; /* the slice of the picture that is being decoded */

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/movie", D_8001C150);

void func_8009794C(void)
{
    func_800C150C();
    GsSetProjection_800C149C();
}

/* The memory card library calls this when a command ends. */
void OnCardCommandDone(u8 arg0, u8 arg1)
{
    g_cardMenu.flags |= CARD_ANSWERED;
    g_cardMenu.event = arg0;
    g_cardMenu.result = arg1;
}

#ifndef PORT /* the port has its own player in port/movie.c */
/* Called when the decoder has finished a slice: draws it and starts the next one, until the frame
 * is complete. */
void OnMovieSliceDecoded(void)
{
    if (g_cdInterruptDeferred != 0) {
        StCdInterrupt();
        g_cdInterruptDeferred = 0;
    }
    if (g_movieFrameDone == 0) {
        DrawSync(0);
        LoadImage(&g_movieSliceRect, g_movieSlice);
        g_movieSliceRect.y += g_movieHeight;
        if (g_movieSliceRect.y == g_movieHeight + (g_movieOrigins[g_movieBuffer].y + g_movieY)) {
            g_movieSliceRect.y = g_movieOrigins[g_movieBuffer].y;
            g_movieSliceRect.x += 0x18;
            if (g_movieSliceRect.x == g_movieOrigins[g_movieBuffer].x + ((g_movieWidth * 3) >> 1) + g_movieX) {
                g_movieFrameDone = 1;
                g_movieSliceRect.x = g_movieOrigins[(g_movieBuffer + 1) & 1].x + g_movieX;
                return;
            }
        }
        DecDCTout(g_movieSlice, g_movieHeight * 0xC);
    }
}

/* The movie's memory: the ring buffer the disc is read into, two frames of decoder codes and a
 * slice of the picture. */
#define RING_WORDS 0x4000
#define CODE_WORDS 0x9600

#define CD_VOLUME 0x5F

#define SET_CD_VOLUME(volume) \
    do { \
        CdlATV mix; \
\
        mix.val0 = mix.val2 = (volume); \
        mix.val1 = mix.val3 = 0; \
        CdMix(&mix); \
    } while (0)

static __inline__ void SetCdVolume(s32 volume)
{
    SET_CD_VOLUME(volume);
}

static __inline__ void ClearScreen(u8 red, u8 green, u8 blue)
{
    RECT rect;

    rect.x = rect.y = 0;
    rect.w = 0x1E0;
    rect.h = 0x1E0;
    ClearImage(&rect, red, green, blue);
    DrawSync(0);
}

/* Plays a movie, then clears the screen to the colour. Start or the cross button ends it
 * early: at once with skip set, or else only after five seconds. skip is 2 once a button has. */
void PlayMovie(s32 index, s32 color, s8 skip)
{
    u8 param[4];
    CdlFILE file;
    u32 *vlc[2];
    DISPENV disp[2];
    StHEADER *header;
    u32 *ring;
    s32 frame;
    s32 end;
    s32 jump;
    s32 timeout;
    s32 width;
    s32 height;
    s32 x;
    s32 y;
    s32 i;

    if (FindDiscFile(&file, g_movies[index].name)) {
        ResetGraph(3);
        SetDefDispEnv(&disp[0], 0, 0, 0x140, 0xF0);
        SetDefDispEnv(&disp[1], 0, 0xF0, 0x140, 0xF0);
        disp[0].isrgb24 = 1;
        disp[1].isrgb24 = 1;
        disp[0].isinter = 0;
        disp[1].isinter = 0;
        ClearScreen(0, 0, 0);
        PutDispEnv(&disp[g_movieBuffer]);
        SET_CD_VOLUME(CD_VOLUME);
        ring = (u32 *)g_loadBuffer;
        vlc[0] = ring + RING_WORDS;
        vlc[1] = vlc[0] + CODE_WORDS;
        frame = 0;
        g_movieSlice = vlc[1] + CODE_WORDS;
        DecDCTReset(0);
        DecDCToutCallback(OnMovieSliceDecoded);
        StSetRing(ring, RING_WORDS / 0x200);
        StSetStream(1, 1, 0xFFFFFFF, 0, 0);
        while (CdControl(0x15, (u8 *)&file.pos, NULL) == 0) {
        }
        while (CdRead2(0x1C0) == 0) {
        }
        while (StGetNext(&g_movieFrameData, (u32 **)&header) != 0) {
        }
        width = header->width;
        height = header->height;
        x = (0x140 - width) / 2 * 3 / 2;
        y = (0xF0 - height) / 2;
        g_movieSliceRect.w = 0x18;
        g_movieOrigins[1].y = y + 0xF0;
        g_movieOrigins[0].y = y;
        g_movieSliceRect.h = height;
        g_movieSliceRect.x = g_movieOrigins[g_movieBuffer].x + x;
        g_movieWidth = width;
        g_movieX = x;
        g_movieHeight = height;
        g_movieY = y;
        DecDCTvlc(g_movieFrameData, vlc[g_movieCodeBuffer]);
        StFreeRing(g_movieFrameData);
        end = VSync(-1) + 300;
        do {
            g_movieSliceRect.y = g_movieOrigins[g_movieBuffer].y;
            g_movieFrameDone = 0;
            DecDCTin(vlc[g_movieCodeBuffer], 3);
            DecDCTout(g_movieSlice, g_movieHeight * 0xC);
            while (StGetNext(&g_movieFrameData, (u32 **)&header) != 0) {
            }
            jump = header->frameCount - frame;
            if (jump < 0) {
                jump = -jump;
            }
            if (jump > 20) {
                SET_CD_VOLUME(0);
                break;
            }
            frame = header->frameCount;
            DecDCTvlc(g_movieFrameData, vlc[1 - g_movieCodeBuffer]);
            StFreeRing(g_movieFrameData);
            /* BUG: the loop leaves timeout at -1 when it gives up, so the reset below is skipped */
            timeout = 2000000;
            while (g_movieFrameDone == 0) {
                if (--timeout == -1) {
                    break;
                }
            }
            if (timeout == 0) {
                DecDCTReset(1);
                g_movieFrameDone = 1;
                g_movieSliceRect.x = g_movieX;
            }
            g_movieCodeBuffer = 1 - g_movieCodeBuffer;
            VSync(0);
            PutDispEnv(&disp[g_movieBuffer]);
            g_movieBuffer = (g_movieBuffer + 1) & 1;
            if (skip) {
                ReadControllers(1);
                if (((g_padButtons[0] & 0x40) && !(g_lastPadButtons[0] & 0x40)) ||
                    ((g_padButtons[1] & 0x40) && !(g_lastPadButtons[1] & 0x40)) ||
                    ((g_padButtons[0] & 0x800) && !(g_lastPadButtons[0] & 0x800)) ||
                    ((g_padButtons[1] & 0x800) && !(g_lastPadButtons[1] & 0x800))) {
                    skip = 2;
                    g_fadeColor = 0;
                    color = 0;
                    break;
                }
            } else if (VSync(-1) >= end) {
                skip = 1;
            }
        } while (g_movies[index].lastFrame == -1 || frame < g_movies[index].lastFrame);
        StUnSetRing();
        DecDCToutCallback(NULL);
        param[0] = 0x80;
        CdControlB(0xE, param, NULL);
        {
            RECT rect;

            rect.x = rect.y = 0;
            rect.w = 0x1E0;
            rect.h = 0x1E0;
            ClearImage(&rect, color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF);
            DrawSync(0);
        }
        VSync(0);
        if (skip < 2) {
            SET_CD_VOLUME(0);
        } else {
            /* Fade the disc audio out. */
            for (i = 1; i <= 30; i++) {
                SetCdVolume((30 - i) * CD_VOLUME / 30);
            }
        }
        param[0] = 0x80;
        CdControlB(0xE, param, NULL);
        StartDisplay(0);
    }
}
#endif
