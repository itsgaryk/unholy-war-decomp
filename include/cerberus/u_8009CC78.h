#ifndef U_8009CC78_H
#define U_8009CC78_H

#include "sdk.h"
#include "types.h"

/* One file of CERBERUS.PKG: its byte offset in the package and its size. */
typedef struct {
    s32 offset;
    s32 size;
} PkgEntry;

/* g_scratch by its address: read-modify-write of a member only matches this way. */
#define SCRATCHPAD ((Scratch *)0x1F800000)

#define PKG_ENTRIES 228


extern s32 D_800DE880;
extern s32 D_800DE884;
extern void *D_800DE888;
extern PkgEntry *D_800DE8F8;
extern u8 *D_800DE9A4;
extern PkgEntry D_80117C60[PKG_ENTRIES];

void *func_8009CC78(s32 index, void *dest, s8 wait);
s32 func_8009CDA0(void);
s32 func_8009CEB8(s32 index);
s32 func_8009CED0(s32 index);
s32 func_8009CEE8(CdlFILE *file, char *name);
s32 func_8009CF4C(void);

#endif
