#include "common.h"
#include "scratch.h"
#include "frontend_imports.h"
#include "menu_screen.h"
#include "sdk.h"
#include "menu_control.h"
#include "package_file.h"
#include "sound_memory.h"
#include "settings.h"
#include "ui_common.h"
#include "scene_load.h"
#include "u_800386AC.h"
#include "u_8005CCB0.h"
#include "character_select.h"
#include "movie.h"
#include "draw_2d.h"
#include "u_800539F8.h"
#include "game_turn.h"
#include "u_8005E2E4.h"
#include "message_screens.h"
#include "pad.h"
#include "settings_changes.h"
#include "map_powers.h"
#include "turn.h"

s8 *g_menuChoice;

s8 g_menuSequences[4];
s8 g_menuSoundsLoaded;
s8 g_menuItemCount;
s8 g_allPlayersCheat;
s8 g_allLevelsCheat;
s8 g_allMapsCheat;
s8 g_cheatProgress; /* how much of g_cheatButtons has been pressed */
s32 g_mainMenuLine;
s8 g_savedDifficulty;  /* the difficulty, kept while the demo runs */
s8 g_demoIntroFrames;
s16 g_demoTimer; /* frames until the demo starts, or -1 */

void OpenMenuMusic(s32 a)
{
    s32 header;
    s32 i;

    SetSoundBankSlot(8);
    header = (s32)g_fileData + GetFileOffset(g_nextFile++);
    OpenMusic(header, (s32)g_fileData + GetFileOffset(g_nextFile++), a, &g_menuMusic);
    g_menuSequences[0] = g_menuMusic.track.seq;
    for (i = 1; i < 4; i++) {
        g_menuSequences[i] = SsSeqOpen((u32 *)(g_fileData + GetFileOffset(g_nextFile++)),
                                  g_menuMusic.track.vab);
    }
}

__inline__ void CloseMenuMusic(void)
{
    s32 i;

    StopMusic();
    if (g_menuMusic.track.vab != -1) {
        for (i = 1; i < 4; i++) {
            SsSeqClose(g_menuSequences[i]);
        }
        CloseMusic(&g_menuMusic);
    }
    CloseMusic(&g_titleMusic);
}

void ResetMenus(void)
{
    g_menuChoice = NULL;
    g_menuState = 0;
}

/* No bank of sounds and no sequence is open. -1 is in a local to match. */
#define FORGET_MUSIC()                                                        \
    do {                                                                      \
        s8 none = -1;                                                         \
        s32 i = 3;                                                            \
        s8 *sequence = &g_menuSequences[3];                                        \
                                                                              \
        g_menuMusic.track.vab = -1;                                            \
        for (; i >= 0; i--) {                                                 \
            *sequence-- = none;                                               \
        }                                                                     \
    } while (0)

/* Waits until the picture is loaded and finds it in the file. */
#define WAIT_FOR_PICTURE()                                                    \
    do {                                                                      \
        while (!IsReadDone()) {                                            \
        }                                                                     \
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);                           \
    } while (0)

/* The settings that the start-up program left in memory. */
#define BOOT_SETTINGS ((Settings *)0x80018458)

/* The title screen: "start" or "continue". Returns 1 to go on to the menus, and 0 when the player
 * waited too long (the demo starts) or chose to continue. */
