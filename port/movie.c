/*
 * Movies (*.STR). DECOMP-305. This takes the place of PlayMovie in src/cerberus/movie.c, which waits
 * for the console's movie decoder.
 *
 * The sectors of a movie hold parts of pictures, and in every eighth its sound, which xa.c plays. The
 * sound gives the time: a picture is there when the drive would have read its last sector. As on the
 * console it is shown when the next one is there, too.
 */
#include <stdlib.h>
#include <string.h>

#include "port.h"
#include "disc.h"
#include "sdk.h"
#include "movie.h"
#include "movie_decoder.h"
#include "main_loop.h"
#include "message_screens.h"
#include "package_file.h"
#include "u_8005CCB0.h"

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define CD_VOLUME 0x5F
#define CD_DOUBLE_SPEED 2

/* The sound of all movies */
#define SOUND_FILE 1
#define SOUND_CHANNEL 1

#define SKIP_BUTTONS 0x840 /* start and cross */
#define SKIPPED 2
#define BLANKS_BEFORE_SKIP 300

/* More pictures than this between two mean that another movie has begun. */
#define LONGEST_JUMP 20

/* A sector with a part of a picture: the header of the sector, StHEADER and the data. */
#define SECTOR_HEADER 24
#define PICTURE_MARK 0x160
#define PICTURE_TYPE 0x8001
#define PART_SIZE (SECTOR_SIZE - sizeof(StHEADER))
#define MOST_PARTS 32

/* Without a picture for this many sectors, the movie is over. */
#define LONGEST_GAP 1500

typedef struct {
    s32 number;
    s32 width;
    s32 height;
    s32 size;
    u8 data[MOST_PARTS * PART_SIZE];
} MovieFrame;

static s32 g_nextSector;

static void SetCdVolume(s32 volume)
{
    CdlATV mix;

    mix.val0 = mix.val2 = volume;
    mix.val1 = mix.val3 = 0;
    CdMix(&mix);
}

static void ClearScreen(s32 color)
{
    RECT rect = {0, 0, 480, 480};

    ClearImage(&rect, color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF);
    DrawSync(0);
}

/* Reads the next picture and waits until the drive would have done so. Returns 0 if there is none. */
static s32 GetNextFrame(MovieFrame *frame)
{
    s32 parts = 0; /* that were found, all from the start on */
    s32 gap;

    for (gap = 0; gap < LONGEST_GAP; gap++) {
        u8 sector[RAW_SECTOR_SIZE];
        StHEADER header;

        if (!Disc_ReadRaw(g_nextSector++, 1, sector)) {
            return 0;
        }
        memcpy(&header, sector + SECTOR_HEADER, sizeof(header));
        if (header.id != PICTURE_MARK || header.type != PICTURE_TYPE) {
            continue;
        }
        if (header.secCount == 0) {
            parts = 0;
            frame->number = header.frameCount;
        }
        if (header.secCount != parts || header.frameCount != (u32)frame->number || parts == MOST_PARTS) {
            parts = 0; /* a part is missing: go on with the next picture */
            continue;
        }
        memcpy(frame->data + parts * PART_SIZE, sector + SECTOR_HEADER + sizeof(header), PART_SIZE);
        if (++parts == header.nSectors) {
            frame->width = header.width;
            frame->height = header.height;
            frame->size = parts * PART_SIZE;
            while (Xa_GetSector() < g_nextSector) {
                Port_Wait();
            }
            return 1;
        }
    }
    return 0;
}

