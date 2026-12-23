/*
 * Music from the disc (TRACK*.XA): compressed sound in raw sectors, several pieces side by side
 * that a file and a channel number tell apart. DECOMP-304.
 *
 * The drive runs at 75 sectors a second while the music plays, and at 150 for a movie. A piece has every
 * fourth sector, and the sound of a movie every eighth, so the sector that is playing follows from the
 * sound that was made. Reading is a little ahead.
 */
#include <math.h>
#include <string.h>

#include "port.h"
#include "disc.h"
#include "host.h"

#define SECTOR_SAMPLES (HOST_SOUND_RATE / 75) /* pairs of samples made while a sector passes, at speed 1 */
#define SECTORS_AHEAD 16

/* What a raw sector tells about itself */
#define SECTOR_FILE 16
#define SECTOR_CHANNEL 17
#define SECTOR_KIND 18
#define SECTOR_CODING 19
#define SECTOR_DATA 24
#define KIND_SOUND 0x04
#define CODING_STEREO 0x01
#define CODING_HALF_RATE 0x04
#define CODING_8_BITS 0x10

/* A sector holds 18 groups, each with 8 units of 28 samples side by side. */
#define GROUPS 18
#define GROUP_SIZE 128
#define UNITS 8
#define UNIT_SAMPLES 28
#define GROUP_SETTINGS 4 /* a byte for each unit */
#define GROUP_SAMPLES 16

/* The sound is stored at 6/7 (37,800 Hz) or 3/7 of the rate that is played. */
#define RATE_DIVISOR 7
#define FULL_RATE_STEP 6
#define HALF_RATE_STEP 3

/* Weights for each place between two samples: a sine wave's worth of samples on both sides */
#define TAPS 24
static float g_taps[RATE_DIVISOR][TAPS];

/* Decoded pairs of samples that wait, in a ring */
#define RING_SIZE 16384
static s16 g_ring[RING_SIZE][2];
static u32 g_ringStart; /* counts on for ever */
static u32 g_ringEnd;
static s32 g_place; /* between two samples, in 1/RATE_DIVISOR */
static s32 g_step;

static s32 g_playing;
static s32 g_speed = 1;
static s32 g_sector; /* where it started */
static u32 g_played; /* pairs of samples since then */
static s32 g_nextSector;
static s32 g_file;
static s32 g_channel;
static s32 g_old[2][2]; /* the last two samples of each side */

/* The volume of the sound chip's input for the disc, as libcd sets it: a half */
#define DISC_INPUT 0x3FFF
#define FULL_VOLUME 0x80 /* of Disc_GetCdVolume */

#define CLAMP16(x) ((x) < -0x8000 ? -0x8000 : (x) > 0x7FFF ? 0x7FFF : (x))

static void MakeTaps(void)
{
    const double pi = 3.14159265358979323846;
    s32 place;
    s32 i;

    if (g_taps[0][TAPS / 2 - 1] != 0) {
        return;
    }
    for (place = 0; place < RATE_DIVISOR; place++) {
        for (i = 0; i < TAPS; i++) {
            double x = i - (TAPS / 2 - 1) - (double)place / RATE_DIVISOR;
            double window = 0.5 + 0.5 * cos(pi * x / (TAPS / 2));

            g_taps[place][i] = x == 0 ? 1 : sin(pi * x) / (pi * x) * window;
        }
    }
}

void Xa_Play(s32 sector, s32 file, s32 channel, s32 speed)
{
    MakeTaps();
    g_speed = speed;
    g_sector = sector;
    g_nextSector = sector;
    g_played = 0;
    g_file = file;
    g_channel = channel;
    g_ringStart = g_ringEnd = 0;
    g_place = 0;
    g_step = FULL_RATE_STEP;
    memset(g_old, 0, sizeof(g_old));
    g_playing = 1;
}

void Xa_Stop(void)
{
    g_sector = Xa_GetSector();
    g_played = 0;
    g_playing = 0;
}

s32 Xa_IsPlaying(void)
{
    return g_playing;
}

s32 Xa_GetSector(void)
{
    return g_sector + g_played * g_speed / SECTOR_SAMPLES;
}

