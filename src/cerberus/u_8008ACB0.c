#include "common.h"
#include "scratch.h"
#include "frontend_imports.h"
#include "u_8007EC44.h"
#include "sdk.h"
#include "u_8008ACB0.h"
#include "u_8009CC78.h"
#include "u_8009D0BC.h"
#include "settings.h"
#include "u_80037384.h"
#include "u_80038560.h"
#include "u_800386AC.h"
#include "u_8005CCB0.h"
#include "u_8006082C.h"
#include "u_8009794C.h"
#include "u_80098270.h"
#include "u_800539F8.h"
#include "u_8005A098.h"
#include "u_8005E2E4.h"
#include "u_80082498.h"
#include "u_80099C40.h"
#include "u_800837B0.h"
#include "u_80079138.h"
#include "u_8006F3AC.h"

s8 *D_800DE80C;

s8 D_800DE800[4];
s8 D_800DE808;
s8 D_800DE8B8;
s8 D_800DE8C0;
s8 D_800DE99C;
s8 D_800DE9B8;
s8 D_800DE7F4; /* how much of D_800C9FD0 has been pressed */
s32 D_800DE6C8;
s8 D_800DE7F8;  /* the difficulty, kept while the demo runs */
s8 D_800DE7FC;
s16 D_800DE810; /* frames until the demo starts, or -1 */

void func_8008ACB0(s32 a)
{
    s32 header;
    s32 i;

    SetSoundBankSlot(8);
    header = (s32)g_fileData + GetFileOffset(g_nextFile++);
    OpenMusic(header, (s32)g_fileData + GetFileOffset(g_nextFile++), a, &D_800E0AD4);
    D_800DE800[0] = D_800E0AD4.track.seq;
    for (i = 1; i < 4; i++) {
        D_800DE800[i] = SsSeqOpen((u32 *)(g_fileData + GetFileOffset(g_nextFile++)),
                                  D_800E0AD4.track.vab);
    }
}

__inline__ void func_8008ADB0(void)
{
    s32 i;

    StopMusic();
    if (D_800E0AD4.track.vab != -1) {
        for (i = 1; i < 4; i++) {
            SsSeqClose(D_800DE800[i]);
        }
        CloseMusic(&D_800E0AD4);
    }
    CloseMusic(&D_800E0AC0);
}

void func_8008AE30(void)
{
    D_800DE80C = NULL;
    D_800DE63C = 0;
}

/* No bank of sounds and no sequence is open. -1 is in a local to match. */
#define FORGET_MUSIC()                                                        \
    do {                                                                      \
        s8 none = -1;                                                         \
        s32 i = 3;                                                            \
        s8 *sequence = &D_800DE800[3];                                        \
                                                                              \
        D_800E0AD4.track.vab = -1;                                            \
        for (; i >= 0; i--) {                                                 \
            *sequence-- = none;                                               \
        }                                                                     \
    } while (0)

/* Waits until the picture is loaded and finds it in the file. */
#define WAIT_FOR_PICTURE()                                                    \
    do {                                                                      \
        while (!IsReadDone()) {                                            \
        }                                                                     \
        D_800DE9A8 = D_800DE998 + GetFileOffset(0);                           \
    } while (0)

/* The settings that the start-up program left in memory. */
#define BOOT_SETTINGS ((Settings *)0x80018458)

/* The title screen: "start" or "continue". Returns 1 to go on to the menus, and 0 when the player
 * waited too long (the demo starts) or chose to continue. */
