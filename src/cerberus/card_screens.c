#include "common.h"
#include "card_menu.h"
#include "u_8005A098.h"
#include "scratch.h"
#include "sfx_queue.h"
#include "u_8005CCB0.h"
#include "settings_changes.h"
#include "movie.h"
#include "card_screens.h"
#include "draw_2d.h"
#include "frame.h"
#include "pad.h"
#include "package_file.h"

char *g_saveFileName;

#define PRESSED(player) (g_padButtons[player] & ~g_lastPadButtons[player])
#define GREY(level) (((level) & 0xFF) << 16 | ((level) & 0xFF) << 8 | (level) | 0x80000000)

static inline void ResetStatus(s8 status)
{
    g_cardMenu.choice = 0;
    g_cardMenu.status = status;
}

/* The bottom of the screen: a message, or else what the buttons do. action is what the cross button
 * does, if anything, and starts at x. */
static inline void ShowFooter(char *message, char *action, s32 x)
{
    if (message != NULL) {
        DrawShadowedText(XY(160, 195), message, 9, g_fontSheets);
    } else {
        if (action != NULL) {
            DrawnImage *image;

            GetSheetImage(D_8011BF50, 0, &image);
            DrawShadowedImage(XY(x, 213), 0, image, 0);
            x += IMAGE_WIDTH(image) + 4;
            x = DrawShadowedText(XY(x & 0xFFFF, 215), action, 8, g_fontSheets) + 8;
        }
        DrawExitPrompt(x);
        if (PRESSED(g_cardMenu.player) & 0x10) {
            QueueBankSfx(g_menuSounds, 1);
            g_cardMenu.flags &= ~CARD_OPEN;
        }
    }
}

static inline void SwitchColumn(s32 pressed)
{
    if (pressed & 0xA000) {
        g_cardMenu.choice ^= 1;
    }
}

static inline void MoveChoice(u16 pressed)
{
    if (pressed & 0xF000) {
        QueueBankSfx(g_menuSounds, 0);
        SwitchColumn(pressed);
        if (pressed & 0x5000) {
            g_cardMenu.choice ^= 2;
        }
    }
}

#define SWITCH_ANSWER(answer)                                                                      \
    do {                                                                                           \
        QueueBankSfx(g_menuSounds, 0);                                                              \
        (answer) = 1 - (answer);                                                                   \
    } while (0)

/* What is forgotten when the card changes, and when formatting starts. */
#define CARD_STATE                                                                                 \
    (CARD_LISTED | CARD_SAVE | CARD_BUSY | CARD_FORMAT | CARD_ASK_FORMAT | CARD_ASK_OVERWRITE |    \
     CARD_SAVING | CARD_CREATING | CARD_FULL)
#define CARD_FORMAT_STATE (CARD_LISTED | CARD_FORMAT | CARD_ASK_FORMAT | CARD_ASK_OVERWRITE)

/* Draws the two answers. chosen is 0 for yes and 1 for no. */
static inline void DrawAnswers(s32 chosen, s32 colour)
{
    if (chosen == 0) {
        g_drawColor = colour;
    } else {
        g_drawColor = 0x80404040;
    }
    DrawShadowedText(XY(140, 201), g_yesText, 9, g_fontSheets);
    g_drawColor = 0;
    if (chosen == 1) {
        g_drawColor = colour;
    } else {
        g_drawColor = 0x80404040;
    }
    DrawShadowedText(XY(180, 201), g_noText, 9, g_fontSheets);
    g_drawColor = 0;
}

/* Asks a yes or no question. */
#define ASK(question, answer, colour)                                                              \
    {                                                                                              \
        DrawShadowedText(XY(160, 189), question, 9, g_fontSheets);                                 \
        if (PRESSED(g_cardMenu.player) & 0xA000) {                                                 \
            SWITCH_ANSWER(answer);                                                                 \
        }                                                                                          \
        DrawAnswers(answer, colour);                                                               \
    }