static void DecodeUnit(const u8 *group, s32 unit, s32 side, s16 out[UNIT_SAMPLES])
{
    static const s32 weights1[4] = {0, 60, 115, 98};
    static const s32 weights2[4] = {0, 0, -52, -55};
    s32 settings = group[GROUP_SETTINGS + unit];
    s32 shift = settings & 0xF;
    s32 filter = settings >> 4 & 3;
    s32 *old = g_old[side];
    s32 i;

    if (shift > 12) {
        shift = 9;
    }
    for (i = 0; i < UNIT_SAMPLES; i++) {
        s32 data = group[GROUP_SAMPLES + i * 4 + unit / 2] >> (unit & 1) * 4 & 0xF;
        s32 sample = (s16)(data << 12) >> shift;

        sample += (old[0] * weights1[filter] + old[1] * weights2[filter] + 32) >> 6;
        sample = CLAMP16(sample);
        old[1] = old[0];
        old[0] = sample;
        out[i] = sample;
    }
}

static void DecodeSector(const u8 *sector)
{
    s32 stereo = sector[SECTOR_CODING] & CODING_STEREO;
    s32 group;
    s32 unit;
    s32 i;

    g_step = sector[SECTOR_CODING] & CODING_HALF_RATE ? HALF_RATE_STEP : FULL_RATE_STEP;
    for (group = 0; group < GROUPS; group++) {
        const u8 *data = sector + SECTOR_DATA + group * GROUP_SIZE;

        for (unit = 0; unit < UNITS; unit += 1 + stereo) {
            s16 sides[2][UNIT_SAMPLES];

            DecodeUnit(data, unit, 0, sides[0]);
            if (stereo) {
                DecodeUnit(data, unit + 1, 1, sides[1]);
            }
            for (i = 0; i < UNIT_SAMPLES; i++) {
                g_ring[g_ringEnd % RING_SIZE][0] = sides[0][i];
                g_ring[g_ringEnd % RING_SIZE][1] = sides[stereo][i];
                g_ringEnd++;
            }
        }
    }
}

/* Reads on until there is enough for the next sample. Returns 0 if there is no sound here, as at
 * the end of a piece. */
static s32 ReadAhead(void)
{
    while (g_ringEnd - g_ringStart < TAPS) {
        u8 sector[RAW_SECTOR_SIZE];

        if (g_nextSector > Xa_GetSector() + SECTORS_AHEAD) {
            return 0;
        }
        if (Disc_ReadRaw(g_nextSector++, 1, sector) && sector[SECTOR_FILE] == g_file &&
            sector[SECTOR_CHANNEL] == g_channel && (sector[SECTOR_KIND] & KIND_SOUND) &&
            !(sector[SECTOR_CODING] & CODING_8_BITS)) {
            DecodeSector(sector);
        }
    }
    return 1;
}

static s32 GetSample(s32 side)
{
    float sum = 0;
    s32 i;

    for (i = 0; i < TAPS; i++) {
        sum += g_ring[(g_ringStart + i) % RING_SIZE][side] * g_taps[g_place][i];
    }
    return sum;
}

void Xa_Mix(s16 *samples, s32 count)
{
    u8 volume[4];

    if (!g_playing) {
        return;
    }
    Disc_GetCdVolume(volume);
    for (; count > 0; count--, samples += 2) {
        if (ReadAhead()) {
            s32 left = GetSample(0);
            s32 right = GetSample(1);
            s32 newLeft = (left * volume[0] + right * volume[3]) / FULL_VOLUME;
            s32 newRight = (right * volume[2] + left * volume[1]) / FULL_VOLUME;

            newLeft = samples[0] + (CLAMP16(newLeft) * DISC_INPUT >> 15);
            newRight = samples[1] + (CLAMP16(newRight) * DISC_INPUT >> 15);
            samples[0] = CLAMP16(newLeft);
            samples[1] = CLAMP16(newRight);
            g_place += g_step;
            while (g_place >= RATE_DIVISOR) {
                g_place -= RATE_DIVISOR;
                g_ringStart++;
            }
        }
        g_played++;
    }
}