s8 func_8008AE44(void)
{
    SheetRef sheets[2];
    PingPong glow;
    Picture *picture;
    s32 remaining;
    s32 frames;
    s8 choice;
    u32 now;
    s32 level;

    LoadSavedGame(1);
    if (g_settings.levels[1] == 11 || g_settings.levels[4] == 11) {
        ReadPackageFile(3, g_loadBuffer + 0x26800, 1);
    } else {
        ReadPackageFile(2, g_loadBuffer + 0x26800, 1);
    }
    LoadVramArea(g_loadBuffer + (GetFileOffset(1) + 0x26800), 0, 0);
    g_fileData = g_loadBuffer + (GetFileOffset(1) + 0x26800) + GetFileSize(1);
    if (D_800DE808 == 0) {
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
    if (D_800DE808 == 0) {
        D_800DE808 = 1;
        while (!IsSampleTransferDone()) {
        }
    }
    SetSoundBankSlot(7);
    OpenMusic((s32)g_fileData + GetFileOffset(g_nextFile++),
                  (s32)g_fileData + GetFileOffset(g_nextFile++), 0, &D_800E0AC0);
    FORGET_MUSIC();
    D_800DE998 = (s32)(g_loadBuffer + 0x26800);
    g_fileTable = (PkgEntry *)D_800DE998;
    WAIT_FOR_PICTURE();
    StartMusic(&D_800E0AC0);
    choice = 1;
    func_8005AFEC(g_fadeColor);
    frames = 960;
    now = SCRATCHPAD->ticks;
    remaining = 30;
    func_8005E9FC(&glow, 15, 0x50005, 0x800000);
    do {
        BeginFrame();
        LoadBackground(D_800DE9A8);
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
            level = func_8005EA70(&glow);
            if (!choice) {
                level = level * 100 >> 7; /* the lower line is darker */
            }
            g_drawColor = GREY(level);
            if (choice) {
                func_8004045C(&sheets[0], 0, &picture);
                DrawImage(XY(71, 148), 0, (s32)picture, 2);
            } else {
                func_8004045C(&sheets[1], 0, &picture);
                DrawImage(XY(24, 177), 0, (s32)picture, 2);
            }
        }
        g_drawColor = 0;
        if (D_800DE9BD != 0) {
            func_8005B010();
        }
        EndFrame();
        frames--;
        now = WaitTimedStep(now, &remaining);
    } while (frames > 0);
    func_800401DC(sheets, 2);
    func_80037624();
    if (frames == 0) {
        g_flags = (g_flags | 0x08000000) & ~0x8000;
        FadeOutMusic();
        func_80037710(0);
        func_8008ADB0();
        D_800DE808 = 0;
        func_8005D8DC();
        func_8005AFEC(0);
        D_800DE810 = -9;
        return 0;
    }
    if (!choice) {
        func_80037600(6, (s32)(g_loadBuffer + 0x26800));
        FadeOutMusic();
        func_80037710(0);
        WAIT_FOR_PICTURE();
        g_fadeColor = 0;
        if (D_800DE9A8 != 0) {
            func_80037644(D_800DE9A8, 0);
        }
        func_8008ADB0();
        D_800DE808 = 0;
        func_80037624();
        g_flags |= 0x40000000;
        func_80083B68(BOOT_SETTINGS);
        return 0;
    }
    func_80037710(0);
    func_8005AFEC(0);
    return 1;
}

/* Picks a random level other than `previous`. With 14 or 16 levels every pick will do. To match,
 * the two counts are a switch, the answer goes through `result`, and 15 is pick++. */
__inline__ u32 func_8008B52C(u32 previous)
{
    u32 count = D_800DE8B8 - 2;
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
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008ACB0", func_8008B5E4);
#else
/* What is left: next is in v1, the original has it in a0 (4 words). Tried: other ways and orders to
 * compute it, reusing dy, s8, nested ifs, inline functions for the index and the test, loops around
 * the statements, 18000 random changes. Something else must be in v1 while next is in use. */
void func_8008B5E4(s8 *choice, s32 count)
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
        if (dx > 0 && D_800DE660 < column) {
            D_800DE660++;
        }
        if (dx < 0 && column < D_800DE660 - 1) {
            D_800DE660--;
        }
    }
}
#endif

__inline__ void func_8008B80C(s32 value)
{
    D_800DE688 = value;
    func_8007F7B0();
    if (D_800DE67C == 0) {
        D_800DE67C = 12;
    } else if (D_800DE640 != 4) {
        D_800DE67C = 1;
        D_800DE680 = 1;
    }
    func_8007F7B0();
}

