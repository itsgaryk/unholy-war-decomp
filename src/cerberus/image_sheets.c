#include "common.h"
#include "image_sheets.h"
#include "draw_2d.h"
#include "u_8005CCB0.h"
#include "object_load.h"
#include "package_file.h"

ImageBank *g_imageBank;
s32 *g_sheetPartsNext;

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/image_sheets", BuildSheets);
#else
/* Where one part of a sheet is in the current bank, packed as
 * flags, entry number and bank slot; -1 if the bank does not have it. */
inline s32 FindSheetPart(s32 id, s32 part)
{
    ImageBank *bank = g_imageBank;
    s32 count = bank->count;
    BankEntry *entry;
    s32 slot;
    s32 index;

    if (count != 0) {
        for (slot = 0; slot < 5; slot++) {
            if (bank == g_imageBanks[slot]) {
                break;
            }
        }
        entry = bank->entries;
        do {
            if (id == entry->id && entry->part == part) {
                index = entry - bank->entries;
                if (part == 0) {
                    return slot | (index << 3);
                }
                return slot | (index << 3) | (entry->flags << 28);
            }
            entry++;
        } while (--count != 0);
    }
    return -1;
}

/* What is left: the part count is added with sltu where the original branches, and
 * the entry, count and part pointer registers are rotated. */
/* Name guessed. */
void BuildSheets(SheetRef *sheets, s32 count, s32 first)
{
    s32 found[4];
    s32 *out = g_sheetPartsNext;
    s32 id = g_imageBank->unk1C + first * 0x18;
    s32 total;
    s32 part;

    while (count-- != 0) {
        sheets->id = id;
        id += 0x18;
        total = 0;
        for (part = 0; part < 4; part++) {
            found[total] = FindSheetPart(sheets->id, part);
            if (found[total] == -1) {
                continue;
            }
            total++;
        }
        if (total != 0) {
            *out++ = total;
            sheets->parts = out;
            out += total;
            CopyData((u8 *)sheets->parts, (u8 *)found, total * 4);
        }
        sheets++;
    }
    g_sheetPartsNext = out;
}
#endif

void func_800401DC(SheetRef *sheets, s32 count)
{
}

void SetImageBank(s32 slot, ImageBank *bank)
{
    g_imageBank = bank;
    g_imageBanks[slot] = bank;
    g_sheetPartsNext = (s32 *)(bank + 1);
}

void func_8004020C(void)
{
    ImageBank *bank = (ImageBank *)(g_fileData + GetFileOffset(g_nextFile++));

    RelocateImageBankAs((s32)bank, -2);
    g_imageBank = bank;
    g_imageBanks[2] = bank;
    g_sheetPartsNext = (s32 *)(bank + 1);
    BuildSheets(g_gameSheets, 5, 0);
    AddAnimatedSheet(&g_gameSheets[3]);
}

void func_8004029C(void)
{
    RemoveAnimatedSheet(D_8011D644);
}

void func_800402C4(void)
{
    ImageBank *bank = (ImageBank *)(g_fileData + GetFileOffset(g_nextFile++));

    RelocateImageBankAs((s32)bank, -2);
    g_imageBank = bank;
    g_imageBanks[3] = bank;
    g_sheetPartsNext = (s32 *)(bank + 1);
    BuildSheets(g_fontSheets, 9, 0);
}