/* The memory card's load screen, called for every frame. */
void UpdateLoadGameScreen(void)
{
    s32 result; /* of the card, then the colour of the chosen slot */
    s32 pressed;

    if (!(g_flags2 & 8)) {
        if (g_flags & 0x8000) {
            StartFileLoad(7, g_loadBuffer + 0x26800);
            g_cardMenu.buffer =
                (SaveBlock *)(g_loadBuffer + (GetFileOffset(0) + 0x26800) + GetFileSize(0));
        } else {
            StartFileLoad(7, g_loadBuffer + 0x42000);
            g_cardMenu.buffer = (SaveBlock *)(g_loadBuffer + 0x69100);
        }
        ResetStatus(-2);
        g_cardMenu.unk09 = -1;
        g_cardMenu.unk08 = 0;
        g_cardMenu.flags = CARD_OPEN;
        g_flags2 = (g_flags2 | 8) & ~0x1000000;
        InitPingPong(&g_cardMenu.glow, 7, 0x70000, 0xFF0055);
        func_800C25A4(OnCardCommandDone);
        func_800C1770(0);
        FadeOutScreen(0);
        while (!IsReadDone()) {
        }
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        StartScreenFade(0);
    }
    ReadControllers(1);
    if (!(g_cardMenu.flags & CARD_LOADED)) {
        if (g_cardMenu.flags & CARD_ANSWERED) {
            g_cardMenu.flags &= ~CARD_ANSWERED;
            result = g_cardMenu.result;
            switch (g_cardMenu.event) {
            case 1:
            case 2:
                if (result == 1 || result == 2) {
                    g_cardMenu.unk08 = 3;
                    g_cardMenu.flags &= ~CARD_LISTED;
                    func_800C1554(0);
                } else if (result == 3) {
                    result = -2;
                    g_cardMenu.unk08 = 0;
                    g_cardMenu.flags &= ~CARD_LISTED;
                    func_800C1770(0);
                } else if (result == 4) {
                unformatted:
                    g_cardMenu.unk08 = 3;
                    g_cardMenu.flags &= ~CARD_LISTED;
                    func_800C1554(0);
                } else if (result == 0) {
                    if (g_cardMenu.status == 4) {
                        result = 4;
                        goto unformatted;
                    }
                    if (g_cardMenu.flags & CARD_LISTED) {
                        func_800C1554(0);
                    } else {
                        result = func_800C19F8(0, g_saveFileName, 1);
                        if (result != 0) {
                            g_cardMenu.unk08 = 3;
                            func_800C1554(0);
                        } else {
                            g_cardMenu.unk08 = 0;
                            g_cardMenu.flags |= CARD_BUSY;
                            func_800C1B70(g_cardMenu.buffer, 0, SAVE_SIZE);
                            result = -1;
                        }
                    }
                }
                break;
            case 5:
                if (result == 0) {
                    g_cardMenu.flags |= CARD_LISTED;
                    GetSaveLabels(g_cardMenu.labels, g_cardMenu.buffer->matches);
                }
                func_800C1B28();
                g_cardMenu.flags &= ~CARD_BUSY;
                func_800C1554(0);
                break;
            }
            g_cardMenu.status = result;
        }
    }
    BeginFrame();
    LoadBackground((u32 *)g_backgroundPicture);
    result = StepPingPong(&g_cardMenu.glow);
    result = GREY(result);
    if (g_cardMenu.flags & CARD_LOADED) {
        if (--g_cardMenu.timer == 0) {
            g_cardMenu.flags &= ~CARD_OPEN;
        }
        DrawSaveSlots(result);
    } else if (g_cardMenu.flags & CARD_LISTED) {
        if (!(g_cardMenu.flags & CARD_BUSY)) {
            pressed = PRESSED(g_cardMenu.player);
            if (pressed & 0x40) {
                if (g_cardMenu.labels[g_cardMenu.choice].unk00 != -1) {
                    LoadMatch(g_cardMenu.buffer->matches, g_cardMenu.choice);
                    g_cardMenu.timer = 30;
                    g_cardMenu.unk08 = 1;
                    g_cardMenu.flags |= CARD_LOADED;
                } else {
                    g_cardMenu.unk09 = -1;
                    g_cardMenu.unk08 = 3;
                }
            } else {
                MoveChoice(pressed);
            }
        }
        DrawSaveSlots(result);
    } else if (g_cardMenu.status >= 0) {
        DrawShadowedText(XY(160, 116), g_cardStatusMessages[g_cardMenu.status], 9, g_fontSheets);
    }
    if (g_cardMenu.flags & CARD_LOADED) {
        ShowFooter("Loading...", NULL, 0);
    } else if (g_cardMenu.status == -2 || (g_cardMenu.flags & CARD_BUSY)) {
        ShowFooter("Accessing...", NULL, 0);
    } else if (g_cardMenu.status == 0) {
        ShowFooter(NULL, D_800DE6E4, 100);
    } else {
        ShowFooter(NULL, NULL, 130);
    }
    if (g_fadeState == 2) {
        UpdateFade();
    }
    EndFrame();
    PlayCardMenuSound();
    if (!(g_cardMenu.flags & CARD_OPEN)) {
        CloseCardScreen();
    }
}

