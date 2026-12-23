#ifndef PACKAGE_FILE_H
#define PACKAGE_FILE_H

#include "sdk.h"
#include "types.h"

/* One file of CERBERUS.PKG: its byte offset in the package and its size. */
typedef struct {
    s32 offset;
    s32 size;
} PkgEntry;

#define PKG_ENTRIES 228

extern s32 g_packageSector;
extern s32 g_readFileIndex;
extern void *g_readDest;
extern PkgEntry *g_fileTable;
extern u8 *g_loadBuffer;
extern PkgEntry g_packageTable[PKG_ENTRIES];

void *ReadPackageFile(s32 index, void *dest, s8 wait);
s8 IsReadDone(void);
s32 GetFileSize(s32 index);
s32 GetFileOffset(s32 index);
s8 FindDiscFile(CdlFILE *file, char *name);
s32 OpenPackage(void);

#endif
