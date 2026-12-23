#include "common.h"
#include "scratch.h"
#include "frontend_imports.h"
#include "u_8007EC44.h"
#include "sdk.h"
#include "u_8008ACB0.h"
#include "u_8009CC78.h"
#include "u_8009D0BC.h"
#include "settings.h"
#include "u_80037384.h"
#include "u_80038560.h"
#include "u_800386AC.h"
#include "u_8005CCB0.h"
#include "u_8006082C.h"
#include "u_80082498.h"
#include "u_8009794C.h"
#include "u_80098270.h"
#include "u_800539F8.h"
#include "u_8005A098.h"

s8 *D_800DE80C;

s8 D_800DE800[4];
s8 D_800DE808;
s8 D_800DE8B8;
s32 D_800DE6C8;
s8 D_800DE7F8;  /* the difficulty, kept while the demo runs */
s8 D_800DE7FC;
s16 D_800DE810; /* frames until the demo starts, or -1 */

void func_8008ACB0(s32 a)
{
    s32 header;
    s32 i;

    func_8009D0BC(8);
    header = (s32)D_800DE944 + func_8009CED0(D_800DE91C++);
    func_8009A3DC(header, (s32)D_800DE944 + func_8009CED0(D_800DE91C++), a, &D_800E0AD4);
    D_800DE800[0] = D_800E0AD4.track.seq;
    for (i = 1; i < 4; i++) {
        D_800DE800[i] = SsSeqOpen((u32 *)(D_800DE944 + func_8009CED0(D_800DE91C++)),
                                  D_800E0AD4.track.vab);
    }
}

__inline__ void func_8008ADB0(void)
{
    s32 i;

    func_8009A884();
    if (D_800E0AD4.track.vab != -1) {
        for (i = 1; i < 4; i++) {
            SsSeqClose(D_800DE800[i]);
        }
        func_8009A92C(&D_800E0AD4);
    }
    func_8009A92C(&D_800E0AC0);
}

void func_8008AE30(void)
{
    D_800DE80C = NULL;
    D_800DE63C = 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008AE44);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B52C);
#else
/* Picks a random level other than `previous`. With 14 or 16 levels every pick will do.
 * What is left (3 words): 15 is loaded once for the comparison and the result, and the original
 * loads it twice. Tried a local, loops, gotos and a return after the loop. */
