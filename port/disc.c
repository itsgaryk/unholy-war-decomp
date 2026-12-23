/*
 * libcd and the disc image. DECOMP-301 owns this file with platform.c and host_*.c.
 *
 * Reads are done at once, and music only as far as xa.c goes.
 */
#include <stdio.h>
#include <string.h>

#include "port.h"
#include "disc.h"
#include "sdk.h"

#define SYNC_SIZE 12
#define SECTOR_DATA 24     /* where the 2048 bytes start in a raw sector */
#define START_SECTOR 150   /* a position on the disc counts the two seconds before the first sector */
#define VOLUME_SECTOR 16   /* the description of the file system, */
#define ROOT_ENTRY 156     /* and in it the entry of the main folder */

static FILE *g_image;
static s32 g_isRaw; /* has all 2352 bytes of each sector */
static s32 g_position; /* set by CdlSetloc */

/* The name of the first data file in a .cue file, in the same folder. */
static void ReadCue(const char *path, char *image, u32 size)
{
    FILE *cue = fopen(path, "r");
    char line[1024];
    char *start;
    char *end;
    s32 folder = 0;
    s32 i;

    if (cue == NULL) {
        Port_Fail("Can't open %s.", path);
    }
    for (i = 0; path[i] != 0; i++) {
        if (path[i] == '/' || path[i] == '\\') {
            folder = i + 1;
        }
    }
    while (fgets(line, sizeof(line), cue) != NULL) {
        if (strstr(line, "FILE") != NULL && (start = strchr(line, '"')) != NULL &&
            (end = strchr(start + 1, '"')) != NULL) {
            *end = 0;
            snprintf(image, size, "%.*s%s", (int)folder, path, start + 1);
            fclose(cue);
            return;
        }
    }
    Port_Fail("%s doesn't name a disc image.", path);
}

void Disc_Open(const char *path)
{
    static const u8 sync[SYNC_SIZE] = {0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0};
    char image[2048];
    u8 start[SYNC_SIZE];
    u32 length = strlen(path);

    snprintf(image, sizeof(image), "%s", path);
    if (length > 4 && (strcmp(path + length - 4, ".cue") == 0 || strcmp(path + length - 4, ".CUE") == 0)) {
        ReadCue(path, image, sizeof(image));
    }
    g_image = fopen(image, "rb");
    if (g_image == NULL && strcmp(image, path) != 0) {
        /* The image was renamed, but not in the .cue: try the .cue's own name. */
        snprintf(image, sizeof(image), "%.*s.bin", (int)length - 4, path);
        g_image = fopen(image, "rb");
    }
    if (g_image == NULL || fread(start, SYNC_SIZE, 1, g_image) != 1) {
        Port_Fail("Can't read the disc image %s.", image);
    }
    g_isRaw = memcmp(start, sync, SYNC_SIZE) == 0;
}

s32 Disc_Read(s32 sector, s32 count, void *to)
{
    s32 size = g_isRaw ? RAW_SECTOR_SIZE : SECTOR_SIZE;
    u8 *next = to;

    for (; count > 0; count--, sector++, next += SECTOR_SIZE) {
        if (fseek(g_image, (long)sector * size + (g_isRaw ? SECTOR_DATA : 0), SEEK_SET) != 0 ||
            fread(next, SECTOR_SIZE, 1, g_image) != 1) {
            return 0;
        }
    }
    return 1;
}

s32 Disc_ReadRaw(s32 sector, s32 count, void *to)
{
    return g_isRaw && fseek(g_image, (long)sector * RAW_SECTOR_SIZE, SEEK_SET) == 0 &&
           fread(to, RAW_SECTOR_SIZE, count, g_image) == (size_t)count;
}

static u32 ReadWord(const u8 *from)
{
    return from[0] | (from[1] << 8) | (from[2] << 16) | ((u32)from[3] << 24);
}

/* Entries of an ISO 9660 folder: their length, then at 2 the sector, at 10 the size, at 32 the name. */
s32 Disc_FindFile(const char *path, s32 *sector, u32 *size)
{
    u8 data[SECTOR_SIZE];

    if (!Disc_Read(VOLUME_SECTOR, 1, data)) {
        return 0;
    }
    *sector = ReadWord(data + ROOT_ENTRY + 2);
    *size = ReadWord(data + ROOT_ENTRY + 10);
    while (*path != 0) {
        s32 folder = *sector;
        s32 sectors = (*size + SECTOR_SIZE - 1) / SECTOR_SIZE;
        s32 found = 0;
        s32 length;

        path += *path == '\\';
        length = strcspn(path, "\\");
        for (; sectors > 0 && !found; sectors--, folder++) {
            s32 at;

            if (!Disc_Read(folder, 1, data)) {
                return 0;
            }
            for (at = 0; at < SECTOR_SIZE && data[at] != 0; at += data[at]) {
                if (data[at + 32] == length && memcmp(data + at + 33, path, length) == 0) {
                    *sector = ReadWord(data + at + 2);
                    *size = ReadWord(data + at + 10);
                    found = 1;
                    break;
                }
            }
        }
        if (!found) {
            return 0;
        }
        path += length;
    }
    return 1;
}

void Disc_Update(void)
{
}

/* libcd */

#define TO_BCD(n) ((n) / 10 << 4 | (n) % 10)
#define FROM_BCD(n) (((n) >> 4) * 10 + ((n) & 0xF))

s32 CdInit(void)
{
    return 1;
}

CdlLOC *CdIntToPos(s32 sector, CdlLOC *pos)
{
    sector += START_SECTOR;
    pos->minute = TO_BCD(sector / (60 * 75));
    pos->second = TO_BCD(sector / 75 % 60);
    pos->sector = TO_BCD(sector % 75);
    return pos;
}

s32 CdPosToInt(CdlLOC *pos)
{
    return (FROM_BCD(pos->minute) * 60 + FROM_BCD(pos->second)) * 75 + FROM_BCD(pos->sector) -
           START_SECTOR;
}

CdlFILE *CdSearchFile(CdlFILE *file, char *name)
{
    s32 sector;
    u32 size;
    char *last = strrchr(name, '\\');

    if (!Disc_FindFile(name, &sector, &size)) {
        return NULL;
    }
    CdIntToPos(sector, &file->pos);
    file->size = size;
    snprintf(file->name, sizeof(file->name), "%s", last != NULL ? last + 1 : name);
    return file;
}

s32 CdRead(s32 sectors, u32 *buf, s32 mode)
{
    return Disc_Read(g_position, sectors, buf);
}

/* How many sectors are left, or -1 after an error. */
s32 CdReadSync(s32 mode, u8 *result)
{
    Port_Update();
    return 0;
}

s32 CdControl(u8 com, u8 *param, u8 *result)
{
    if (com == CdlSetloc) {
        g_position = CdPosToInt((CdlLOC *)param);
        return 1;
    }
    PORT_TODO(); /* the commands for music: play, pause, position, filter */
    return 1;
}

s32 CdControlB(u8 com, u8 *param, u8 *result)
{
    return CdControl(com, param, result);
}

s32 CdControlF(u8 com, u8 *param)
{
    return CdControl(com, param, NULL);
}

s32 CdSync(s32 mode, u8 *result)
{
    Port_Update();
    return CdlComplete;
}

s32 CdLastCom(void)
{
    PORT_TODO();
    return 0;
}

s32 CdMix(CdlATV *vol)
{
    PORT_TODO();
    return 1;
}
