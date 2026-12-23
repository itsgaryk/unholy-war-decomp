#include "common.h"
#include "scratch.h"
#include "u_800539F8.h"
#include "u_800634F0.h"
#include "u_8005A098.h"
#include "u_8005DFAC.h"

s8 D_800DDD34;

/* One frame of a fight. */
void func_8005DFAC(void)
{
    SelectPanel info;
    s32 side;
    Object *object;

    if ((g_flags & 0x202) == 2) {
        func_8006D6F8();
        func_80081C60();
        return;
    }
    if (!(g_flags & 0x8200) && D_800DE9AC < 200) {
        for (side = 0; side < D_800DDD30; side++) {
            if (!(g_flags & (0x400 << side))) {
                func_80057010(side, (FighterInfo *)&info);
                func_80064680(&info);
            }
        }
        if (g_flags & 0x8000000) {
            func_80037384(XY(300, 210), D_800DDD38, 10, D_8011BF38);
        }
    }
    func_8009D7E8();
    if (g_flags & 0xE00) {
        for (side = 0; side < D_800DDD30; side++) {
            if (g_flags & ((0x400 << side) | 0x200)) {
                object = func_800572CC(side);
                if (object != NULL && !(object->flags & 0x10) &&
                    (object->nodeFlags & NODE_DELETE)) {
                    func_800591BC(object);
                }
            }
        }
        if (!(g_flags & 0x8000000)) {
            if (g_flags & 0x200) {
                if (func_80062C0C()) {
                    g_flags &= ~0x200;
                }
            } else {
                if (D_800DDD34 == -1) {
                    D_800DDD34 = func_8005CF68(D_800DE950, 2, -1, -1);
                }
                if (func_800616A0(1)) {
                    g_flags |= 0x1000000;
                }
            }
        }
    } else {
        if (!(g_flags & 0x1008000)) {
            for (side = 0; side < D_800DDD30; side++) {
                object = func_800572CC(side);
                if (object != NULL) {
                    D_800C9170[((WarriorData *)object->data)->side->character](object, 15, 0);
                }
            }
        }
        if (!(g_flags & 0x1000000) && D_800DDD34 != -1) {
            func_8005D0C8(D_800DE950, 2, D_800DDD34);
            D_800DDD34 = -1;
        }
        func_800616A0(0);
    }
}
