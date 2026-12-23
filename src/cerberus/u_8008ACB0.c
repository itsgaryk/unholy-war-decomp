#include "common.h"
#include "frontend_imports.h"
#include "u_8007EC44.h"
#include "sdk.h"
#include "u_8008ACB0.h"
#include "u_8009CC78.h"
#include "u_8009D0BC.h"

s32 D_800DE80C;

s8 D_800DE800[4];
s8 D_800DE808;
s8 D_800DE8B8;

void func_8008ACB0(s32 a)
{
    s32 header;
    s32 i;

    func_8009D0BC(8);
    header = D_800DE944 + func_8009CED0(D_800DE91C++);
    func_8009A3DC(header, D_800DE944 + func_8009CED0(D_800DE91C++), a, &D_800E0AD4);
    D_800DE800[0] = D_800E0AD4.seq;
    for (i = 1; i < 4; i++) {
        D_800DE800[i] = SsSeqOpen((u32 *)(D_800DE944 + func_8009CED0(D_800DE91C++)),
                                  D_800E0AD4.vab);
    }
}

__inline__ void func_8008ADB0(void)
{
    s32 i;

    func_8009A884();
    if (D_800E0AD4.vab != -1) {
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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B5E4);
#else
/* What is left: the tests of dx and dy are folded into set instructions where the
 * original branches; a few register choices follow. Tried nested ifs and gotos. */
void func_8008B5E4(u8 *choice, s32 count)
{
    s32 column = (s8)*choice / 2;
    s32 row = (s8)*choice - column * 2;
    s32 oldColumn = column;
    s32 dx = 0;
    s32 dy = 0;
    s32 next;

    if ((D_800DDD10 & 0x1000) && !(D_800DDD18 & 0x1000)) {
        dy = -1;
    } else if ((D_800DDD10 & 0x4000) && !(D_800DDD18 & 0x4000)) {
        dy = 1;
    } else if ((D_800DDD10 & 0x8000) && !(D_800DDD18 & 0x8000)) {
        dx = -1;
    } else if ((D_800DDD10 & 0x2000) && !(D_800DDD18 & 0x2000)) {
        dx = 1;
    }
    if (row == 0) {
        if (dy == -1) {
            dy = 1;
        }
    }
    if (row == 1) {
        if (dy == row) {
            dy = -1;
        }
    }
    if (dx != 0 || dy != 0) {
        func_8005CBDC(D_800DE8E4, 0, 0);
        next = (column + dx) * 2 + (row + dy);
        if (next < 0 || next >= count) {
            return;
        }
        *choice = next;
    }
    column += dx;
    if (oldColumn != column) {
        if (dx > 0 && D_800DE660 < column) {
            D_800DE660++;
        }
        if (dx < 0 && column < D_800DE660 - 1) {
            D_800DE660--;
        }
    }
}
#endif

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008DDAC);
#else
/* What is left: needs a named member at 0x1F8000B4 in scratch.h so the flags are loaded and
 * stored by symbol, not through an address register. */
s32 func_8008DDAC(void)
{
    s32 flags;

    func_8008BBB8();
    if (*(s32 *)0x1F8000B0 & 0x40000000) {
        D_800DE808 = 0;
        return 1;
    }
    switch (D_800DE63C) {
    case 1:
        D_800DE63C = 2;
        return 0;
    case 2:
        func_8007F1E0();
        if (D_800DE9A8 != 0) {
            func_8007F8A8();
        }
        return 0;
    case 3:
        flags = SCRATCH_FLAGS;
        if (flags & 0x20000) {
            SCRATCH_FLAGS = flags | 0x0C000000;
            func_8007ECE4();
        } else {
            func_8007ECE4();
            func_8009A58C();
            func_80037710(0);
            func_8008ADB0();
        }
        D_800DE808 = 0;
        func_8005D8DC();
        func_8005AFEC(0);
        break;
    case 4:
        func_8007ECE4();
        func_8009A58C();
        func_80037710(0);
        func_8008ADB0();
        break;
    default:
        return 1;
    }
    D_800DE80C = 0;
    return 1;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008DFC8);
