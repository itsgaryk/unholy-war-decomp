/*
 * Music from the disc (TRACK*.XA): compressed sound in raw sectors, several pieces side by side that a
 * file and a channel number tell apart. DECOMP-304.
 */
#include "port.h"
#include "disc.h"

static s32 g_playing;
static s32 g_sector;

void Xa_Play(s32 sector, s32 file, s32 channel)
{
    PORT_TODO();
    g_sector = sector;
    g_playing = 1;
}

void Xa_Stop(void)
{
    g_playing = 0;
}

s32 Xa_IsPlaying(void)
{
    return g_playing;
}

s32 Xa_GetSector(void)
{
    return g_sector;
}

void Xa_Mix(s16 *samples, s32 count)
{
}