static inline void FillHeader(SaveHeader *header)
{
    header->magic[0] = 'S';
    header->magic[1] = 'C';
    header->iconType = 0x11;
    header->blocks = 1;
    AsciiToFontCodes("The Unholy War", header->title, 0x20);
    FillData(header->unused, 0, sizeof(header->unused));
    header->palette = g_saveIconPalette;
    header->icon = g_saveIcon;
}

static inline void FillBlock(SaveBlock *block)
{
    FillHeader(&block->header);
    CopySettings(&block->settings);
}

/* The memory card's save screen, called for every frame. */
void UpdateSaveGameScreen(void)
{
    s32 result; /* of the card, then the colour of what is chosen */
    s32 pressed;
    s32 i;

    if (!(g_flags2 & 4)) {
        StartFileLoad(8, g_loadBuffer + 0x42000);
        g_cardMenu.buffer = (SaveBlock *)(g_loadBuffer + 0x69100);
        ResetStatus(-2);
        g_cardMenu.unk09 = -1;
        g_cardMenu.unk08 = 0;
        g_cardMenu.flags = CARD_OPEN;
        g_flags2 |= 4;
        InitPingPong(&g_cardMenu.glow, 7, 0x70000, 0xFF0055);
        func_800C25A4(OnCardCommandDone);
        func_800C1770(0);
        FadeOutScreen(0);
        while (!IsReadDone()) {
        }
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        StartScreenFade(0);
    }
    ReadControllers(1);
    if (!(g_cardMenu.flags & CARD_SAVED)) {
        if (g_cardMenu.flags & CARD_ANSWERED) {
            g_cardMenu.flags &= ~CARD_ANSWERED;
            result = g_cardMenu.result;
            switch (g_cardMenu.event) {
            case 1:
            case 2:
                if (result == 1 || result == 2) {
                    if (g_cardMenu.flags & (CARD_FULL | CARD_ASK_FORMAT | CARD_FORMAT)) {
                        g_cardMenu.unk09 = -1;
                    }
                    g_cardMenu.unk08 = 3;
                    g_cardMenu.flags &= ~CARD_STATE;
                    func_800C1554(0);
                } else if (result == 3) {
                    result = -2;
                    g_cardMenu.unk08 = 0;
                    g_cardMenu.flags &= ~CARD_STATE;
                    func_800C1770(0);
                } else if (result == 4) {
                unformatted:
                    if (g_cardMenu.flags & CARD_FORMAT) {
                        g_cardMenu.flags &= ~CARD_FORMAT_STATE;
                        result = func_800C2950(0);
                        if (result == 0) {
                            goto create;
                        }
                        func_800C1554(0);
                    } else {
                        if (!(g_cardMenu.flags & CARD_ASK_FORMAT)) {
                            g_cardMenu.unk08 = 3;
                            g_cardMenu.flags |= CARD_ASK_FORMAT;
                            g_cardMenu.choice = 1;
                        }
                        func_800C1554(0);
                    }
                } else if (result == 0) {
                    if (g_cardMenu.flags & (CARD_ASK_FORMAT | CARD_FORMAT)) {
                        result = 4;
                        goto unformatted;
                    }
                    if (g_cardMenu.flags & CARD_FULL) {
                        result = 7;
                        func_800C1554(0);
                    } else if (!(g_cardMenu.flags & CARD_LISTED)) {
                        g_cardMenu.unk08 = 0;
                        result = func_800C19F8(0, g_saveFileName, 1);
                        if (result == 5) {
                        create:
                            result = func_800C26C8(0, g_saveFileName, 1);
                            if (result == 0) {
                                for (i = 0; i < SAVE_SLOTS; i++) {
                                    g_cardMenu.labels[i].unk00 = -1;
                                }
                                FillData((u8 *)g_cardMenu.buffer, 0, SAVE_SIZE);
                                g_cardMenu.flags |= CARD_CREATING;
                                goto write;
                            }
                            if (result == 7) {
                                g_cardMenu.flags |= CARD_FULL;
                            }
                            g_cardMenu.unk08 = 3;
                            func_800C1554(0);
                        } else if (result == 0) {
                            g_cardMenu.flags |= CARD_BUSY;
                            func_800C1B70(g_cardMenu.buffer, 0, SAVE_SIZE);
                            result = -1;
                        } else {
                            g_cardMenu.unk08 = 3;
                            func_800C1554(0);
                        }
                    } else if (g_cardMenu.flags & CARD_SAVE) {
                        g_cardMenu.flags |= CARD_SAVING;
                    write:
                        g_cardMenu.flags = (g_cardMenu.flags & ~CARD_SAVE) | CARD_BUSY;
                        FillBlock(g_cardMenu.buffer);
                        result = func_800C19F8(0, g_saveFileName, 2);
                        if (result == 0) {
                            func_800C1D5C(g_cardMenu.buffer, 0, SAVE_SIZE);
                        } else {
                            g_cardMenu.flags &= ~CARD_BUSY;
                            func_800C1554(0);
                        }
                    } else {
                        func_800C1554(0);
                    }
                }
                break;
            case 5:
            case 6:
                if (result == 0) {
                    g_cardMenu.flags |= CARD_LISTED;
                    GetSaveLabels(g_cardMenu.labels, g_cardMenu.buffer->matches);
                    if (g_cardMenu.flags & CARD_SAVING) {
                        g_cardMenu.flags |= CARD_SAVED;
                        g_cardMenu.timer = 60;
                    }
                }
                func_800C1B28();
                g_cardMenu.flags &= ~(CARD_CREATING | CARD_SAVING | CARD_BUSY);
                func_800C1554(0);
                break;
            }
            g_cardMenu.status = result;
        }
    }
    BeginFrame();
    LoadBackground((u32 *)g_backgroundPicture);
    result = StepPingPong(&g_cardMenu.glow);
    result = GREY(result);
    if (g_cardMenu.flags & CARD_SAVED) {
        if (--g_cardMenu.timer == 0) {
            g_cardMenu.flags &= ~CARD_OPEN;
        }
        DrawSaveSlots(result);
    } else if (g_cardMenu.flags & CARD_LISTED) {
        if (!(g_cardMenu.flags & (CARD_BUSY | CARD_SAVE))) {
            if (g_cardMenu.flags & CARD_ASK_OVERWRITE) {
                if (PRESSED(g_cardMenu.player) & 0x40) {
                    if (g_cardMenu.timer == 0) {
                        g_cardMenu.unk08 = 2;
                        SaveMatch(g_cardMenu.buffer->matches, g_cardMenu.choice);
                        g_cardMenu.flags |= CARD_SAVE;
                    } else {
                        QueueBankSfx(g_menuSounds, 2);
                    }
                    g_cardMenu.flags &= ~CARD_ASK_OVERWRITE;
                } else {
                    ASK("Overwrite save game?", g_cardMenu.timer, result);
                }
            } else {
                pressed = PRESSED(g_cardMenu.player);
                if (pressed & 0x40) {
                    if (g_cardMenu.labels[g_cardMenu.choice].unk00 != -1) {
                        g_cardMenu.timer = 1;
                        g_cardMenu.flags |= CARD_ASK_OVERWRITE;
                        QueueBankSfx(g_menuSounds, 2);
                    } else {
                        g_cardMenu.unk08 = 2;
                        SaveMatch(g_cardMenu.buffer->matches, g_cardMenu.choice);
                        g_cardMenu.flags |= CARD_SAVE;
                    }
                } else {
                    MoveChoice(pressed);
                }
            }
        }
        DrawSaveSlots(result);
    } else if (g_cardMenu.status >= 0) {
        DrawShadowedText(XY(160, 116), g_cardStatusMessages[g_cardMenu.status], 9, g_fontSheets);
        if (g_cardMenu.status == 4) {
            if (PRESSED(g_cardMenu.player) & 0x40) {
                QueueBankSfx(g_menuSounds, 2);
                if (g_cardMenu.choice == 0) {
                    g_cardMenu.flags |= CARD_FORMAT;
                } else {
                    g_cardMenu.flags &= ~CARD_OPEN;
                }
            } else if (!(g_cardMenu.flags & CARD_FORMAT)) {
                ASK("Format memory card?", g_cardMenu.choice, result);
            }
        } else if (g_cardMenu.status == 7) {
            DrawShadowedText(XY(160, 195), "Saving games requires 1 block.", 9, g_fontSheets);
        }
    }
    if (g_cardMenu.flags & CARD_SAVED) {
        ShowFooter("Game saved.", NULL, 0);
    } else if ((g_cardMenu.flags & CARD_ASK_OVERWRITE) ||
               (g_cardMenu.status == 4 && !(g_cardMenu.flags & CARD_FORMAT))) {
        DrawAcceptPrompt(124);
    } else if (g_cardMenu.flags & CARD_FORMAT) {
        ShowFooter("Formatting...", NULL, 0);
    } else if (g_cardMenu.flags & (CARD_SAVING | CARD_SAVE)) {
        ShowFooter("Saving...", NULL, 0);
    } else if (g_cardMenu.flags & CARD_CREATING) {
        ShowFooter("Finding 1 block for 4 saves...", NULL, 0);
    } else if (g_cardMenu.status == -2 || (g_cardMenu.flags & (CARD_BUSY | CARD_SAVE))) {
        ShowFooter("Accessing...", NULL, 0);
    } else if (g_cardMenu.status == 0) {
        ShowFooter(NULL, D_800DE6EC, 100);
    } else if (g_cardMenu.status == 4) {
        ShowFooter(NULL, D_800DE6F4, 124);
    } else {
        ShowFooter(NULL, NULL, 130);
    }
    if (g_fadeState == 2) {
        UpdateFade();
    }
    EndFrame();
    PlayCardMenuSound();
    if (!(g_cardMenu.flags & CARD_OPEN)) {
        CloseCardScreen();
    }
}

