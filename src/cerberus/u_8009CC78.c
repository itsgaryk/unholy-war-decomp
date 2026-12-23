#include "common.h"
#include "u_8009CC78.h"
#include "system_scratch.h"
#include "system_sdk.h"

s32 D_800DE880;
s32 D_800DE884;
void *D_800DE888;
PkgEntry *D_800DE8F8;

void *func_8009CC78(s32 index, void *dest, s8 wait)
{
    CdlLOC loc;
    PkgEntry *entry;
    s32 size;
    s32 status;

    entry = &D_80117C60[index];
    if (entry->size <= 0) {
        return 0;
    }
    size = entry->size;
    if (size & 0x7FF) {
        size += 0x800 - (size & 0x7FF);
    }
    CdIntToPos(D_800DE880 + (entry->offset >> 11), &loc);
retry:
    CdControl(CdlSetloc, (u8 *)&loc, 0);
    if (CdRead((u32)size >> 11, dest, CdlModeSpeed) == 0) {
        goto retry;
    }
    D_800DE8F8 = dest;
    if (wait) {
        do {
            status = CdReadSync(1, 0);
        } while (status > 0);
        if (status < 0) {
            goto retry;
        }
    } else {
        D_800DE884 = index;
        D_800DE888 = dest;
    }
    if (wait) {
        SCRATCH->cdStatus &= 0x7FFFFFFF;
    } else {
        SCRATCH->cdStatus |= 0x80000000;
    }
    return dest;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009CC78", func_8009CDA0);
#else
/* What is left: the &= branch should jump to the other branch's store. */
s32 func_8009CDA0(void)
{
    CdlLOC loc;
    PkgEntry *entry;
    s32 status;
    s32 size;
    s32 index;
    void *dest;

    if (SCRATCH->cdStatus < 0) {
        status = CdReadSync(1, 0);
        if (status == 0) {
            SCRATCH->cdStatus &= 0x7FFFFFFF;
        } else if (status < 0) {
            index = D_800DE884;
            entry = &D_80117C60[index];
            size = entry->size;
            dest = D_800DE888;
            if (size > 0) {
                if (size & 0x7FF) {
                    size += 0x800 - (size & 0x7FF);
                }
                CdIntToPos(D_800DE880 + (entry->offset >> 11), &loc);
                do {
                    CdControl(CdlSetloc, (u8 *)&loc, 0);
                } while (CdRead((u32)size >> 11, dest, CdlModeSpeed) == 0);
                D_800DE8F8 = dest;
                D_800DE884 = index;
                D_800DE888 = dest;
                SCRATCH->cdStatus |= 0x80000000;
            }
        }
    }
    return ((u32)SCRATCH->cdStatus >> 31) ^ 1;
}
#endif

s32 func_8009CEB8(s32 index)
{
    return D_800DE8F8[index].size;
}

s32 func_8009CED0(s32 index)
{
    return D_800DE8F8[index].offset;
}

/* Looks a file up on the disc, trying up to 20 times. */
inline s32 func_8009CEE8(CdlFILE *file, char *name)
{
    s32 tries;

    tries = 20;
    while (1) {
        if (CdSearchFile(file, name) != 0) {
            return 1;
        }
        if (--tries == 0) {
            return 0;
        }
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009CC78", func_8009CF4C);
#else
/* What is left: layout of the inlined file search: "return 1" is placed out of line. */
s32 func_8009CF4C(void)
{
    CdlFILE file;
    s32 size;
    s32 status;

    if (!func_8009CEE8(&file, "\\CERBERUS.PKG;1")) {
        return 0;
    }
    D_800DE880 = CdPosToInt(&file.pos);
    size = 0x800;
    do {
        do {
            CdControl(CdlSetloc, (u8 *)&file.pos, 0);
        } while (CdRead((u32)size >> 11, D_800DE9A4, CdlModeSpeed) == 0);
        do {
            status = CdReadSync(1, 0);
        } while (status > 0);
    } while (status < 0);
    memcpy(D_80117C60, D_800DE9A4, sizeof(D_80117C60));
    D_800DE8F8 = D_80117C60;
    return 1;
}
#endif

void func_8009D0B4(void)
{
}
