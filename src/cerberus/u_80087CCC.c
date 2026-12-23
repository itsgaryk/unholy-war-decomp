#include "common.h"
#include "u_80037384.h"
#include "u_80038560.h"
#include "u_800386AC.h"
#include "u_8005944C.h"
#include "u_8005CCB0.h"
#include "u_80087CCC.h"
#include "u_80098270.h"
#include "u_800991D4.h"
#include "u_8009D6A8.h"
#include "u_8009D798.h"

s8 func_80087CCC(char *question, s32 player)
{
    s32 value; /* the colour of the chosen answer, then whether it was confirmed */

    if (D_800C9FB4.answer == -1) {
        D_800C9FB4.answer = 0;
        func_8005E9FC(&D_800C9FB4.pulse, 7, 0x70000, 0xFF007F);
        if (player == -1 && (SCRATCHPAD->flags & 0xC)) {
            player = 0;
        }
        D_800C9FB4.player = player;
    }
    func_8005D1B4(1);
    value = func_8005EA70(&D_800C9FB4.pulse);
    value = GREY(value);
    if (SCRATCHPAD->flags2 & 0x400000) {
        func_800992E4();
        func_80098D6C(0);
    } else {
        func_8009D770();
    }
    func_80037384(XY(160, 120), (s32)question, 9, (s32)D_8011BF38);
    if (D_800C9FB4.player == -1 ? ((PRESSED(0) & 0xA000) || (PRESSED(1) & 0xA000))
                                : (PRESSED(D_800C9FB4.player) & 0xA000)) {
        func_8005CBDC(D_800DE8E4, 0);
        D_800C9FB4.answer = 1 - D_800C9FB4.answer;
    }
    if (D_800C9FB4.answer == 0) {
        D_800DE994 = value;
    } else {
        D_800DE994 = 0x80404040;
    }
    func_80037384(XY(140, 140), (s32)D_800DE6C0, 9, (s32)D_8011BF38);
    D_800DE994 = 0;
    if (D_800C9FB4.answer == 1) {
        D_800DE994 = value;
    } else {
        D_800DE994 = 0x80404040;
    }
    func_80037384(XY(180, 140), (s32)D_800DE6C4, 9, (s32)D_8011BF38);
    D_800DE994 = 0;
    func_80037EBC(124);
    if (SCRATCHPAD->flags2 & 0x400000) {
        func_800993E4();
    } else {
        func_8009D798();
    }
    if (D_800C9FB4.player == -1 ? ((PRESSED(0) & 0x40) || (PRESSED(1) & 0x40))
                                : (PRESSED(D_800C9FB4.player) & 0x40)) {
        func_8005CBDC(D_800DE8E4, 2);
        value = 1;
    } else {
        value = 0;
    }
    func_8005CA00();
    return value;
}

void func_80088050(void)
{
    if (func_80087CCC("Save your progress?", 0)) {
        SCRATCHPAD->flags2 &= ~0x80000;
        if (D_800C9FB4.answer == 0) {
            func_80095CDC(0);
            func_8009646C();
        } else if (SCRATCHPAD->flags2 & 0x400000) {
            SCRATCHPAD->flags |= 0x8040;
        } else {
            SCRATCHPAD->flags |= 0x40;
        }
        D_800C9FB4.answer = -1;
    }
}

void func_80088104(void)
{
    if (func_80087CCC("Want to try again?", -1)) {
        SCRATCHPAD->flags2 &= ~0x100000;
        func_80037710(0);
        if (D_800C9FB4.answer == 0) {
            func_800342E8();
            func_8005944C();
            func_80038560();
            SCRATCHPAD->flags |= 0x10040;
            if (SCRATCHPAD->flags & 2) {
                SCRATCHPAD->flags |= 0x200000;
            } else {
                func_800632F4(0, (s8 *)3, NULL);
                func_800632F4(1, (s8 *)3, NULL);
                SCRATCHPAD->flags |= 0xC00;
                if (func_80038850()) {
                    func_800386AC(0);
                    D_800DE9AC = func_800387F8();
                }
            }
        } else {
            func_800387E8();
            D_800DE9C0 = 0;
            SCRATCHPAD->flags |= 0x8040;
        }
        D_800C9FB4.answer = -1;
    }
}