u32 func_8008B52C(u32 previous)
{
    u32 count = D_800DE8B8 - 2;
    u32 pick;

    for (;;) {
        pick = func_8005BAE0() % count;
        if (pick != previous) {
            switch (count) {
            case 14:
            case 16:
                return pick;
            }
            if (pick != 14) {
                return pick;
            }
            if ((g_flags2 & 0x10000) && previous != 15) {
                return 15;
            }
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B5E4);
#else
/* What is left: next is in v1, the original has it in a0 (4 words). Tried: other ways and orders to
 * compute it, reusing dy, s8, nested ifs. */
void func_8008B5E4(s8 *choice, s32 count)
{
    s32 column = *choice / 2;
    s32 row = *choice - column * 2;
    s32 oldColumn = column;
    s32 dx = 0;
    s32 dy = 0;
    s32 next;

    if ((D_800DDD10[0] & 0x1000) && !(D_800DDD18[0] & 0x1000)) {
        dy = -1;
    } else if ((D_800DDD10[0] & 0x4000) && !(D_800DDD18[0] & 0x4000)) {
        dy = 1;
    } else if ((D_800DDD10[0] & 0x8000) && !(D_800DDD18[0] & 0x8000)) {
        dx = -1;
    } else if ((D_800DDD10[0] & 0x2000) && !(D_800DDD18[0] & 0x2000)) {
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
        func_8005CBDC(D_800DE8E4, 0);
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

/* A loop, as in the original: without it the next address is loaded too early. */
#define SET_LOAD_ADDRESS(address)                                             \
    do {                                                                      \
        D_800DE998 = (address);                                               \
    } while (0)

/* No bank of sounds and no sequence is open. */
#define FORGET_MUSIC()                                                        \
    do {                                                                      \
        s8 none = -1;                                                         \
        s32 i = 3;                                                            \
        s8 *sequence = &D_800DE800[3];                                        \
                                                                              \
        D_800E0AD4.track.vab = -1;                                            \
        for (; i >= 0; i--) {                                                 \
            *sequence-- = none;                                               \
        }                                                                     \
    } while (0)

/* Loads the menu again after a game, at the screen where the player left it. */
void func_8008B888(s32 screen)
{
    func_8009CC78(4, D_800DE9A4 + 0x26800, 1);
    func_8009D0BC(7);
    func_8009D5CC(D_800DE9A4 + (func_8009CED0(0) + 0x26800), func_8009CEB8(0));
    D_800DE944 = D_800DE9A4;
    func_8009CC78(5, D_800DE9A4, 1);
    D_800DE91C = 1;
    while (!func_8009D5EC()) {
    }
    func_8009D0BC(7);
    func_8009A3DC((s32)D_800DE944 + func_8009CED0(D_800DE91C++),
                  (s32)D_800DE944 + func_8009CED0(D_800DE91C++), 0, &D_800E0AC0);
    FORGET_MUSIC();
    D_800DE63C = 1;
    D_800DE654 = 2;
    func_8007EDC8();
    func_80081688();
    D_800DE80C = &D_800E0AE8[0].unk00;
    *D_800DE80C = 0;
    D_800E0AE8[0].unk01 = screen - 1;
    D_800DE8FC = (screen - 1) * 2 + 1;
    D_800DE8E8 = -1;
    D_800DE910 = -1;
    D_800DE974 = 1;
    D_800DE6C8 = screen - 1;
    D_800DE648 = screen;
    D_800DE650 = screen;
    D_800DE80C = &D_800E0AE8[0].unk03;
    *D_800DE80C = screen;
    func_80098F48(D_800E0AE8[0].unk04, 0xFF, 2);
    D_800DE640 = 0;
    D_800DE684 = -1;
    D_800DE638 = 0;
    func_8007F868();
    func_8007F0B4(D_800DE648);
    while (!func_8009CDA0()) {
    }
    func_80098E9C(D_800DE9A4 + (func_8009CED0(1) + 0x26800), D_800DE648 + 6, 1);
    SET_LOAD_ADDRESS(D_800DE9A4 + 0x26800);
    func_8009A5B8(&D_800E0AC0);
    while (!func_8009CDA0()) {
    }
    D_800DE9A8 = (s32)(D_800DE998 + func_8009CED0(0));
    if (D_800DE648 != -1) {
        func_8009A814(D_800DE800[D_800DE648]);
    }
    func_8007FA38();
    func_8005F01C(D_80124764, 0x1825E6);
    func_8005AFEC(0);
    D_800DE650 = -1;
    D_800DE654 = 0;
    D_800DE8C8 = -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008BBB8);

s32 func_8008DDAC(void)
{
    s32 flags;

    func_8008BBB8();
    if (g_flags & 0x40000000) {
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
        flags = g_flags2;
        if (flags & 0x20000) {
            g_flags2 = flags | 0x0C000000;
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
    D_800DE80C = NULL;
    return 1;
}

/* Counts down to the demo, starts it, and ends it when a button is pressed. Returns 1 when
 * another picture has to be shown first. */
s8 func_8008DFC8(void)
{
    s32 picture;

    if (!(g_flags & 0x1010000)) {
        if (D_800DE810 == -8) {
            func_8005DB14();
            D_800DE9C0 = 0;
            func_80097AD8(3, 0, 1);
            g_flags = (g_flags & 0xF7FFFFFF) | 0x8000;
            return 1;
        }
        if (D_800DE810 == -9) {
            D_800DE7FC++;
            if (!(D_800DE7FC & 3)) {
                picture = 2;
                if (D_800DE7FC == 12) {
                    D_800DE7FC = 0;
                    D_800DE9C0 = 0;
                    picture = 4;
                } else {
                    D_800DE9C0 = 0xFFFFFF;
                }
                func_8005DB14();
                func_80097AD8(picture, D_800DE9C0, 1);
                g_flags = (g_flags & 0xF7FFFFFF) | 0x8000;
                return 1;
            } else {
                s32 unlocked = g_flags2 & 0x6000;

                g_flags2 &= ~0x6000;
                func_800632F4(0, (s8 *)0, 0);
                func_800632F4(1, (s8 *)1, 0);
                D_800DE810 = 900;
                g_flags2 |= unlocked;
                D_800DE7F8 = D_800C9FA4.unk00;
                D_800C9FA4.unk00 = 2;
                D_800DE9AC = func_8005BAE0() % 14;
                func_800387E8();
                func_80038560();
                D_800DDD30 = 2;
                g_flags |= 0x101100C;
            }
        } else if (D_800DE810 != 0) {
            D_800DE810--;
            if (D_800DE810 == 0 || (g_flags & 0xE00) || D_800DDD10[0] != 0 ||
                D_800DDD10[1] != 0) {
                func_8009A58C();
                g_flags |= 0x40;
                D_800C9FA4.unk00 = D_800DE7F8;
                D_800DE810 = -1;
                g_flags &= 0xF7FFF1FF;
                D_800DE9C0 = 0;
                g_flags |= 0x8000;
            }
        }
    }
    return 0;
}
