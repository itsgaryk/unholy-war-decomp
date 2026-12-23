#include "common.h"
#include "frontend_imports.h"
#include "u_8007EC44.h"
#include "sdk.h"
#include "u_8008ACB0.h"

s32 D_800DE80C;

s8 D_800DE800[4];
s8 D_800DE8B8;

void func_8008ACB0(s32 a)
{
    s32 header;
    s32 i;

    func_8009D0BC(8);
    header = D_800DE944 + func_8009CED0(D_800DE91C++);
    func_8009A3DC(header, D_800DE944 + func_8009CED0(D_800DE91C++), a, &D_800E0AD4);
    D_800DE800[0] = D_800E0AD4.vab;
    for (i = 1; i < 4; i++) {
        D_800DE800[i] = SsSeqOpen((u32 *)(D_800DE944 + func_8009CED0(D_800DE91C++)),
                                  D_800E0AD4.unk06);
    }
}

void func_8008ADB0(void)
{
    s32 i;

    func_8009A884();
    if (D_800E0AD4.unk06 != -1) {
        for (i = 1; i < 4; i++) {
            SsSeqClose(D_800DE800[i]);
        }
        func_8009A92C(&D_800E0AD4);
    }
    func_8009A92C(&D_800E0AC0);
}

void func_8008AE30(void)
{
    D_800DE80C = 0;
    D_800DE63C = 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008AE44);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B52C);
#else
/* What is left: GCC folds the two count tests into one value computed before the loop; the
 * original tests count against 14 and 16 inside it. Tried && chains, nested ifs and gotos. */
u32 func_8008B52C(u32 previous)
{
    u32 count = D_800DE8B8 - 2;
    u32 pick;

    for (;;) {
        pick = func_8005BAE0() % count;
        if (pick == previous) {
            continue;
        }
        if (count != 14 && count != 16 && pick == 14) {
            if (!(SCRATCH_FLAGS & 0x10000) || previous == 15) {
                continue;
            }
            return 15;
        }
        return pick;
    }
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B5E4);

void func_8008B80C(s32 value)
{
    D_800DE688 = value;
    func_8007F7B0();
    if (D_800DE67C == 0) {
        D_800DE67C = 12;
    } else if (D_800DE640 != 4) {
        D_800DE67C = 1;
        D_800DE680 = 1;
    }
    func_8007F7B0();
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B888);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008BBB8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008DDAC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008DFC8);