/* Warns the player when the memory card has no saved game and no room for one. */
void ShowMemoryCardWarning(void)
{
    s32 command; /* of the card, then the index of a file: the original used one variable */
    s32 result; /* of the card, then the frames until the warning can be closed */
    s32 tries;

    func_800C1770(0);
    g_cardMenu.player = 0;
    FadeOutScreen(0);
    func_800C25B8(0, &command, &result);
    tries = 8;
    do {
        switch (result) {
        case 1:
        case 2:
            func_800C1770(0);
            func_800C25B8(0, &command, &result);
            break;
        case 3:
            func_800C1770(0);
            func_800C25B8(0, &command, &result);
            /* fallthrough */
        case 0:
            result = func_800C19F8(0, g_saveFileName, 1);
            if (result == 5) {
                CardFile files[15];
                s32 count;
                s32 blocks;

                func_800C2398(0, g_allFilesPattern, files, &count, 0, 15);
                blocks = 0;
                for (command = 0; command < count; command++) {
                    blocks += files[command].size / 8192;
                }
                if (blocks < 15) {
                    result = 0;
                }
            } else {
                func_800C1B28();
            }
            break;
        case 4:
            result = 0;
            break;
        }
        tries--;
    } while (tries != 0 && result != 0);
    if (result != 0) {
        u32 now;
        s32 remaining;

        StartScreenFade(0);
        now = SCRATCHPAD->ticks;
        remaining = 30;
        result = 75;
        for (;; now = WaitTimedStep(now, &remaining)) {
            BeginFrame();
            FillScreen(0);
            DrawString(XY(0xA0, 0x28), "WARNING:", 1, g_fontSheets);
            DrawString(XY(0xA0, 0x46), "You will need a Memory Card", 1, g_fontSheets);
            DrawString(XY(0xA0, 0x50), "(with at least 1 block free)", 1, g_fontSheets);
            DrawString(XY(0xA0, 0x5A), "in Memory Card Slot 1", 1, g_fontSheets);
            DrawString(XY(0xA0, 0x64), "to save your current game.", 1, g_fontSheets);
            DrawString(XY(0xA0, 0x82), "Better have one ready.", 1, g_fontSheets);
            if (--result < 0) {
                DrawContinuePrompt(120);
            }
            EndFrame();
            if (result < 0) {
                ReadControllers(1);
                if (g_padButtons[g_cardMenu.player] & ~g_lastPadButtons[g_cardMenu.player] & 0x40) {
                    QueueBankSfx(g_menuSounds, 2);
                    FlushSfxQueue();
                    return;
                }
            }
        }
    }
}

