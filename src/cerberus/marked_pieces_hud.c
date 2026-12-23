#include "common.h"
#include "strategy.h"
#include "character_select.h"
#include "u_80071BFC.h"
#include "ui_common.h"
#include "u_80082498.h"
#include "u_8006CA3C.h"

s8 g_hudShown; /* whether it is shown */

/* Draws the picture that func_8004045C found, centred at x. The cast matters: POSITION masks
 * with 0xFFFF instead, and then 160 is taken from x rather than loaded again. */
#define DRAW_CENTRED(x, y, mode)                                              \
    DrawImage((u16)((x) - (PICTURE_WIDTH(picture) >> 1)) | ((y) << 16), 0, (s32)picture, mode)

/* Draws whose turn it is and how many pieces are marked. It fades in and out as `shown` changes,
 * and the number changes with a flash. */
void DrawMarkedPiecesHud(s8 shown)
{
    Picture *picture;
    SheetRef *sheets;
    s32 mode;
    s32 x;
    s32 y;

    if (g_hudShown != shown) {
        g_hudShown = !g_hudShown;
        g_hudFadeFrames = 7;
    }
    if (g_hudFadeFrames != 0 && --g_hudFadeFrames != 0) {
        /* mode holds the level first */
        if (g_hudShown) {
            mode = (7 - g_hudFadeFrames) * 127 / 7;
        } else {
            mode = g_hudFadeFrames * 127 / 7;
        }
        g_drawColor = GREY(mode);
        mode = 2;
    } else {
        if (!g_hudShown) {
            return;
        }
        mode = 0;
    }
    sheets = &g_hudSheets[D_8011C1C8.state.side * 4];
    func_8004045C(&sheets[0], 0, &picture);
    x = 160;
    y = 146;
    DRAW_CENTRED(x, y, mode);
    func_8004045C(&sheets[1], 0, &picture);
    DRAW_CENTRED(x, y, mode);
    y += 18;
    if (D_8011C1C8.state.actionsLeft != 0) {
        if (g_hudFadeFrames == 0) {
            if (g_hudFlashFrames != 0 && --g_hudFlashFrames != 0) {
                s32 level;

                if (g_hudFlashFrames >= 3) {
                    func_8004045C(&sheets[2], D_8011C1C8.state.actionsLeft, &picture);
                    DRAW_CENTRED(x, y, 0);
                    level = (7 - g_hudFlashFrames) * 255 / 4;
                } else {
                    func_8004045C(&sheets[2], D_8011C1C8.state.actionsLeft - 1, &picture);
                    DRAW_CENTRED(x, y, 0);
                    level = g_hudFlashFrames * 85;
                }
                g_drawColor = GREY(level);
                func_8004045C(&sheets[3], 0, &picture);
                if (D_8011C1C8.state.side != 0) {
                    y -= 7;
                }
                DRAW_CENTRED(x, y, 2);
            } else {
                func_8004045C(&sheets[2], D_8011C1C8.state.actionsLeft - 1, &picture);
                DRAW_CENTRED(x, y, mode);
            }
        } else {
            func_8004045C(&sheets[2], D_8011C1C8.state.actionsLeft - 1, &picture);
            DRAW_CENTRED(x, y, mode);
        }
    }
    g_drawColor = 0;
}
