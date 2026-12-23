#include "common.h"
#include "strategy.h"
#include "u_8006082C.h"
#include "u_80071BFC.h"
#include "u_80037384.h"
#include "u_80082498.h"
#include "u_8006CA3C.h"

s8 D_800DE954; /* whether it is shown */

/* Draws the picture that func_8004045C found, centred at x. The cast matters: POSITION masks
 * with 0xFFFF instead, and then 160 is taken from x rather than loaded again. */
#define DRAW_CENTRED(x, y, mode)                                              \
    func_80098270((u16)((x) - (PICTURE_WIDTH(picture) >> 1)) | ((y) << 16), 0, (s32)picture, mode)

/* Draws whose turn it is and how many pieces are marked. It fades in and out as `shown` changes,
 * and the number changes with a flash. */
void func_8006C520(s8 shown)
{
    Picture *picture;
    SheetRef *sheets;
    s32 mode;
    s32 x;
    s32 y;

    if (D_800DE954 != shown) {
        D_800DE954 = !D_800DE954;
        D_800DE956 = 7;
    }
    if (D_800DE956 != 0 && --D_800DE956 != 0) {
        /* mode holds the level first */
        if (D_800DE954) {
            mode = (7 - D_800DE956) * 127 / 7;
        } else {
            mode = D_800DE956 * 127 / 7;
        }
        D_800DE994 = GREY(mode);
        mode = 2;
    } else {
        if (!D_800DE954) {
            return;
        }
        mode = 0;
    }
    sheets = &D_8011CC6C[D_8011C1C8.state.side * 4];
    func_8004045C(&sheets[0], 0, &picture);
    x = 160;
    y = 146;
    DRAW_CENTRED(x, y, mode);
    func_8004045C(&sheets[1], 0, &picture);
    DRAW_CENTRED(x, y, mode);
    y += 18;
    if (D_8011C1C8.state.highlight != 0) {
        if (D_800DE956 == 0) {
            if (D_800DE955 != 0 && --D_800DE955 != 0) {
                s32 level;

                if (D_800DE955 >= 3) {
                    func_8004045C(&sheets[2], D_8011C1C8.state.highlight, &picture);
                    DRAW_CENTRED(x, y, 0);
                    level = (7 - D_800DE955) * 255 / 4;
                } else {
                    func_8004045C(&sheets[2], D_8011C1C8.state.highlight - 1, &picture);
                    DRAW_CENTRED(x, y, 0);
                    level = D_800DE955 * 85;
                }
                D_800DE994 = GREY(level);
                func_8004045C(&sheets[3], 0, &picture);
                if (D_8011C1C8.state.side != 0) {
                    y -= 7;
                }
                DRAW_CENTRED(x, y, 2);
            } else {
                func_8004045C(&sheets[2], D_8011C1C8.state.highlight - 1, &picture);
                DRAW_CENTRED(x, y, mode);
            }
        } else {
            func_8004045C(&sheets[2], D_8011C1C8.state.highlight - 1, &picture);
            DRAW_CENTRED(x, y, mode);
        }
    }
    D_800DE994 = 0;
}