s8 RunTitleScreen(void)
{
    SheetRef sheets[2];
    PingPong glow;
    Picture *picture;
    s32 remaining;
    s32 frames;
    s8 choice;
    u32 now;
    s32 header;
    s32 level;

    LoadSavedGame(1);
    if (g_settings.levels[1] == 11 || g_settings.levels[4] == 11) {
        ReadPackageFile(3, g_loadBuffer + 0x26800, 1);
    } else {
        ReadPackageFile(2, g_loadBuffer + 0x26800, 1);
    }
    LoadVramArea(g_loadBuffer + (GetFileOffset(1) + 0x26800), 0, 0);
    g_fileData = g_loadBuffer + (GetFileOffset(1) + 0x26800) + GetFileSize(1);
    if (g_menuSoundsLoaded == 0) {
        ReadPackageFile(4, g_fileData, 1);
        SetSoundBankSlot(7);
        TransferSamples(g_fileData + GetFileOffset(0), GetFileSize(0));
    }
    g_fileData = g_loadBuffer;
    ReadPackageFile(5, g_fileData, 1);
    g_nextFile = 1;
    g_imageBank = (ImageBank *)(g_fileData + GetFileOffset(0));
    RelocateImageBankAs((s32)g_imageBank, -2);
    SetImageBank(2, g_imageBank);
    FillData((u8 *)sheets, 0, sizeof(sheets));
    BuildSheets(sheets, 2, 0);
    if (g_menuSoundsLoaded == 0) {
        g_menuSoundsLoaded = 1;
        while (!IsSampleTransferDone()) {
        }
    }
    SetSoundBankSlot(7);
    header = (s32)g_fileData + GetFileOffset(g_nextFile++);
    OpenMusic(header, (s32)g_fileData + GetFileOffset(g_nextFile++), 0, &g_titleMusic);
    FORGET_MUSIC();
    g_loadedFile = (s32)(g_loadBuffer + 0x26800);
    g_fileTable = (PkgEntry *)g_loadedFile;
    WAIT_FOR_PICTURE();
    StartMusic(&g_titleMusic);
    choice = 1;
    StartScreenFade(g_fadeColor);
    frames = 960;
    now = SCRATCHPAD->ticks;
    remaining = 30;
    InitPingPong(&glow, 15, 0x50005, 0x800000);
    do {
        BeginFrame();
        LoadBackground(g_backgroundPicture);
        if (frames <= 900) {
            ReadControllers(1);
            if (((g_padButtons[0] & 0x40) && !(g_lastPadButtons[0] & 0x40)) ||
                ((g_padButtons[0] & 0x800) && !(g_lastPadButtons[0] & 0x800))) {
                if (choice) {
                    QueueBankSfx(g_menuSounds, 2);
                } else {
                    QueueBankSfx(g_menuSounds, 3);
                }
                frames = 0;
            } else if ((g_padButtons[0] & 0x5000) && !(g_lastPadButtons[0] & 0x5000)) {
                choice = !choice;
                QueueBankSfx(g_menuSounds, 0);
                frames = 900;
            }
            FlushSfxQueue();
            level = StepPingPong(&glow);
            if (!choice) {
                level = level * 100 >> 7; /* the lower line is darker */
            }
            g_drawColor = GREY(level);
            if (choice) {
                GetSheetImage(&sheets[0], 0, &picture);
                DrawImage(XY(71, 148), 0, (s32)picture, 2);
            } else {
                GetSheetImage(&sheets[1], 0, &picture);
                DrawImage(XY(24, 177), 0, (s32)picture, 2);
            }
        }
        g_drawColor = 0;
        if (g_fadeFrames != 0) {
            UpdateFade();
        }
        EndFrame();
        frames--;
        now = WaitTimedStep(now, &remaining);
    } while (frames > 0);
    func_800401DC(sheets, 2);
    ForgetLoadedFile();
    if (frames == 0) {
        g_flags = (g_flags | 0x08000000) & ~0x8000;
        FadeOutMusic();
        FadeOutScreen(0);
        CloseMenuMusic();
        g_menuSoundsLoaded = 0;
        func_8005D8DC();
        StartScreenFade(0);
        g_demoTimer = -9;
        return 0;
    }
    if (!choice) {
        StartFileLoad(6, (s32)(g_loadBuffer + 0x26800));
        FadeOutMusic();
        FadeOutScreen(0);
        WAIT_FOR_PICTURE();
        g_fadeColor = 0;
        if (g_backgroundPicture != 0) {
            FadeOutPicture(g_backgroundPicture, 0);
        }
        CloseMenuMusic();
        g_menuSoundsLoaded = 0;
        ForgetLoadedFile();
        g_flags |= 0x40000000;
        CopySettings(BOOT_SETTINGS);
        return 0;
    }
    FadeOutScreen(0);
    StartScreenFade(0);
    return 1;
}

/* Picks a random level other than `previous`. With 14 or 16 levels every pick will do. To match,
 * the two counts are a switch, the answer goes through `result`, and 15 is pick++. */