/* A loop, as in the original: without it the next address is loaded too early. */
#define SET_LOAD_ADDRESS(address)                                             \
    do {                                                                      \
        D_800DE998 = (address);                                               \
    } while (0)

/* Loads the menu again after a game, at the screen where the player left it. */
void func_8008B888(s32 screen)
{
    ReadPackageFile(4, g_loadBuffer + 0x26800, 1);
    SetSoundBankSlot(7);
    TransferSamples(g_loadBuffer + (GetFileOffset(0) + 0x26800), GetFileSize(0));
    g_fileData = g_loadBuffer;
    ReadPackageFile(5, g_loadBuffer, 1);
    g_nextFile = 1;
    while (!IsSampleTransferDone()) {
    }
    SetSoundBankSlot(7);
    OpenMusic((s32)g_fileData + GetFileOffset(g_nextFile++),
                  (s32)g_fileData + GetFileOffset(g_nextFile++), 0, &D_800E0AC0);
    FORGET_MUSIC();
    D_800DE63C = 1;
    D_800DE654 = 2;
    func_8007EDC8();
    func_80081688();
    D_800DE80C = &D_800E0AE8[0].unk00;
    *D_800DE80C = 0;
    D_800E0AE8[0].unk01 = screen - 1;
    D_800DE8FC = (screen - 1) * 2 + 1;
    D_800DE8E8 = -1;
    D_800DE910 = -1;
    D_800DE974 = 1;
    D_800DE6C8 = screen - 1;
    D_800DE648 = screen;
    D_800DE650 = screen;
    D_800DE80C = &D_800E0AE8[0].unk03;
    *D_800DE80C = screen;
    FillData(D_800E0AE8[0].unk04, 0xFF, 2);
    D_800DE640 = 0;
    D_800DE684 = -1;
    D_800DE638 = 0;
    func_8007F868();
    func_8007F0B4(D_800DE648);
    while (!IsReadDone()) {
    }
    LoadVramArea(g_loadBuffer + (GetFileOffset(1) + 0x26800), D_800DE648 + 6, 1);
    SET_LOAD_ADDRESS(g_loadBuffer + 0x26800);
    StartMusic(&D_800E0AC0);
    while (!IsReadDone()) {
    }
    D_800DE9A8 = (s32)(D_800DE998 + GetFileOffset(0));
    if (D_800DE648 != -1) {
        SwitchMusicSequence(D_800DE800[D_800DE648]);
    }
    func_8007FA38();
    func_8005F01C(g_cameras, 0x1825E6);
    func_8005AFEC(0);
    D_800DE650 = -1;
    D_800DE654 = 0;
    D_800DE8C8 = -1;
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
        D_800DE658 = 0;                                                       \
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
            if (D_800DE80C[0] == 0) {                                         \
                QueueBankSfx(D_800DE8E0, 5);                                 \
            } else {                                                          \
                QueueBankSfx(D_800DE8E0, 2);                                 \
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
    if (previous != D_800DE80C[1] && D_800DE680 == 0 && previous != -1) {
        func_8007F3E4(D_800DE80C[1], previous);
        D_800DE684 = D_800DE80C[1];
        D_800DE80C[1] = previous;
    }
    if (D_800DE684 == -1) {
        D_800DE684 = D_800DE80C[1];
    }
    if (D_800DE680 != 0) {
        D_800DE680--;
        if (D_800DE680 == 0) {
            D_800DE80C[1] = D_800DE684;
        }
    }
}

/* Follows the secret sequence of buttons. Returns 1 at its end. */
static __inline__ s32 CheckSequence(void)
{
    s32 pressed = g_padButtons[0] & ~g_lastPadButtons[0];

    if ((pressed & D_800C9FD0[D_800DE7F4]) == D_800C9FD0[D_800DE7F4]) {
        D_800DE7F4++;
    } else if (pressed != 0) {
        D_800DE7F4 = 0;
    }
    if ((u8)D_800DE7F4 == 12) {
        D_800DE7F4 = 0;
        return 1;
    }
    return 0;
}

/* Goes back to the menu before this one. */
static __inline__ void LeaveMenu(void)
{
    func_80037624();
    func_80037710(0);
    func_8007EBD4(0);
    func_8007EC0C(1);
    D_800DE650 = -1;
    D_800DE654 = 1;
    D_800DE638 = 1;
    D_800DE8C8 = -2;
    D_800DE684 = -1;
    D_800DE8E8 = D_800DE8FC + 1;
    if (D_800DE6C8 != -1) {
        D_800DE640 = D_800DE6C8;
    }
    if (D_800DE80C != NULL) {
        func_8007EC44(D_800DE648);
        D_800DE648 = D_800DE80C[-3];
        SwitchMusicSequence(D_800DE800[D_800DE648]);
    }
}

/* Shows the character again and stops the change of a line. */
static __inline__ void ShowModelAgain(void)
{
    func_8007EBD4(1);
    func_8007F868();
    D_800DE67C = 0;
    D_800DE680 = 0;
    D_800DE9A0 = 0;
}

/* Loads the picture behind a menu, after the file with all of them. */
#define LOAD_BACKGROUND(picture)                                              \
    do {                                                                      \
        LoadVramArea(g_loadBuffer + (GetFileOffset(1) + 0x26800), (picture), 1);\
        D_800DE998 = (s32)(g_loadBuffer + 0x26800);                             \
    } while (0)

/* Starts the action of the chosen line, 12 frames from now. */
static __inline__ void StartChange(void)
{
    if (D_800DE67C == 0) {
        D_800DE67C = 12;
    }
    func_8007F7B0();
}

/* Changes the value of the chosen line. A second press while it moves makes it move at once. */
static __inline__ void ChangeValue(void)
{
    if (PRESSED_NOW(0x8000)) {
        D_800DE688 = -1;
    } else {
        D_800DE688 = 1;
    }
    if (D_800DE67C == 0) {
        D_800DE67C = 12;
    } else {
        D_800DE67C = 1;
        D_800DE680 = 1;
    }
    func_8007F7B0();
}

/* Of strategy mode: 0 to 2. A loop, so that the flags are stored first. */
#define SET_DIFFICULTY(level)                                                 \
    do {                                                                      \
        g_settings.unk00 = g_settings.unk01[0] = (level);                     \
    } while (0)

/* One frame of the menus. */
void func_8008BBB8(void)
{
    s32 previous;
    s32 step;
    s8 *choice;
    s32 lines; /* in the menu that is shown */

    if (D_800DE80C == NULL) {
        if (D_800DE63C == 0) {
            if (g_flags2 & 0x400000) {
                UNLOCK_LEVEL();
                func_8008B888(2);
                return;
            }
            if (D_800DE810 == -8) {
                D_800DE810 = 0;
                func_8008B888(3);
                return;
            }
            if (func_8008AE44()) {
                func_8007EDC8();
                SwitchMusicSequence(D_800DE800[0]);
                func_80081688();
                D_800DE80C = &D_800E0AE8[0].unk00;
                *D_800DE80C = 0;
                FillData((u8 *)D_800DE80C + 1, 0xFF, 2);
                D_800DE8E8 = -1;
                D_800DE8C8 = -2;
                D_800DE910 = -2;
                D_800DE8FC = -1;
                D_800DE974 = 0;
                D_800DE640 = 0;
                D_800DE684 = -1;
                D_800DE638 = 1;
                D_800DE65C = 0;
            }
            return;
        }
        D_800DE80C = &D_800E0AE8[0].unk03;
    } else if (D_800DE63C == 0) {
        D_800DE63C = 1;
        return;
    } else if (PRESSED_NOW(0x40) && (D_800DE654 == 1 || D_800DE8FC == -1)) {
        if (D_800DE638 == 1) {
            D_800DE638 = 2;
        }
        return;
    }
    if (D_800DE654 == 1) {
        return;
    }
    if (D_800DE654 == 2) {
        if (D_800DE650 != -1) {
            D_800DE80C += 3;
            *D_800DE80C = D_800DE650;
            FillData((u8 *)D_800DE80C + 1, 0xFF, 2);
        } else {
            D_800DE80C -= 3;
        }
        if (D_800DE8FC == 0 || D_800DE8FC == 2 || D_800DE8FC == 4 || D_800DE8FC == 6) {
            D_800DE8E8 = 7;
        }
        if (D_800DE650 == 1 || D_800DE650 == 2 || D_800DE650 == 3) {
            D_800DE648 = D_800DE650;
            D_800DE640 = D_800DE80C[1];
            func_8007F868();
            func_8007F0B4(D_800DE648);
            func_80037710(0);
            while (!IsReadDone()) {
            }
            LoadSavedGame(1);
            LOAD_BACKGROUND(D_800DE648 + 6);
            while (!IsReadDone()) {
            }
            D_800DE9A8 = D_800DE998 + GetFileOffset(0);
            if (D_800DE648 != -1) {
                SwitchMusicSequence(D_800DE800[D_800DE648]);
            }
            func_8007FA38();
            if (D_800DE648 == 3) {
                func_80083B68(&D_800E0AB0);
            }
            func_8005AFEC(0);
        }
        D_800DE650 = -1;
        D_800DE654 = 0;
        return;
    }
    if (D_800DE80C[0] == 0) {

        previous = D_800DE80C[1];

        D_800DE8B8 = 3;
        if (D_800DE974 != 0) {
            step = 0;
            choice = D_800DE80C + 1;
            lines = 3;
            STEP_CHOICE(choice, lines)
        }
        if (previous != D_800DE80C[1] && D_800DE8C8 != -2) {
            D_800DE8C8 = 0;
        }
        if (D_800DE8C8 == -2) {
            D_800DE8C8 = -1;
        }
        D_800DE648 = 0;
        D_800DE640 = D_800DE80C[1];
        if (PRESSED_NOW(0x10)) {
            QueueBankSfx(g_menuSounds, 1);
            FlushSfxQueue();
            D_800DE63C = 4;
            return;
        }
        if (PRESSED_NOW(0x40)) {
            if (D_800DE638 == 1) {
                D_800DE638 = 2;
                return;
            }
            D_800DE6C8 = D_800DE80C[1];
            QueueBankSfx(D_800DE8E0, 6);
            D_800DE8C8 = -2;
            D_800DE650 = D_800DE80C[1] + 1;
            if (D_800DE650 == 1) {
                D_800DE8B8 = 3;
            } else if (D_800DE650 == 2) {
                D_800DE8B8 = 12;
            }
            D_800DE654 = 1;
            D_800DE8E8 = D_800DE80C[1] * 2 + 1;
            D_800DE638 = 1;
            D_800DE67C = 0;
            D_800DE680 = 0;
            D_800DE9A0 = 0;
        }
        return;
    } else if (D_800DE80C[0] == 1) {
        previous = D_800DE80C[1];
        lines = 3;
        if (D_800DE67C != 0) {
            D_800DE67C--;
            if (D_800DE67C == 0) {
                if (D_800DE684 == 0) {
                    D_800DE668 += D_800DE688;
                    if (D_800DE668 < 0) {
                        D_800DE668 = 8;
                    } else if (D_800DE668 > 8) {
                        D_800DE668 = 0;
                    }
                } else if (D_800DE684 == 1) {
                    s32 level = g_settings.unk01[1] + D_800DE688;

                    if (level < 0) {
                        level = 3;
                    } else if (level > 3) {
                        level = 0;
                    }
                    g_settings.unk01[1] = level;
                } else if (D_800DE684 == 2) {
                    if (D_800DE668 == 0 || D_800DE668 == 2 || D_800DE668 == 6) {
                        func_800632F4(0, (s8 *)0, 0);
                    } else if (D_800DE668 == 1 || D_800DE668 == 3 || D_800DE668 == 5) {
                        func_800632F4(0, (s8 *)1, 0);
                    } else {
                        func_800632F4(0, (s8 *)2, 0);
                    }
                    if (D_800DE668 == 1 || D_800DE668 == 2 || D_800DE668 == 8) {
                        func_800632F4(1, (s8 *)0, 0);
                    } else if (D_800DE668 == 0 || D_800DE668 == 3 || D_800DE668 == 7) {
                        func_800632F4(1, (s8 *)1, 0);
                    } else {
                        func_800632F4(1, (s8 *)2, 0);
                    }
                    g_flags &= ~0xC;
                    if (g_settings.unk01[1] != 0) {
                        g_flags |= 8;
                        g_settings.unk00 = g_settings.unk01[1] - 1;
                    }
                    D_800DE80C += 3;
                    *D_800DE80C = 4;
                    D_800DE8B8 = 16;
                    if (g_flags2 & 0x8000) {
                        D_800DE8B8 = 17;
                    }
                    if (g_flags2 & 0x10000) {
                        D_800DE8B8++;
                    }
                    FillData((u8 *)D_800DE80C + 1, 0xFF, 2);
                    D_800DE80C[1] = D_800DE664;
                    D_800DE640 = D_800DE80C[1];
                    D_800DE660 = D_800DE80C[1] / 2 + 1;
                    if (D_800DE660 > (D_800DE8B8 + 1) / 2 - 1) {
                        D_800DE660 = (D_800DE8B8 + 1) / 2 - 1;
                    }
                    func_80037624();
                    func_8007F0B4(4);
                    func_80037710(0);
                    func_8007EC44(1);
                    while (!IsReadDone()) {
                    }
                    LOAD_BACKGROUND(10);
                    func_8007EC0C(1);
                    WAIT_FOR_PICTURE();
                    D_800DE648 = 4;
                    func_8005AFEC(0);
                    return;
                }
            }
        } else {
            step = 0;
            choice = D_800DE80C + 1;
            STEP_CHOICE(choice, lines)
        }
        D_800DE648 = 1;
        MoveChoice(previous);
        D_800DE640 = D_800DE80C[1];
        if (CheckSequence()) {
            if (D_800DE684 == 0) {
                D_800DE8C0 = 1;
                g_flags2 |= 0x6000;
            } else if (D_800DE684 == 2) {
                D_800DE99C = 1;
                g_flags2 |= 0x18000;
            }
        }
        if (PRESSED_NOW(0x10)) {
            QueueBankSfx(g_menuSounds, 1);
            LeaveMenu();
            return;
        }
        if (D_800DE684 == 0 || D_800DE684 == 1) {
            if (PRESSED_NOW(0xA000)) {
                ChangeValue();
                return;
            }
        } else if (PRESSED_NOW(0x40)) {
            StartChange();
            return;
        }
    } else if (D_800DE80C[0] == 2) {
        previous = D_800DE80C[1];
        lines = 4;
        if (D_800DE67C != 0) {
            D_800DE67C--;
            if (D_800DE67C == 0) {
                if (D_800DE684 == 0) {
                    D_800DE658 += D_800DE688;
                    if (D_800DE658 < 0) {
                        D_800DE658 = D_800DE8B8 - 1;
                    } else if (D_800DE658 >= D_800DE8B8) {
                        D_800DE658 = 0;
                    }
                } else if (D_800DE684 == 1) {
                    s32 level = g_settings.unk03 + D_800DE688;

                    if (level < 0) {
                        level = 6;
                    } else if (level > 6) {
                        level = 0;
                    }
                    g_settings.unk03 = level;
                } else if (D_800DE684 == 2) {
                    func_8007EC0C(1);
                    func_80095C98(0);
                    do {
                        UpdateLoadGameScreen();
                    } while (g_flags2 & 8);
                    if (g_flags & 0x4200000) {
                        func_80037624();
                        D_800DE63C = 3;
                        g_flags &= ~0x8000;
                        return;
                    }
                    if (g_flags2 & 0x200000) {
                        do {
                            func_80082D90();
                        } while (g_flags2 & 0x200000);
                        UNLOCK_LEVEL();
                    }
                    ShowModelAgain();
                } else if (D_800DE684 == 3) {
                    s32 level;

                    g_levelId = D_800DE658 + 200;
                    func_800387E8();
                    ResetSceneLoad();
                    D_800DE63C = 3;
                    g_flags = (g_flags | 0x210000) & ~0x8000;
                    func_80037624();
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
                            func_8003C778(g_levelId - 1);
                            g_flags2 |= 0x40000;
                        }
                    }
                }
            }
            return;
        }
        step = 0;
        choice = D_800DE80C + 1;
        STEP_CHOICE(choice, lines)
        D_800DE648 = 2;
        MoveChoice(previous);
        D_800DE640 = D_800DE80C[1];
        if (D_800DE65C != 0) {
            if (PRESSED_NOW(0x40)) {
                QueueBankSfx(g_menuSounds, 2);
                D_800DE65C = 0;
            }
        } else {
            if (CheckSequence() && D_800DE684 == 0) {
                D_800DE9B8 = 1;
            }
            if (PRESSED_NOW(0x10)) {
                QueueBankSfx(g_menuSounds, 1);
                LeaveMenu();
                return;
            }
            if (D_800DE684 == 0 || D_800DE684 == 1) {
                if (PRESSED_NOW(0xA000)) {
                    ChangeValue();
                    return;
                }
            } else if (PRESSED_NOW(0x40)) {
                if (D_800DE9B8 == 0 && D_800DE684 == 3 &&
                    g_settings.levels[g_settings.unk03] + 1 < D_800DE658) {
                    D_800DE65C = 1;
                    QueueBankSfx(D_800DE8E0, 1);
                    return;
                }
                StartChange();
                return;
            }
        }
    } else if (D_800DE80C[0] == 4) {
        func_8008B5E4(D_800DE80C + 1, D_800DE8B8);
        D_800DE640 = D_800DE80C[1];
        D_800DE664 = D_800DE80C[1];
        D_800DE648 = 4;
        if (PRESSED_NOW(0x10)) {
            QueueBankSfx(g_menuSounds, 1);
            func_80037624();
            func_8007F0B4(1);
            func_80037710(0);
            func_8007EC44(4);
            while (!IsReadDone()) {
            }
            LOAD_BACKGROUND(7);
            WAIT_FOR_PICTURE();
            D_800DE648 = 1;
            func_8005AFEC(0);
            D_800DE650 = -1;
            D_800DE654 = 0;
            D_800DE8E8 = -1;
            D_800DE80C -= 3;
            D_800DE640 = D_800DE80C[1];
            ShowModelAgain();
            return;
        }
        if (PRESSED_NOW(0x40)) {
            QueueBankSfx(g_menuSounds, 2);
            func_80037624();
            D_800DE63C = 3;
            g_flags &= ~0x8000;
            g_levelId = D_800DE80C[1] - 2;
            if (g_levelId == -2) {
                func_800386AC(1);
                g_levelId = func_800387F8();
            } else {
                func_800387E8();
                if (g_levelId == -1) {
                    g_levelId = func_8008B52C(-1);
                } else if (g_levelId == 14 && D_800DE8B8 != 18 && (g_flags2 & 0x10000)) {
                    g_levelId++;
                }
            }
            D_800DDD30 = 2;
            ResetSceneLoad();
            g_flags |= 0x10C00;
        }
        return;
    } else if (D_800DE80C[0] == 3) {
        s32 count; /* as lines, but the match needs a variable of its own */

        previous = D_800DE80C[1];
        count = 5;
        if (D_800DE67C != 0) {
            D_800DE67C--;
            if (D_800DE67C == 0) {
                if (D_800DE684 == 0) {
                    if (D_800DE688 == 1) {
                        func_800837B0(1);
                    } else {
                        func_800837B0(-1);
                    }
                } else if (D_800DE684 == 1) {
                    if (D_800DE688 == 1) {
                        func_80083840(1);
                    } else {
                        func_80083840(-1);
                    }
                } else if (D_800DE684 == 2) {
                    func_800838E8();
                } else if (D_800DE684 == 3) {
                    LeaveMenu();
                    D_800DE810 = -8;
                    D_800DE63C = 3;
                    g_flags = (g_flags | 0x08000000) & ~0x8000;
                } else if (D_800DE684 == 4) {
                    LeaveMenu();
                    return;
                }
                D_800DE688 = 0;
            }
        } else {
            step = 0;
            choice = D_800DE80C + 1;
            STEP_CHOICE(choice, count)
        }
        MoveChoice(previous);
        D_800DE640 = D_800DE80C[1];
        D_800DE648 = 3;
        if (PRESSED_NOW(0x10)) {
            func_80083ADC(&D_800E0AB0);
            QueueBankSfx(g_menuSounds, 1);
            LeaveMenu();
            return;
        }
        if (D_800DE684 == 0) {
            if (PRESSED_NOW(0x8000)) {
                func_8008B80C(-1);
            } else if (PRESSED_NOW(0x2000)) {
                func_8008B80C(1);
            }
        } else if (D_800DE684 == 1) {
            if (PRESSED_NOW(0x8000)) {
                func_8008B80C(-1);
            } else if (PRESSED_NOW(0x2000)) {
                func_8008B80C(1);
            }
        } else if (D_800DE684 == 2) {
            if (PRESSED_NOW(0x2000) || PRESSED_NOW(0x8000)) {
                func_8008B80C(1);
            }
        } else if (D_800DE684 == 3) {
            if (PRESSED_NOW(0x40)) {
                func_8008B80C(1);
            }
        } else if (D_800DE684 == 4) {
            if (PRESSED_NOW(0x40)) {
                func_8008B80C(1);
            }
        }
    } else {
        return;
    }
    func_8008199C();
}

