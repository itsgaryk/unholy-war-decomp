#ifndef DISC_H
#define DISC_H

/* The player's disc image, for all that read from it. */

#include "port.h"

#define SECTOR_SIZE 2048
#define RAW_SECTOR_SIZE 2352

void Disc_Open(const char *path);

/* Finds a file by its path, like "\\CERBERUS.PKG;1". Returns 0 if it isn't there. */
s32 Disc_FindFile(const char *path, s32 *sector, u32 *size);

/* Reads sectors, counted from the start of the data track. Returns 0 on an error. */
s32 Disc_Read(s32 sector, s32 count, void *to);

/* The same with all 2352 bytes, for music and movies. An .iso doesn't have them: returns 0. */
s32 Disc_ReadRaw(s32 sector, s32 count, void *to);

/*
 * How loud the game wants the music from the disc, for Xa_Mix: left to left, left to right, right to
 * right and right to left, where 0x80 leaves a channel as it is.
 */
void Disc_GetCdVolume(u8 volume[4]);

#endif