__inline__ u32 PickRandomMap(u32 previous)
{
    u32 count = g_menuItemCount - 2;
    u32 pick;
    s32 result;

    for (;;) {
        pick = NextRandom() % count;
        if (pick != previous) {
            switch (count) {
            case 14:
            case 16:
                result = pick;
                goto found;
            }
            if (pick != 14) {
                result = pick;
                goto found;
            }
            if (g_flags2 & 0x10000) {
                pick++; /* 15 */
                if (pick != previous) {
                    result = pick;
                    goto found;
                }
            }
        }
    }
found:
    return result;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/menu_control", MoveMapCursor);
#else
/* What is left: next is in v1, the original has it in a0 (4 words). Tried: other ways and orders to
 * compute it, reusing dy, s8, nested ifs, inline functions for the index and the test, loops around
 * the statements, 18000 random changes. Something else must be in v1 while next is in use. */
void MoveMapCursor(s8 *choice, s32 count)
{
    s32 column = *choice / 2;
    s32 row = *choice - column * 2;
    s32 oldColumn = column;
    s32 dx = 0;
    s32 dy = 0;
    s32 next;

    if ((g_padButtons[0] & 0x1000) && !(g_lastPadButtons[0] & 0x1000)) {
        dy = -1;
    } else if ((g_padButtons[0] & 0x4000) && !(g_lastPadButtons[0] & 0x4000)) {
        dy = 1;
    } else if ((g_padButtons[0] & 0x8000) && !(g_lastPadButtons[0] & 0x8000)) {
        dx = -1;
    } else if ((g_padButtons[0] & 0x2000) && !(g_lastPadButtons[0] & 0x2000)) {
        dx = 1;
    }
    if (row == 0) {
        if (dy == -1) {
            dy = 1;
        }
    }
    if (row == 1) {
        if (dy == row) {
            dy = -1;
        }
    }
    if (dx != 0 || dy != 0) {
        QueueBankSfx(g_menuSounds, 0);
        next = (column + dx) * 2 + (row + dy);
        if (next < 0 || next >= count) {
            return;
        }
        *choice = next;
    }
    column += dx;
    if (oldColumn != column) {
        if (dx > 0 && g_mapScrollRow < column) {
            g_mapScrollRow++;
        }
        if (dx < 0 && column < g_mapScrollRow - 1) {
            g_mapScrollRow--;
        }
    }
}
#endif

__inline__ void StartValueChange(s32 value)
{
    g_valueStep = value;
    StartModelGesture();
    if (g_actionDelay == 0) {
        g_actionDelay = 12;
    } else if (g_menuLine != 4) {
        g_actionDelay = 1;
        g_lineMoveFrames = 1;
    }
    StartModelGesture();
}

/* A loop, as in the original: without it the next address is loaded too early. */
#define SET_LOAD_ADDRESS(address)                                             \
    do {                                                                      \
        g_loadedFile = (address);                                               \
    } while (0)

/* Loads the menu again after a game, at the screen where the player left it. */
void ReturnToMenu(s32 screen)
{
    s32 header;

    ReadPackageFile(4, g_loadBuffer + 0x26800, 1);
    SetSoundBankSlot(7);
    TransferSamples(g_loadBuffer + (GetFileOffset(0) + 0x26800), GetFileSize(0));
    g_fileData = g_loadBuffer;
    ReadPackageFile(5, g_loadBuffer, 1);
    g_nextFile = 1;
    while (!IsSampleTransferDone()) {
    }
    SetSoundBankSlot(7);
    header = (s32)g_fileData + GetFileOffset(g_nextFile++);
    OpenMusic(header, (s32)g_fileData + GetFileOffset(g_nextFile++), 0, &g_titleMusic);
    FORGET_MUSIC();
    g_menuState = 1;
    g_menuTransition = 2;
    LoadMenuFiles();
    SetUpMenuScene();
    g_menuChoice = &g_menuChoices[0].mainMenu;
    *g_menuChoice = 0;
    g_menuChoices[0].mainLine = screen - 1;
    g_currentAnim = (screen - 1) * 2 + 1;
    g_nextAnim = -1;
    g_appearAnimTime = -1;
    g_menuAppeared = 1;
    g_mainMenuLine = screen - 1;
    g_menuScreen = screen;
    g_nextMenuScreen = screen;
    g_menuChoice = &g_menuChoices[0].subMenu;
    *g_menuChoice = screen;
    FillData(g_menuChoices[0].unk04, 0xFF, 2);
    g_menuLine = 0;
    g_activeLine = -1;
    g_hurryState = 0;
    StopModelMove();
    LoadMenuSheets(g_menuScreen);
    while (!IsReadDone()) {
    }
    LoadVramArea(g_loadBuffer + (GetFileOffset(1) + 0x26800), g_menuScreen + 6, 1);
    SET_LOAD_ADDRESS(g_loadBuffer + 0x26800);
    StartMusic(&g_titleMusic);
    while (!IsReadDone()) {
    }
    g_backgroundPicture = (s32)(g_loadedFile + GetFileOffset(0));
    if (g_menuScreen != -1) {
        SwitchMusicSequence(g_menuSequences[g_menuScreen]);
    }
    PlaceMenuModel();
    SetCameraScreenDistance(g_cameras, 0x1825E6);
    StartScreenFade(0);
    g_nextMenuScreen = -1;
    g_menuTransition = 0;
    g_selectAnimTime = -1;
}

/* A button that player 1 has just pressed. */
#define PRESSED_NOW(button) ((g_padButtons[0] & (button)) && !(g_lastPadButtons[0] & (button)))

/* Unlocks the next difficulty after a match has been won. */
#define UNLOCK_LEVEL()                                                        \
    do {                                                                      \
        g_flags2 &= ~0x400000;                                                \
        if (g_settings.unk03 < 6) {                                           \
            g_settings.unk03++;                                               \
        }                                                                     \
        g_warLevel = 0;                                                       \
    } while (0)

/* Moves a choice up or down with the buttons. The caller sets step to 0 first. A plain block: a
 * loop would move an arm out of line, and a function would put the number into the comparison. */
#define STEP_CHOICE(choice, count)                                            \
    {                                                                         \
        if (!PRESSED_NOW(0xA000)) {                                           \
            if (PRESSED_NOW(0x1000)) {                                        \
                step = -1;                                                    \
            } else if (PRESSED_NOW(0x4000)) {                                 \
                step = 1;                                                     \
            }                                                                 \
        }                                                                     \
        if (step != 0) {                                                      \
            if (g_menuChoice[0] == 0) {                                         \
                QueueBankSfx(g_menuScreenSounds, 5);                                 \
            } else {                                                          \
                QueueBankSfx(g_menuScreenSounds, 2);                                 \
            }                                                                 \
            *choice += step;                                                  \
            if (*choice < 0) {                                                \
                *choice = (count) - 1;                                        \
            } else if (*choice >= (count)) {                                  \
                *choice = 0;                                                  \
            }                                                                 \
        } else if (*choice < 0) {                                             \
            *choice = 0;                                                      \
        }                                                                     \
    }

/* Starts and ends the move from one line of the menu to another. */
static __inline__ void MoveChoice(s32 previous)
{
    if (previous != g_menuChoice[1] && g_lineMoveFrames == 0 && previous != -1) {
        StartModelMove(g_menuChoice[1], previous);
        g_activeLine = g_menuChoice[1];
        g_menuChoice[1] = previous;
    }
    if (g_activeLine == -1) {
        g_activeLine = g_menuChoice[1];
    }
    if (g_lineMoveFrames != 0) {
        g_lineMoveFrames--;
        if (g_lineMoveFrames == 0) {
            g_menuChoice[1] = g_activeLine;
        }
    }
}

/* Follows the secret sequence of buttons. Returns 1 at its end. */
static __inline__ s32 CheckSequence(void)
{
    s32 pressed = g_padButtons[0] & ~g_lastPadButtons[0];

    if ((pressed & g_cheatButtons[g_cheatProgress]) == g_cheatButtons[g_cheatProgress]) {
        g_cheatProgress++;
    } else if (pressed != 0) {
        g_cheatProgress = 0;
    }
    if ((u8)g_cheatProgress == 12) {
        g_cheatProgress = 0;
        return 1;
    }
    return 0;
}

/* Goes back to the menu before this one. */
static __inline__ void LeaveMenu(void)
{
    ForgetLoadedFile();
    FadeOutScreen(0);
    ShowPowerModel(0);
    HidePowerModel(1);
    g_nextMenuScreen = -1;
    g_menuTransition = 1;
    g_hurryState = 1;
    g_selectAnimTime = -2;
    g_activeLine = -1;
    g_nextAnim = g_currentAnim + 1;
    if (g_mainMenuLine != -1) {
        g_menuLine = g_mainMenuLine;
    }
    if (g_menuChoice != NULL) {
        FreeMenuSheets(g_menuScreen);
        g_menuScreen = g_menuChoice[-3];
        SwitchMusicSequence(g_menuSequences[g_menuScreen]);
    }
}

/* Shows the character again and stops the change of a line. */
static __inline__ void ShowModelAgain(void)
{
    ShowPowerModel(1);
    StopModelMove();
    g_actionDelay = 0;
    g_lineMoveFrames = 0;
    g_modelMoveState = 0;
}

/* Loads the picture behind a menu, after the file with all of them. */
#define LOAD_BACKGROUND(picture)                                              \
    do {                                                                      \
        LoadVramArea(g_loadBuffer + (GetFileOffset(1) + 0x26800), (picture), 1);\
        g_loadedFile = (s32)(g_loadBuffer + 0x26800);                             \
    } while (0)

/* Starts the action of the chosen line, 12 frames from now. */
static __inline__ void StartChange(void)
{
    if (g_actionDelay == 0) {
        g_actionDelay = 12;
    }
    StartModelGesture();
}

/* Changes the value of the chosen line. A second press while it moves makes it move at once. */
static __inline__ void ChangeValue(void)
{
    if (PRESSED_NOW(0x8000)) {
        g_valueStep = -1;
    } else {
        g_valueStep = 1;
    }
    if (g_actionDelay == 0) {
        g_actionDelay = 12;
    } else {
        g_actionDelay = 1;
        g_lineMoveFrames = 1;
    }
    StartModelGesture();
}

/* Of strategy mode: 0 to 2. A loop, so that the flags are stored first. */
#define SET_DIFFICULTY(level)                                                 \
    do {                                                                      \
        g_settings.unk00 = g_settings.unk01[0] = (level);                     \
    } while (0)

/* One frame of the menus. */
void UpdateMenus(void)
{
    s32 previous;
    s32 step;
    s8 *choice;
    s32 lines; /* in the menu that is shown */

    if (g_menuChoice == NULL) {
        if (g_menuState == 0) {
            if (g_flags2 & 0x400000) {
                UNLOCK_LEVEL();
                ReturnToMenu(2);
                return;
            }
            if (g_demoTimer == -8) {
                g_demoTimer = 0;
                ReturnToMenu(3);
                return;
            }
            if (RunTitleScreen()) {
                LoadMenuFiles();
                SwitchMusicSequence(g_menuSequences[0]);
                SetUpMenuScene();
                g_menuChoice = &g_menuChoices[0].mainMenu;
                *g_menuChoice = 0;
                FillData((u8 *)g_menuChoice + 1, 0xFF, 2);
                g_nextAnim = -1;
                g_selectAnimTime = -2;
                g_appearAnimTime = -2;
                g_currentAnim = -1;
                g_menuAppeared = 0;
                g_menuLine = 0;
                g_activeLine = -1;
                g_hurryState = 1;
                g_lockedNoticeShown = 0;
            }
            return;
        }
        g_menuChoice = &g_menuChoices[0].subMenu;
    } else if (g_menuState == 0) {
        g_menuState = 1;
        return;
    } else if (PRESSED_NOW(0x40) && (g_menuTransition == 1 || g_currentAnim == -1)) {
        if (g_hurryState == 1) {
            g_hurryState = 2;
        }
        return;
    }
    if (g_menuTransition == 1) {
        return;
    }
    if (g_menuTransition == 2) {
        if (g_nextMenuScreen != -1) {
            g_menuChoice += 3;
            *g_menuChoice = g_nextMenuScreen;
            FillData((u8 *)g_menuChoice + 1, 0xFF, 2);
        } else {
            g_menuChoice -= 3;
        }
        if (g_currentAnim == 0 || g_currentAnim == 2 || g_currentAnim == 4 || g_currentAnim == 6) {
            g_nextAnim = 7;
        }
        if (g_nextMenuScreen == 1 || g_nextMenuScreen == 2 || g_nextMenuScreen == 3) {
            g_menuScreen = g_nextMenuScreen;
            g_menuLine = g_menuChoice[1];
            StopModelMove();
            LoadMenuSheets(g_menuScreen);
            FadeOutScreen(0);
            while (!IsReadDone()) {
            }
            LoadSavedGame(1);
            LOAD_BACKGROUND(g_menuScreen + 6);
            while (!IsReadDone()) {
            }
            g_backgroundPicture = g_loadedFile + GetFileOffset(0);
            if (g_menuScreen != -1) {
                SwitchMusicSequence(g_menuSequences[g_menuScreen]);
            }
            PlaceMenuModel();
            if (g_menuScreen == 3) {
                CopySettings(&g_settingsBeforeOptions);
            }
            StartScreenFade(0);
        }
        g_nextMenuScreen = -1;
        g_menuTransition = 0;
        return;
    }
    if (g_menuChoice[0] == 0) {

        previous = g_menuChoice[1];

        g_menuItemCount = 3;
        if (g_menuAppeared != 0) {
            step = 0;
            choice = g_menuChoice + 1;
            lines = 3;
            STEP_CHOICE(choice, lines)
        }
        if (previous != g_menuChoice[1] && g_selectAnimTime != -2) {
            g_selectAnimTime = 0;
        }
        if (g_selectAnimTime == -2) {
            g_selectAnimTime = -1;
        }
        g_menuScreen = 0;
        g_menuLine = g_menuChoice[1];
        if (PRESSED_NOW(0x10)) {
            QueueBankSfx(g_menuSounds, 1);
            FlushSfxQueue();
            g_menuState = 4;
            return;
        }
        if (PRESSED_NOW(0x40)) {
            if (g_hurryState == 1) {
                g_hurryState = 2;
                return;
            }
            g_mainMenuLine = g_menuChoice[1];
            QueueBankSfx(g_menuScreenSounds, 6);
            g_selectAnimTime = -2;
            g_nextMenuScreen = g_menuChoice[1] + 1;
            if (g_nextMenuScreen == 1) {
                g_menuItemCount = 3;
            } else if (g_nextMenuScreen == 2) {
                g_menuItemCount = 12;
            }
            g_menuTransition = 1;
            g_nextAnim = g_menuChoice[1] * 2 + 1;
            g_hurryState = 1;
            g_actionDelay = 0;
            g_lineMoveFrames = 0;
            g_modelMoveState = 0;
        }
        return;
    } else if (g_menuChoice[0] == 1) {
        previous = g_menuChoice[1];
        lines = 3;
        if (g_actionDelay != 0) {
            g_actionDelay--;
            if (g_actionDelay == 0) {
                if (g_activeLine == 0) {
                    g_playerSetup += g_valueStep;
                    if (g_playerSetup < 0) {
                        g_playerSetup = 8;
                    } else if (g_playerSetup > 8) {
                        g_playerSetup = 0;
                    }
                } else if (g_activeLine == 1) {
                    s32 level = g_settings.unk01[1] + g_valueStep;

                    if (level < 0) {
                        level = 3;
                    } else if (level > 3) {
                        level = 0;
                    }
                    g_settings.unk01[1] = level;
                } else if (g_activeLine == 2) {
                    if (g_playerSetup == 0 || g_playerSetup == 2 || g_playerSetup == 6) {
                        SetSelectableCharacters(0, (s8 *)0, 0);
                    } else if (g_playerSetup == 1 || g_playerSetup == 3 || g_playerSetup == 5) {
                        SetSelectableCharacters(0, (s8 *)1, 0);
                    } else {
                        SetSelectableCharacters(0, (s8 *)2, 0);
                    }
                    if (g_playerSetup == 1 || g_playerSetup == 2 || g_playerSetup == 8) {
                        SetSelectableCharacters(1, (s8 *)0, 0);
                    } else if (g_playerSetup == 0 || g_playerSetup == 3 || g_playerSetup == 7) {
                        SetSelectableCharacters(1, (s8 *)1, 0);
                    } else {
                        SetSelectableCharacters(1, (s8 *)2, 0);
                    }
                    g_flags &= ~0xC;
                    if (g_settings.unk01[1] != 0) {
                        g_flags |= 8;
                        g_settings.unk00 = g_settings.unk01[1] - 1;
                    }
                    g_menuChoice += 3;
                    *g_menuChoice = 4;
                    g_menuItemCount = 16;
                    if (g_flags2 & 0x8000) {
                        g_menuItemCount = 17;
                    }
                    if (g_flags2 & 0x10000) {
                        g_menuItemCount++;
                    }
                    FillData((u8 *)g_menuChoice + 1, 0xFF, 2);
                    g_menuChoice[1] = g_lastMapLine;
                    g_menuLine = g_menuChoice[1];
                    g_mapScrollRow = g_menuChoice[1] / 2 + 1;
                    if (g_mapScrollRow > (g_menuItemCount + 1) / 2 - 1) {
                        g_mapScrollRow = (g_menuItemCount + 1) / 2 - 1;
                    }
                    ForgetLoadedFile();
                    LoadMenuSheets(4);
                    FadeOutScreen(0);
                    FreeMenuSheets(1);
                    while (!IsReadDone()) {
                    }
                    LOAD_BACKGROUND(10);
                    HidePowerModel(1);
                    WAIT_FOR_PICTURE();
                    g_menuScreen = 4;
                    StartScreenFade(0);
                    return;
                }
            }
        } else {
            step = 0;
            choice = g_menuChoice + 1;
            STEP_CHOICE(choice, lines)
        }
        g_menuScreen = 1;
        MoveChoice(previous);
        g_menuLine = g_menuChoice[1];
        if (CheckSequence()) {
            if (g_activeLine == 0) {
                g_allPlayersCheat = 1;
                g_flags2 |= 0x6000;
            } else if (g_activeLine == 2) {
                g_allLevelsCheat = 1;
                g_flags2 |= 0x18000;
            }
        }
        if (PRESSED_NOW(0x10)) {
            QueueBankSfx(g_menuSounds, 1);
            LeaveMenu();
            return;
        }
        if (g_activeLine == 0 || g_activeLine == 1) {
            if (PRESSED_NOW(0xA000)) {
                ChangeValue();
                return;
            }
        } else if (PRESSED_NOW(0x40)) {
            StartChange();
            return;
        }
    } else if (g_menuChoice[0] == 2) {
        previous = g_menuChoice[1];
        lines = 4;
        if (g_actionDelay != 0) {
            g_actionDelay--;
            if (g_actionDelay == 0) {
                if (g_activeLine == 0) {
                    g_warLevel += g_valueStep;
                    if (g_warLevel < 0) {
                        g_warLevel = g_menuItemCount - 1;
                    } else if (g_warLevel >= g_menuItemCount) {
                        g_warLevel = 0;
                    }
                } else if (g_activeLine == 1) {
                    s32 level = g_settings.unk03 + g_valueStep;

                    if (level < 0) {
                        level = 6;
                    } else if (level > 6) {
                        level = 0;
                    }
                    g_settings.unk03 = level;
                } else if (g_activeLine == 2) {
                    HidePowerModel(1);
                    OpenLoadMatchScreen(0);
                    do {
                        UpdateLoadGameScreen();
                    } while (g_flags2 & 8);
                    if (g_flags & 0x4200000) {
                        ForgetLoadedFile();
                        g_menuState = 3;
                        g_flags &= ~0x8000;
                        return;
                    }
                    if (g_flags2 & 0x200000) {
                        do {
                            UpdateIntroScreen();
                        } while (g_flags2 & 0x200000);
                        UNLOCK_LEVEL();
                    }
                    ShowModelAgain();
                } else if (g_activeLine == 3) {
                    s32 level;

                    g_levelId = g_warLevel + 200;
                    ClearStageList();
                    ResetSceneLoad();
                    g_menuState = 3;
                    g_flags = (g_flags | 0x210000) & ~0x8000;
                    ForgetLoadedFile();
                    g_flags &= ~0xC;
                    level = g_settings.unk03;
                    if (level > 0) {
                        if (level < 4) {
                            g_flags |= 8;
                            SET_DIFFICULTY(level - 1);
                        } else if (level < 7) {
                            g_flags |= 4;
                            SET_DIFFICULTY(level - 4);
                        }
                    }
                    if (g_flags & 0xC) {
                        ShowMemoryCardWarning();
                        g_flags2 |= 0x20000;
                        if (g_levelId != 200) {
                            SetScenarioId(g_levelId - 1);
                            g_flags2 |= 0x40000;
                        }
                    }
                }
            }
            return;
        }
        step = 0;
        choice = g_menuChoice + 1;
        STEP_CHOICE(choice, lines)
        g_menuScreen = 2;
        MoveChoice(previous);
        g_menuLine = g_menuChoice[1];
        if (g_lockedNoticeShown != 0) {
            if (PRESSED_NOW(0x40)) {
                QueueBankSfx(g_menuSounds, 2);
                g_lockedNoticeShown = 0;
            }
        } else {
            if (CheckSequence() && g_activeLine == 0) {
                g_allMapsCheat = 1;
            }
            if (PRESSED_NOW(0x10)) {
                QueueBankSfx(g_menuSounds, 1);
                LeaveMenu();
                return;
            }
            if (g_activeLine == 0 || g_activeLine == 1) {
                if (PRESSED_NOW(0xA000)) {
                    ChangeValue();
                    return;
                }
            } else if (PRESSED_NOW(0x40)) {
                if (g_allMapsCheat == 0 && g_activeLine == 3 &&
                    g_settings.levels[g_settings.unk03] + 1 < g_warLevel) {
                    g_lockedNoticeShown = 1;
                    QueueBankSfx(g_menuScreenSounds, 1);
                    return;
                }
                StartChange();
                return;
            }
        }
    } else if (g_menuChoice[0] == 4) {
        MoveMapCursor(g_menuChoice + 1, g_menuItemCount);
        g_menuLine = g_menuChoice[1];
        g_lastMapLine = g_menuChoice[1];
        g_menuScreen = 4;
        if (PRESSED_NOW(0x10)) {
            QueueBankSfx(g_menuSounds, 1);
            ForgetLoadedFile();
            LoadMenuSheets(1);
            FadeOutScreen(0);
            FreeMenuSheets(4);
            while (!IsReadDone()) {
            }
            LOAD_BACKGROUND(7);
            WAIT_FOR_PICTURE();
            g_menuScreen = 1;
            StartScreenFade(0);
            g_nextMenuScreen = -1;
            g_menuTransition = 0;
            g_nextAnim = -1;
            g_menuChoice -= 3;
            g_menuLine = g_menuChoice[1];
            ShowModelAgain();
            return;
        }
        if (PRESSED_NOW(0x40)) {
            QueueBankSfx(g_menuSounds, 2);
            ForgetLoadedFile();
            g_menuState = 3;
            g_flags &= ~0x8000;
            g_levelId = g_menuChoice[1] - 2;
            if (g_levelId == -2) {
                ResetStageList(1);
                g_levelId = TakeNextStage();
            } else {
                ClearStageList();
                if (g_levelId == -1) {
                    g_levelId = PickRandomMap(-1);
                } else if (g_levelId == 14 && g_menuItemCount != 18 && (g_flags2 & 0x10000)) {
                    g_levelId++;
                }
            }
            g_sideCount = 2;
            ResetSceneLoad();
            g_flags |= 0x10C00;
        }
        return;
    } else if (g_menuChoice[0] == 3) {
        s32 count; /* as lines, but the match needs a variable of its own */

        previous = g_menuChoice[1];
        count = 5;
        if (g_actionDelay != 0) {
            g_actionDelay--;
            if (g_actionDelay == 0) {
                if (g_activeLine == 0) {
                    if (g_valueStep == 1) {
                        ChangeSfxVolume(1);
                    } else {
                        ChangeSfxVolume(-1);
                    }
                } else if (g_activeLine == 1) {
                    if (g_valueStep == 1) {
                        ChangeMusicVolume(1);
                    } else {
                        ChangeMusicVolume(-1);
                    }
                } else if (g_activeLine == 2) {
                    ToggleMono();
                } else if (g_activeLine == 3) {
                    LeaveMenu();
                    g_demoTimer = -8;
                    g_menuState = 3;
                    g_flags = (g_flags | 0x08000000) & ~0x8000;
                } else if (g_activeLine == 4) {
                    LeaveMenu();
                    return;
                }
                g_valueStep = 0;
            }
        } else {
            step = 0;
            choice = g_menuChoice + 1;
            STEP_CHOICE(choice, count)
        }
        MoveChoice(previous);
        g_menuLine = g_menuChoice[1];
        g_menuScreen = 3;
        if (PRESSED_NOW(0x10)) {
            ApplySettings(&g_settingsBeforeOptions);
            QueueBankSfx(g_menuSounds, 1);
            LeaveMenu();
            return;
        }
        if (g_activeLine == 0) {
            if (PRESSED_NOW(0x8000)) {
                StartValueChange(-1);
            } else if (PRESSED_NOW(0x2000)) {
                StartValueChange(1);
            }
        } else if (g_activeLine == 1) {
            if (PRESSED_NOW(0x8000)) {
                StartValueChange(-1);
            } else if (PRESSED_NOW(0x2000)) {
                StartValueChange(1);
            }
        } else if (g_activeLine == 2) {
            if (PRESSED_NOW(0x2000) || PRESSED_NOW(0x8000)) {
                StartValueChange(1);
            }
        } else if (g_activeLine == 3) {
            if (PRESSED_NOW(0x40)) {
                StartValueChange(1);
            }
        } else if (g_activeLine == 4) {
            if (PRESSED_NOW(0x40)) {
                StartValueChange(1);
            }
        }
    } else {
        return;
    }
    ContinueModelGesture();
}

s32 RunMenuFrame(void)
{
    s32 flags;

    UpdateMenus();
    if (g_flags & 0x40000000) {
        g_menuSoundsLoaded = 0;
        return 1;
    }
    switch (g_menuState) {
    case 1:
        g_menuState = 2;
        return 0;
    case 2:
        UpdateMenuModel();
        if (g_backgroundPicture != 0) {
            StepModelMove();
        }
        return 0;
    case 3:
        flags = g_flags2;
        if (flags & 0x20000) {
            g_flags2 = flags | 0x0C000000;
            CloseMenuScreens();
        } else {
            CloseMenuScreens();
            FadeOutMusic();
            FadeOutScreen(0);
            CloseMenuMusic();
        }
        g_menuSoundsLoaded = 0;
        func_8005D8DC();
        StartScreenFade(0);
        break;
    case 4:
        CloseMenuScreens();
        FadeOutMusic();
        FadeOutScreen(0);
        CloseMenuMusic();
        break;
    default:
        return 1;
    }
    g_menuChoice = NULL;
    return 1;
}

/* Counts down to the demo, starts it, and ends it when a button is pressed. Returns 1 when
 * another picture has to be shown first. */
s8 UpdateDemo(void)
{
    s32 picture;

    if (!(g_flags & 0x1010000)) {
        if (g_demoTimer == -8) {
            func_8005DB14();
            g_fadeColor = 0;
            PlayMovie(3, 0, 1);
            g_flags = (g_flags & 0xF7FFFFFF) | 0x8000;
            return 1;
        }
        if (g_demoTimer == -9) {
            g_demoIntroFrames++;
            if (!(g_demoIntroFrames & 3)) {
                picture = 2;
                if (g_demoIntroFrames == 12) {
                    g_demoIntroFrames = 0;
                    g_fadeColor = 0;
                    picture = 4;
                } else {
                    g_fadeColor = 0xFFFFFF;
                }
                func_8005DB14();
                PlayMovie(picture, g_fadeColor, 1);
                g_flags = (g_flags & 0xF7FFFFFF) | 0x8000;
                return 1;
            } else {
                s32 unlocked = g_flags2 & 0x6000;

                g_flags2 &= ~0x6000;
                SetSelectableCharacters(0, (s8 *)0, 0);
                SetSelectableCharacters(1, (s8 *)1, 0);
                g_demoTimer = 900;
                g_flags2 |= unlocked;
                g_savedDifficulty = g_settings.unk00;
                g_settings.unk00 = 2;
                g_levelId = NextRandom() % 14;
                ClearStageList();
                ResetSceneLoad();
                g_sideCount = 2;
                g_flags |= 0x101100C;
            }
        } else if (g_demoTimer != 0) {
            g_demoTimer--;
            if (g_demoTimer == 0 || (g_flags & 0xE00) || g_padButtons[0] != 0 ||
                g_padButtons[1] != 0) {
                FadeOutMusic();
                g_flags |= 0x40;
                g_settings.unk00 = g_savedDifficulty;
                g_demoTimer = -1;
                g_flags &= 0xF7FFF1FF;
                g_fadeColor = 0;
                g_flags |= 0x8000;
            }
        }
    }
    return 0;
}
