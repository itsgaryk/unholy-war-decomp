#include "common.h"
#include "ui_common.h"
#include "u_80038560.h"
#include "u_800386AC.h"
#include "u_8005944C.h"
#include "u_8005CCB0.h"
#include "u_80087CCC.h"
#include "u_80098270.h"
#include "u_800991D4.h"
#include "u_8009D6A8.h"
#include "u_8009D798.h"
#include "u_80099C40.h"

s8 AskYesNo(char *question, s32 player)
{
    s32 value; /* the colour of the chosen answer, then whether it was confirmed */

    if (g_question.answer == -1) {
        g_question.answer = 0;
        InitPingPong(&g_question.pulse, 7, 0x70000, 0xFF007F);
        if (player == -1 && (g_flags & 0xC)) {
            player = 0;
        }
        g_question.player = player;
    }
    ReadControllers(1);
    value = StepPingPong(&g_question.pulse);
    value = GREY(value);
    if (g_flags2 & 0x400000) {
        BeginFrame();
        FillScreen(0);
    } else {
        ResetOverlayList();
    }
    DrawShadowedText(XY(160, 120), (s32)question, 9, (s32)g_fontSheets);
    if (g_question.player == -1 ? ((PRESSED(0) & (PAD_LEFT | PAD_RIGHT)) ||
                                   (PRESSED(1) & (PAD_LEFT | PAD_RIGHT)))
                                : (PRESSED(g_question.player) & (PAD_LEFT | PAD_RIGHT))) {
        QueueBankSfx(g_menuSounds, 0);
        g_question.answer = 1 - g_question.answer;
    }
    if (g_question.answer == 0) {
        g_drawColor = value;
    } else {
        g_drawColor = 0x80404040;
    }
    DrawShadowedText(XY(140, 140), (s32)D_800DE6C0, 9, (s32)g_fontSheets);
    g_drawColor = 0;
    if (g_question.answer == 1) {
        g_drawColor = value;
    } else {
        g_drawColor = 0x80404040;
    }
    DrawShadowedText(XY(180, 140), (s32)D_800DE6C4, 9, (s32)g_fontSheets);
    g_drawColor = 0;
    DrawAcceptPrompt(124);
    if (g_flags2 & 0x400000) {
        EndFrame();
    } else {
        func_8009D798();
    }
    if (g_question.player == -1 ? ((PRESSED(0) & PAD_CROSS) || (PRESSED(1) & PAD_CROSS))
                                : (PRESSED(g_question.player) & PAD_CROSS)) {
        QueueBankSfx(g_menuSounds, 2);
        value = 1;
    } else {
        value = 0;
    }
    FlushSfxQueue();
    return value;
}

void AskSaveProgress(void)
{
    if (AskYesNo("Save your progress?", 0)) {
        g_flags2 &= ~0x80000;
        if (g_question.answer == 0) {
            OpenSaveMatchScreen(0);
            UpdateSaveGameScreen();
        } else if (g_flags2 & 0x400000) {
            g_flags |= 0x8040;
        } else {
            g_flags |= 0x40;
        }
        g_question.answer = -1;
    }
}

void AskRetry(void)
{
    if (AskYesNo("Want to try again?", -1)) {
        g_flags2 &= ~0x100000;
        FadeOutScreen(0);
        if (g_question.answer == 0) {
            FreeSceneObjects();
            func_8005944C();
            ResetSceneLoad();
            g_flags |= 0x10040;
            if (g_flags & 2) {
                g_flags |= 0x200000;
            } else {
                SetSelectableCharacters(0, SELECT_ALL, NULL);
                SetSelectableCharacters(1, SELECT_ALL, NULL);
                g_flags |= 0xC00;
                if (HasStageList()) {
                    ResetStageList(0);
                    g_levelId = TakeNextStage();
                }
            }
        } else {
            ClearStageList();
            g_fadeColor = 0;
            g_flags |= 0x8040;
        }
        g_question.answer = -1;
    }
}
