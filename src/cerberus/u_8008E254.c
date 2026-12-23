#include "common.h"
#include "u_8008E254.h"
#include "scratch.h"
#include "u_8005C068.h"
#include "u_8009CC78.h"
#include "u_80037384.h"
#include "u_8005A098.h"
#include "u_800991D4.h"

s8 D_800DE814;
s8 D_800DE815;
s8 D_800DE816;
u8 *D_800DE818;

/* One of the two pictures that can be loaded while the menu runs. */
#define PICTURE(index) (D_800DE9A4 + 0x42000 + (index) * 0x26800)

/* Starts choosing for a controller port. With no choice given, both kinds are open to choose from. */
void func_8008E254(s32 index, s32 next)
{
    func_8005CBDC(D_800DE8BC, 3);
    D_800DE815 = index;
    if (next >= 0) {
        D_800DE814 = 0;
        D_800DE816 = next;
        D_800DE818 = PICTURE(index);
    } else {
        D_800DE814 = 1;
        D_800DE818 = PICTURE(1 - index);
        if (next != -1) {
            D_800DE816 = next;
        } else {
            D_800DE816 = 0xE;
        }
    }
    SCRATCHPAD->flags2 |= 0x1000;
}

/* One frame of choosing with the left and right buttons, which shows and reads out the choice. */
void func_8008E360(void)
{
    s32 pressed;
    s32 previous;

    if (!(SCRATCHPAD->flags2 & 0x800)) {
        while (!func_8009CDA0()) {
        }
        func_80037600(D_800DE816 + 9, (s32)D_800DE818);
        SCRATCHPAD->flags2 |= 0x800;
        func_80037710(0);
        while (!func_8009CDA0()) {
        }
        D_800DE9A8 = D_800DE998 + func_8009CED0(0);
        func_8005AFEC(0);
    }
    func_8005D1B4(1);
    pressed = D_800DDD00[D_800DE815] & ~D_800DDD08[D_800DE815];
    if (pressed & 0x10) {
        func_8005CBDC(D_800DE8E4, 1);
        SCRATCHPAD->flags2 &= ~0x800;
        func_80037624();
        func_80037710(0);
        func_8005AFEC(0);
        return;
    }
    previous = D_800DE816;
    if (pressed & 0x8000) {
        func_8005CBDC(D_800DE8E4, 0);
        D_800DE816--;
        if (D_800DE814) {
            if (D_800DE816 < 0) {
                D_800DE816 = 0x12;
            }
        } else if (D_800DE816 < 0) {
            D_800DE816 = 0xD;
        }
    } else if (pressed & 0x2000) {
        func_8005CBDC(D_800DE8E4, 0);
        D_800DE816++;
        if (D_800DE814) {
            if (D_800DE816 >= 0x13) {
                D_800DE816 = 0;
            }
        } else if (D_800DE816 >= 0xE) {
            D_800DE816 = 0;
        }
    }
    func_8005CA00();
    if (previous != D_800DE816) {
        func_80037624();
        func_80037600(D_800DE816 + 9, (s32)D_800DE818);
        func_80037710(0);
        while (!func_8009CDA0()) {
        }
        D_800DE9A8 = D_800DE998 + func_8009CED0(0);
        func_8005AFEC(0);
    }
    func_800992E4();
    func_8009978C((u32 *)D_800DE9A8);
    func_80037AD8(0x14);
    func_80037848(0xFA);
    if (D_800DE9BD != 0) {
        func_8005B010();
    }
    func_800993E4();
}