/* Loads the saved game: all of it, or with merge only the progress that is better than now. Returns
 * whether there was one. */
static __inline__ s32 LoadGame(s8 merge)
{
    s32 command;
    s32 result;
    s32 loaded;
    s32 tries;
    s32 i;

    func_800C1554(0);
    func_800C25B8(0, &command, &result);
    loaded = 0;
    tries = 4;
    do {
        switch (result) {
        case 1:
        case 2:
            func_800C1554(0);
            func_800C25B8(0, &command, &result);
            break;
        case 3:
            func_800C1770(0);
            func_800C25B8(0, &command, &result);
            /* fallthrough */
        case 0:
            result = func_800C19F8(0, g_saveFileName, 1);
            if (result == 0) {
                SaveFile file;

                func_800C1B70(&file, 0, sizeof(file));
                func_800C25B8(0, &command, &result);
                func_800C1B28();
                if (result == 0) {
                    if (merge) {
                        Settings *settings = &file.settings;
                        for (i = 0; i < 7; i++) {
                            if (g_settings.levels[i] < settings->levels[i]) {
                                g_settings.levels[i] = settings->levels[i];
                            }
                        }
                        UpdateUnlockedLevels();
                    } else {
                        ApplySettings(&file.settings);
                    }
                    loaded = 1;
                }
            }
            break;
        case 4:
            result = 0;
            break;
        }
        tries--;
    } while (tries != 0 && result != 0);
    return loaded;
}

void LoadSavedGame(s8 merge)
{
    s8 loaded = LoadGame(merge);

    if (merge == 0 && !loaded && !IsPadUnplugged(0) && !IsPadUnplugged(1)) {
        g_settings.unk01[1] = 0;
    }
    g_settings.levels[0] = 0xB;
}

void InitMemoryCard(void)
{
    func_800C1470(1);
    func_800C14BC();
}
