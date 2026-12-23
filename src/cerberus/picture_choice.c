#include "common.h"
#include "picture_choice.h"
#include "scratch.h"
#include "sfx_queue.h"
#include "package_file.h"
#include "ui_common.h"
#include "game_turn.h"
#include "frame.h"

s8 g_choiceOffersAll;
s8 g_choicePort;
s8 g_choiceIndex;
u8 *g_choicePicture;

/* One of the two pictures that can be loaded while the menu runs. */
#define PICTURE(index) (g_loadBuffer + 0x42000 + (index) * 0x26800)

/* Starts choosing for a controller port. With no choice given, both kinds are open to choose from. */
/* Name guessed. */
void StartPictureChoice(s32 index, s32 next)
{
    QueueBankSfx(g_titleSounds, 3);
    g_choicePort = index;
    if (next >= 0) {
        g_choiceOffersAll = 0;
        g_choiceIndex = next;
        g_choicePicture = PICTURE(index);
    } else {
        g_choiceOffersAll = 1;
        g_choicePicture = PICTURE(1 - index);
        if (next != -1) {
            g_choiceIndex = next;
        } else {
            g_choiceIndex = 0xE;
        }
    }
    g_flags2 |= 0x1000;
}

/* One frame of choosing with the left and right buttons, which shows and reads out the choice. */
/* Name guessed. */
void UpdatePictureChoice(void)
{
    s32 pressed;
    s32 previous;

    if (!(g_flags2 & 0x800)) {
        while (!IsReadDone()) {
        }
        StartFileLoad(g_choiceIndex + 9, (s32)g_choicePicture);
        g_flags2 |= 0x800;
        FadeOutScreen(0);
        while (!IsReadDone()) {
        }
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        StartScreenFade(0);
    }
    ReadControllers(1);
    pressed = g_playerButtons[g_choicePort] & ~g_lastPlayerButtons[g_choicePort];
    if (pressed & 0x10) {
        QueueBankSfx(g_menuSounds, 1);
        g_flags2 &= ~0x800;
        ForgetLoadedFile();
        FadeOutScreen(0);
        StartScreenFade(0);
        return;
    }
    previous = g_choiceIndex;
    if (pressed & 0x8000) {
        QueueBankSfx(g_menuSounds, 0);
        g_choiceIndex--;
        if (g_choiceOffersAll) {
            if (g_choiceIndex < 0) {
                g_choiceIndex = 0x12;
            }
        } else if (g_choiceIndex < 0) {
            g_choiceIndex = 0xD;
        }
    } else if (pressed & 0x2000) {
        QueueBankSfx(g_menuSounds, 0);
        g_choiceIndex++;
        if (g_choiceOffersAll) {
            if (g_choiceIndex >= 0x13) {
                g_choiceIndex = 0;
            }
        } else if (g_choiceIndex >= 0xE) {
            g_choiceIndex = 0;
        }
    }
    FlushSfxQueue();
    if (previous != g_choiceIndex) {
        ForgetLoadedFile();
        StartFileLoad(g_choiceIndex + 9, (s32)g_choicePicture);
        FadeOutScreen(0);
        while (!IsReadDone()) {
        }
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        StartScreenFade(0);
    }
    BeginFrame();
    LoadBackground((u32 *)g_backgroundPicture);
    DrawSelectPrompt(0x14);
    DrawExitPrompt(0xFA);
    if (g_fadeFrames != 0) {
        UpdateFade();
    }
    EndFrame();
}
