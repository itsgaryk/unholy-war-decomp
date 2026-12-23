#include "common.h"
#include "u_80034748.h"
#include "u_80040028.h"
#include "u_800539F8.h"
#include "u_800634F0.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800634F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006409C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80064680);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800647E4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006481C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80064870);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800648F0);

void func_800649F4(s32 index)
{
    func_80035204(D_800E06A0[index]);
}

s32 func_80064A28(void)
{
    return D_800E0610;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80064A38);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80064C80);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80065754);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800659C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80065D70);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80066214);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80067438);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800678AC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80067AC8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80068A44);

void func_80068F38(Object *object)
{
    WarriorData *data = object->data;

    func_80056108(object, data);
    func_80056DDC(object, data);
    func_800678AC(data);
    func_80056C10(object, data);
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80068F90);
#else
/* What is left: one word: the operands of the addition for the sector of the other object. */
s32 func_80068F90(Object *object, Object *other)
{
    if (other->flags & 0x04000000) {
        if (object->ground != NULL) {
            s32 sector = GROUND_LINKS(object->ground)[&object->ground->faces[object->groundIndex] - object->ground->faces].sector;

            if (sector >= 0 && other->ground != NULL) {
                s32 otherSector = GROUND_LINKS(other->ground)[&other->ground->faces[other->groundIndex] - other->ground->faces].sector;

                if (otherSector >= 0) {
                    if ((D_800DE988->level->sectors[otherSector].flags >> 3) == 0) {
                        if (D_800DE988->level->sectors[sector].unk00 == D_800DE988->level->sectors[otherSector].unk00 && ((object->flags & 0x20) || (u32)(object->position.y - other->position.y + 0x3000) <= 0x6000)) {
                            return 1;
                        }
                        return -1;
                    }
                }
            }
        }
    }
    return 0;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80069148);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006A03C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006A98C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006ABDC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006B7DC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006BC14);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006C1E8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006C3CC);