s32 func_8008DDAC(void)
{
    s32 flags;

    func_8008BBB8();
    if (g_flags & 0x40000000) {
        D_800DE808 = 0;
        return 1;
    }
    switch (D_800DE63C) {
    case 1:
        D_800DE63C = 2;
        return 0;
    case 2:
        func_8007F1E0();
        if (D_800DE9A8 != 0) {
            func_8007F8A8();
        }
        return 0;
    case 3:
        flags = g_flags2;
        if (flags & 0x20000) {
            g_flags2 = flags | 0x0C000000;
            func_8007ECE4();
        } else {
            func_8007ECE4();
            FadeOutMusic();
            func_80037710(0);
            func_8008ADB0();
        }
        D_800DE808 = 0;
        func_8005D8DC();
        func_8005AFEC(0);
        break;
    case 4:
        func_8007ECE4();
        FadeOutMusic();
        func_80037710(0);
        func_8008ADB0();
        break;
    default:
        return 1;
    }
    D_800DE80C = NULL;
    return 1;
}

/* Counts down to the demo, starts it, and ends it when a button is pressed. Returns 1 when
 * another picture has to be shown first. */
s8 func_8008DFC8(void)
{
    s32 picture;

    if (!(g_flags & 0x1010000)) {
        if (D_800DE810 == -8) {
            func_8005DB14();
            g_fadeColor = 0;
            PlayMovie(3, 0, 1);
            g_flags = (g_flags & 0xF7FFFFFF) | 0x8000;
            return 1;
        }
        if (D_800DE810 == -9) {
            D_800DE7FC++;
            if (!(D_800DE7FC & 3)) {
                picture = 2;
                if (D_800DE7FC == 12) {
                    D_800DE7FC = 0;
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
                func_800632F4(0, (s8 *)0, 0);
                func_800632F4(1, (s8 *)1, 0);
                D_800DE810 = 900;
                g_flags2 |= unlocked;
                D_800DE7F8 = g_settings.unk00;
                g_settings.unk00 = 2;
                g_levelId = NextRandom() % 14;
                func_800387E8();
                ResetSceneLoad();
                D_800DDD30 = 2;
                g_flags |= 0x101100C;
            }
        } else if (D_800DE810 != 0) {
            D_800DE810--;
            if (D_800DE810 == 0 || (g_flags & 0xE00) || g_padButtons[0] != 0 ||
                g_padButtons[1] != 0) {
                FadeOutMusic();
                g_flags |= 0x40;
                g_settings.unk00 = D_800DE7F8;
                D_800DE810 = -1;
                g_flags &= 0xF7FFF1FF;
                g_fadeColor = 0;
                g_flags |= 0x8000;
            }
        }
    }
    return 0;
}
