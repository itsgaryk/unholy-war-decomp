#include "common.h"
#include "u_80040028.h"
#include "u_80098270.h"
#include "u_8005CCB0.h"
#include "u_8009CAB8.h"
#include "u_8009CC78.h"

ImageBank *D_800DE920;
s32 *D_800DE760;

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040028", func_80040028);
#else
/* Where one part of a sheet is in the current bank, packed as
 * flags, entry number and bank slot; -1 if the bank does not have it. */
inline s32 func_80040028_find(s32 id, s32 part)
{
    ImageBank *bank = D_800DE920;
    s32 count = bank->count;
    BankEntry *entry;
    s32 slot;
    s32 index;

    if (count != 0) {
        for (slot = 0; slot < 5; slot++) {
            if (bank == D_8011DDB4[slot]) {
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
void func_80040028(SheetRef *sheets, s32 count, s32 first)
{
    s32 found[4];
    s32 *out = D_800DE760;
    s32 id = D_800DE920->unk1C + first * 0x18;
    s32 total;
    s32 part;

    while (count-- != 0) {
        sheets->id = id;
        id += 0x18;
        total = 0;
        for (part = 0; part < 4; part++) {
            found[total] = func_80040028_find(sheets->id, part);
            if (found[total] == -1) {
                continue;
            }
            total++;
        }
        if (total != 0) {
            *out++ = total;
            sheets->parts = out;
            out += total;
            func_80098FE8((u8 *)sheets->parts, (u8 *)found, total * 4);
        }
        sheets++;
    }
    D_800DE760 = out;
}
#endif

void func_800401DC(SheetRef *sheets, s32 count)
{
}

void func_800401E4(s32 slot, ImageBank *bank)
{
    D_800DE920 = bank;
    D_8011DDB4[slot] = bank;
    D_800DE760 = (s32 *)(bank + 1);
}

void func_8004020C(void)
{
    ImageBank *bank = (ImageBank *)(D_800DE944 + func_8009CED0(D_800DE91C++));

    func_8009CAB8((s32)bank, -2);
    D_800DE920 = bank;
    D_8011DDB4[2] = bank;
    D_800DE760 = (s32 *)(bank + 1);
    func_80040028(D_8011D62C, 5, 0);
    func_80034A40(&D_8011D62C[3]);
}

void func_8004029C(void)
{
    func_80034AA4(D_8011D644);
}

void func_800402C4(void)
{
    ImageBank *bank = (ImageBank *)(D_800DE944 + func_8009CED0(D_800DE91C++));

    func_8009CAB8((s32)bank, -2);
    D_800DE920 = bank;
    D_8011DDB4[3] = bank;
    D_800DE760 = (s32 *)(bank + 1);
    func_80040028(D_8011BF38, 9, 0);
}