/* Puts the picture in the middle of one of the two frame buffers. A damaged one is left out. */
static void DrawFrame(const MovieFrame *frame, s32 buffer)
{
    static u16 codes[GET_CODE_COUNT(SCREEN_WIDTH, SCREEN_HEIGHT)];
    static u8 pixels[SCREEN_WIDTH * SCREEN_HEIGHT * 3];
    s32 blocks = frame->width / MACROBLOCK_SIZE * (frame->height / MACROBLOCK_SIZE) * MACROBLOCK_BLOCKS;
    s32 count;
    RECT rect;

    if (frame->width > SCREEN_WIDTH || frame->height > SCREEN_HEIGHT ||
        frame->width % MACROBLOCK_SIZE != 0 || frame->height % MACROBLOCK_SIZE != 0) {
        return;
    }
    count = Movie_UnpackFrame(frame->data, frame->size, blocks, codes, sizeof(codes) / sizeof(codes[0]));
    if (count == 0) {
        Port_Log("picture %d of the movie is damaged", (int)frame->number);
        return;
    }
    Movie_DrawFrame(codes, count, frame->width, frame->height, pixels);
    /* In the picture memory's units of 16 bits, a pixel is one and a half wide. */
    rect.x = (SCREEN_WIDTH - frame->width) / 2 * 3 / 2;
    rect.y = (SCREEN_HEIGHT - frame->height) / 2 + buffer * SCREEN_HEIGHT;
    rect.w = frame->width * 3 / 2;
    rect.h = frame->height;
    LoadImage(&rect, (u32 *)pixels);
}

static s32 IsSkipPressed(void)
{
    ReadControllers(1);
    return ((PRESSED(0) | PRESSED(1)) & SKIP_BUTTONS) != 0;
}

/* Plays a movie, then clears the screen to the colour. Start or the cross button ends it early: at once
 * with skip set, or else only after five seconds. */
void PlayMovie(s32 index, s32 color, s8 skip)
{
    static MovieFrame frames[2];
    MovieFrame *frame = &frames[0];
    MovieFrame *next = &frames[1];
    CdlFILE file;
    DISPENV disp[2];
    u8 sector[RAW_SECTOR_SIZE];
    s32 number = 0;
    s32 end;
    s32 i;

    /* An .iso file has no sound for the movies and no raw sectors. */
    if (g_options.noMovies || !FindDiscFile(&file, g_movies[index].name) || !Disc_ReadRaw(CdPosToInt(&file.pos), 1, sector)) {
        return;
    }
    ResetGraph(3);
    for (i = 0; i < 2; i++) {
        SetDefDispEnv(&disp[i], 0, i * SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT);
        disp[i].isrgb24 = 1;
    }
    ClearScreen(0);
    PutDispEnv(&disp[g_movieBuffer]);
    SetCdVolume(CD_VOLUME);
    g_nextSector = CdPosToInt(&file.pos);
    Xa_Play(g_nextSector, SOUND_FILE, SOUND_CHANNEL, CD_DOUBLE_SPEED);
    if (GetNextFrame(frame)) {
        end = VSync(-1) + BLANKS_BEFORE_SKIP;
        do {
            MovieFrame *shown = frame;

            DrawFrame(frame, g_movieBuffer);
            if (!GetNextFrame(next) || abs(next->number - number) > LONGEST_JUMP) {
                SetCdVolume(0);
                break;
            }
            frame = next;
            next = shown;
            number = frame->number;
            VSync(0);
            PutDispEnv(&disp[g_movieBuffer]);
            g_movieBuffer = (g_movieBuffer + 1) & 1;
            if (skip) {
                if (IsSkipPressed()) {
                    skip = SKIPPED;
                    g_fadeColor = 0;
                    color = 0;
                    break;
                }
            } else if (VSync(-1) >= end) {
                skip = 1;
            }
        } while (g_movies[index].lastFrame == -1 || number < g_movies[index].lastFrame);
    }
    Xa_Stop();
    ClearScreen(color);
    VSync(0);
    /* The original fades the sound out after a button, but without a wait, so it ends at once, too. */
    SetCdVolume(0);
    StartDisplay(0);
}

/* A part of Sony's movie library that the game calls when it ends. */
void GsSetProjection_800C149C(void)
{
}
