#include "common.h"
#include "u_8008E254.h"
#include "scratch.h"
#include "u_8005C068.h"
#include "u_8009CC78.h"
#include "ui_common.h"
#include "u_8005A098.h"
#include "u_800991D4.h"

s8 D_800DE814;
s8 D_800DE815;
s8 D_800DE816;
u8 *D_800DE818;

/* One of the two pictures that can be loaded while the menu runs. */
#define PICTURE(index) (g_loadBuffer + 0x42000 + (index) * 0x26800)

/* Starts choosing for a controller port. With no choice given, both kinds are open to choose from. */
/* Name guessed. */
void StartPictureChoice(s32 index, s32 next)
{
    QueueBankSfx(D_800DE8BC, 3);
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
        StartFileLoad(D_800DE816 + 9, (s32)D_800DE818);
        g_flags2 |= 0x800;
        FadeOutScreen(0);
        while (!IsReadDone()) {
        }
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        func_8005AFEC(0);
    }
    ReadControllers(1);
    pressed = g_playerButtons[D_800DE815] & ~g_lastPlayerButtons[D_800DE815];
    if (pressed & 0x10) {
        QueueBankSfx(g_menuSounds, 1);
        g_flags2 &= ~0x800;
        ForgetLoadedFile();
        FadeOutScreen(0);
        func_8005AFEC(0);
        return;
    }
    previous = D_800DE816;
    if (pressed & 0x8000) {
        QueueBankSfx(g_menuSounds, 0);
        D_800DE816--;
        if (D_800DE814) {
            if (D_800DE816 < 0) {
                D_800DE816 = 0x12;
            }
        } else if (D_800DE816 < 0) {
            D_800DE816 = 0xD;
        }
    } else if (pressed & 0x2000) {
        QueueBankSfx(g_menuSounds, 0);
        D_800DE816++;
        if (D_800DE814) {
            if (D_800DE816 >= 0x13) {
                D_800DE816 = 0;
            }
        } else if (D_800DE816 >= 0xE) {
            D_800DE816 = 0;
        }
    }
    FlushSfxQueue();
    if (previous != D_800DE816) {
        ForgetLoadedFile();
        StartFileLoad(D_800DE816 + 9, (s32)D_800DE818);
        FadeOutScreen(0);
        while (!IsReadDone()) {
        }
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        func_8005AFEC(0);
    }
    BeginFrame();
    LoadBackground((u32 *)g_backgroundPicture);
    DrawSelectPrompt(0x14);
    DrawExitPrompt(0xFA);
    if (D_800DE9BD != 0) {
        func_8005B010();
    }
    EndFrame();
}
