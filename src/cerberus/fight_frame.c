#include "common.h"
#include "scratch.h"
#include "u_800539F8.h"
#include "u_800634F0.h"
#include "game_turn.h"
#include "fight_frame.h"

s8 g_choiceLoopVoice;

/* One frame of a fight. */
void UpdateFightFrame(void)
{
    SelectPanel info;
    s32 side;
    Object *object;

    if ((g_flags & 0x202) == 2) {
        DrawMapHud();
        UpdateMessageBox();
        return;
    }
    if (!(g_flags & 0x8200) && g_levelId < 200) {
        for (side = 0; side < g_sideCount; side++) {
            if (!(g_flags & (0x400 << side))) {
                GetFighterInfo(side, (FighterInfo *)&info);
                UpdateSelectPanel(&info);
            }
        }
        if (g_flags & 0x8000000) {
            DrawShadowedText(XY(300, 210), g_demoText, 10, g_fontSheets);
        }
    }
    func_8009D7E8();
    if (g_flags & 0xE00) {
        for (side = 0; side < g_sideCount; side++) {
            if (g_flags & ((0x400 << side) | 0x200)) {
                object = GetSideObject(side);
                if (object != NULL && !(object->flags & 0x10) &&
                    (object->nodeFlags & NODE_DELETE)) {
                    RemoveWarrior(object);
                }
            }
        }
        if (!(g_flags & 0x8000000)) {
            if (g_flags & 0x200) {
                if (UpdateFightAftermath()) {
                    g_flags &= ~0x200;
                }
            } else {
                if (g_choiceLoopVoice == -1) {
                    g_choiceLoopVoice = StartBankSfx(g_selectSounds, 2, -1, -1);
                }
                if (UpdateCharacterSelect(1)) {
                    g_flags |= 0x1000000;
                }
            }
        }
    } else {
        if (!(g_flags & 0x1008000)) {
            for (side = 0; side < g_sideCount; side++) {
                object = GetSideObject(side);
                if (object != NULL) {
                    g_characterHandlers[((WarriorData *)object->data)->side->character](object, 15, 0);
                }
            }
        }
        if (!(g_flags & 0x1000000) && g_choiceLoopVoice != -1) {
            StopSfx(g_selectSounds, 2, g_choiceLoopVoice);
            g_choiceLoopVoice = -1;
        }
        UpdateCharacterSelect(0);
    }
}
