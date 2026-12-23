#include "common.h"
#include "u_8009C55C.h"
#include "u_8005CCB0.h"
#include "u_80040028.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "u_80082498.h"
#include "u_80087CCC.h"
#include "u_80098270.h"
#include "u_8009A3DC.h"
#include "u_8009AE98.h"
#include "u_8009B4E0.h"
#include "u_8009CC78.h"
#include "u_8009D0BC.h"

s8 D_800DE874;
s8 D_800DE878;
s32 D_800DE87C;

s32 func_8009C55C(void)
{
    return D_800DE874 == 0;
}

/* Loads a level, one step a frame: 1 and 2 pass on sound samples, 3 the background picture in strips
 * of 15 rows, 5 turns the files into what the game works with. Returns whether there is more to do. */
s8 func_8009C568(void)
{
    RECT rect;
    u8 *data;

    if (D_800DE874 == 0) {
        return 0;
    }
    if (!func_8009CDA0()) {
        return 1;
    }
    switch (D_800DE874) {
    case 1:
        if (D_800DE878 == 0) {
            u8 *samples;

            D_800DE878 = 1;
            func_8009D0BC(2);
            samples = D_800DE9A4 + func_8009CED0(0);
            func_8009D5CC(samples, func_8009CEB8(0));
            D_800DE87C = func_8009CEB8(0);
            D_800DE92C += func_8009CEB8(0);
        } else if (func_8009D5EC()) {
            if (D_800DE9AC >= 200) {
                D_800DE874 = 2;
                D_800DE878 = 0;
                func_8009CC78(D_800DE91C++, D_800DE9A4, 0);
            } else {
                D_800DE874 = 3;
                D_800DE878 = 0;
                func_8009CC78(D_800DE91C++, D_800DE9A4, 0);
            }
        }
        break;
    case 2:
        if (D_800DE878 == 0) {
            u8 *samples;

            D_800DE878 = 1;
            SpuSetTransferStartAddr(D_800DE92C);
            samples = D_800DE9A4 + func_8009CED0(0);
            func_8009D5CC(samples, func_8009CEB8(0));
        } else if (func_8009D5EC()) {
            D_800DE874 = 3;
            D_800DE878 = 0;
            func_8009CC78(D_800DE91C++, D_800DE9A4, 0);
        }
        break;
    case 3:
        rect.y = D_800C90E4[4].y + D_800DE878 * 15;
        if (rect.y >= D_800C90E4[4].y + D_800C90E4[4].h) {
            D_800DE878 = 0;
            D_800DE874 = 5;
            func_8009CC78(D_800DE91C++, D_800DE9A4, 0);
            break;
        }
        rect.x = D_800C90E4[4].x;
        rect.w = D_800C90E4[4].w;
        rect.h = 15;
        if (rect.y + 15 > D_800C90E4[4].y + D_800C90E4[4].h) {
            rect.h = D_800C90E4[4].y + D_800C90E4[4].h - rect.y;
        }
        LoadImage(&rect,
                  (u32 *)((u16 *)(D_800DE9A4 + func_8009CED0(0)) + D_800DE878 * 15 * rect.w));
        D_800DE878++;
        break;
    case 5:
        data = D_800DE9A4 + func_8009CED0(0);
        if (D_800DE878 == 0) {
            u8 *images;

            ((Package *)data)->base = (s32)(data + 0xD0);
            D_800DE9B4 = data;
            images = D_800DE9A4 + func_8009CED0(2);
            func_8009B4E0((LoadedBank *)images, (s32)images, -1);
            func_800401E4(4, (ImageBank *)images);
            D_800DE878 = 1;
            break;
        }
        if (D_800DE878 == 1) {
            func_8009D0BC(2);
            func_8009BCDC((Package *)data, D_800DE920);
            D_800DE904 = (SceneData *)(D_800DE9A4 + func_8009CED0(3));
            D_800DE944 = D_800DE9A4;
            D_800DE91C = 4;
            if (D_800DE9AC >= 200) {
                D_800DE91C = 6;
                func_80078B78();
            } else {
                func_800648F0();
                func_80059488();
            }
            func_8005DDEC();
            func_800433AC();
            func_800482A8();
            D_800DE878 = 2;
            break;
        }
        if (D_800DE878 == 2) {
            if (func_8009CEB8(1) > 0) {
                D_800DE918 = func_8009D5A0((SfxBank *)(D_800DE9A4 + func_8009CED0(1)));
            } else {
                D_800DE918 = NULL;
            }
            if (D_800DE9AC >= 200) {
                u8 *header;

                header = D_800DE9A4 + func_8009CED0(4);
                func_8009A3DC((s32)header, (s32)(D_800DE9A4 + func_8009CED0(5)), D_800DE87C,
                              &D_8011B7A4);
            } else {
                func_8009A3DC(0, D_800DE904->musicFile, D_800DE904->musicChannel, &D_8011B7A4);
            }
            D_800DE874 = 0;
            D_800DE878 = 0;
        }
        return 0;
    }
    return 1;
}

void func_8009CA70(s32 index)
{
    D_800DE874 = 1;
    D_800DE91C = index;
    D_800DE878 = 0;
    func_8009CC78(D_800DE91C++, D_800DE9A4, 0);
}
