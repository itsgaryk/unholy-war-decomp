#include "common.h"
#include "package_file.h"
#include "scratch.h"
#include "sdk.h"

s32 g_packageSector;
s32 g_readFileIndex;
void *g_readDest;
PkgEntry *g_fileTable;

inline void *ReadPackageFile(s32 index, void *dest, s8 wait)
{
    CdlLOC loc;
    PkgEntry *entry;
    s32 size;
    s32 status;

    entry = &g_packageTable[index];
    if (entry->size <= 0) {
        return 0;
    }
    size = entry->size;
    if (size & 0x7FF) {
        size += 0x800 - (size & 0x7FF);
    }
    CdIntToPos(g_packageSector + (entry->offset >> 11), &loc);
retry:
    CdControl(CdlSetloc, (u8 *)&loc, 0);
    if (CdRead((u32)size >> 11, dest, CdlModeSpeed) == 0) {
        goto retry;
    }
    g_fileTable = dest;
    if (wait) {
        do {
            status = CdReadSync(1, 0);
        } while (status > 0);
        if (status < 0) {
            goto retry;
        }
    } else {
        g_readFileIndex = index;
        g_readDest = dest;
    }
    if (wait) {
        g_flags &= 0x7FFFFFFF;
    } else {
        g_flags |= 0x80000000;
    }
    return dest;
}

s8 IsReadDone(void)
{
    s32 status;

    if (g_flags < 0) {
        status = CdReadSync(1, 0);
        if (status == 0) {
            g_flags &= 0x7FFFFFFF;
        } else if (status < 0) {
            ReadPackageFile(g_readFileIndex, g_readDest, 0);
        }
    }
    return ((u32)g_flags >> 31) ^ 1;
}

s32 GetFileSize(s32 index)
{
    return g_fileTable[index].size;
}

s32 GetFileOffset(s32 index)
{
    return g_fileTable[index].offset;
}

/* Looks a file up on the disc, trying up to 20 times. */
inline s8 FindDiscFile(CdlFILE *file, char *name)
{
    s32 tries;

    tries = 20;
    do {
        if (CdSearchFile(file, name) != 0) {
            return 1;
        }
    } while (--tries != 0);
    return 0;
}

s32 OpenPackage(void)
{
    CdlFILE file;
    s32 size;
    s32 status;

    if (FindDiscFile(&file, "\\CERBERUS.PKG;1")) {
        g_packageSector = CdPosToInt(&file.pos);
        size = 0x800;
        do {
            do {
                CdControl(CdlSetloc, (u8 *)&file.pos, 0);
            } while (CdRead((u32)size >> 11, g_loadBuffer, CdlModeSpeed) == 0);
            do {
                status = CdReadSync(1, 0);
            } while (status > 0);
        } while (status < 0);
        memcpy(g_packageTable, g_loadBuffer, sizeof(g_packageTable));
        g_fileTable = g_packageTable;
        return 1;
    }
    return 0;
}

void func_8009D0B4(void)
{
}
