#include "common.h"
#include "card_menu.h"
#include "sdk.h"
#include "u_8005CCB0.h"
#include "u_8009794C.h"
#include "u_8009CC78.h"
#include "u_80099EA8.h"

volatile s32 D_800DE700; /* HW: set by the interrupt of the movie decoder */
static ScreenPoint D_800DE704[2]; /* where each of the two frame buffers starts */
u16 D_800DE81C;
u16 D_800DE820;
u16 D_800DE824;
u16 D_800DE828;
u8 D_800DE82C;
u8 D_800DE830;
u32 *D_800DE834;
u32 *D_800DE838;
static RECT D_800DE83C; /* the slice of the picture that is being decoded */

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8009794C", D_8001C150);

void func_8009794C(void)
{
    func_800C150C();
    GsSetProjection_800C149C();
}

/* The memory card library calls this when a command ends. */
void func_80097974(u8 arg0, u8 arg1)
{
    D_800E0AF8.flags |= CARD_ANSWERED;
    D_800E0AF8.event = arg0;
    D_800E0AF8.result = arg1;
}

/* Called when the decoder has finished a slice: draws it and starts the next one, until the frame
 * is complete. */
void func_8009799C(void)
{
    if (D_8011BFC8 != 0) {
        StCdInterrupt();
        D_8011BFC8 = 0;
    }
    if (D_800DE700 == 0) {
        DrawSync(0);
        LoadImage(&D_800DE83C, D_800DE834);
        D_800DE83C.y += D_800DE820;
        if (D_800DE83C.y == D_800DE820 + (D_800DE704[D_800DE82C].y + D_800DE828)) {
            D_800DE83C.y = D_800DE704[D_800DE82C].y;
            D_800DE83C.x += 0x18;
            if (D_800DE83C.x == D_800DE704[D_800DE82C].x + ((D_800DE81C * 3) >> 1) + D_800DE824) {
                D_800DE700 = 1;
                D_800DE83C.x = D_800DE704[(D_800DE82C + 1) & 1].x + D_800DE824;
                return;
            }
        }
        DecDCTout(D_800DE834, D_800DE820 * 0xC);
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
void func_80097AD8(s32 index, s32 color, s8 skip)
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

    if (func_8009CEE8(&file, D_800CA0C0[index].name)) {
        ResetGraph(3);
        SetDefDispEnv(&disp[0], 0, 0, 0x140, 0xF0);
        SetDefDispEnv(&disp[1], 0, 0xF0, 0x140, 0xF0);
        disp[0].isrgb24 = 1;
        disp[1].isrgb24 = 1;
        disp[0].isinter = 0;
        disp[1].isinter = 0;
        ClearScreen(0, 0, 0);
        PutDispEnv(&disp[D_800DE82C]);
        SET_CD_VOLUME(CD_VOLUME);
        ring = (u32 *)D_800DE9A4;
        vlc[0] = ring + RING_WORDS;
        vlc[1] = vlc[0] + CODE_WORDS;
        frame = 0;
        D_800DE834 = vlc[1] + CODE_WORDS;
        DecDCTReset(0);
        DecDCToutCallback(func_8009799C);
        StSetRing(ring, RING_WORDS / 0x200);
        StSetStream(1, 1, 0xFFFFFFF, 0, 0);
        while (CdControl(0x15, (u8 *)&file.pos, NULL) == 0) {
        }
        while (CdRead2(0x1C0) == 0) {
        }
        while (StGetNext(&D_800DE838, (u32 **)&header) != 0) {
        }
        width = header->width;
        height = header->height;
        x = (0x140 - width) / 2 * 3 / 2;
        y = (0xF0 - height) / 2;
        D_800DE83C.w = 0x18;
        D_800DE704[1].y = y + 0xF0;
        D_800DE704[0].y = y;
        D_800DE83C.h = height;
        D_800DE83C.x = D_800DE704[D_800DE82C].x + x;
        D_800DE81C = width;
        D_800DE824 = x;
        D_800DE820 = height;
        D_800DE828 = y;
        DecDCTvlc(D_800DE838, vlc[D_800DE830]);
        StFreeRing(D_800DE838);
        end = VSync(-1) + 300;
        do {
            D_800DE83C.y = D_800DE704[D_800DE82C].y;
            D_800DE700 = 0;
            DecDCTin(vlc[D_800DE830], 3);
            DecDCTout(D_800DE834, D_800DE820 * 0xC);
            while (StGetNext(&D_800DE838, (u32 **)&header) != 0) {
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
            DecDCTvlc(D_800DE838, vlc[1 - D_800DE830]);
            StFreeRing(D_800DE838);
            /* BUG: the loop leaves timeout at -1 when it gives up, so the reset below is skipped */
            timeout = 2000000;
            while (D_800DE700 == 0) {
                if (--timeout == -1) {
                    break;
                }
            }
            if (timeout == 0) {
                DecDCTReset(1);
                D_800DE700 = 1;
                D_800DE83C.x = D_800DE824;
            }
            D_800DE830 = 1 - D_800DE830;
            VSync(0);
            PutDispEnv(&disp[D_800DE82C]);
            D_800DE82C = (D_800DE82C + 1) & 1;
            if (skip) {
                func_8005D1B4(1);
                if (((D_800DDD10[0] & 0x40) && !(D_800DDD18[0] & 0x40)) ||
                    ((D_800DDD10[1] & 0x40) && !(D_800DDD18[1] & 0x40)) ||
                    ((D_800DDD10[0] & 0x800) && !(D_800DDD18[0] & 0x800)) ||
                    ((D_800DDD10[1] & 0x800) && !(D_800DDD18[1] & 0x800))) {
                    skip = 2;
                    D_800DE9C0 = 0;
                    color = 0;
                    break;
                }
            } else if (VSync(-1) >= end) {
                skip = 1;
            }
        } while (D_800CA0C0[index].lastFrame == -1 || frame < D_800CA0C0[index].lastFrame);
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
        func_800991D4(0);
    }
}
