#include "common.h"
#include "camera.h"
#include "scene.h"
#include "ui_common.h"
#include "scene_load.h"
#include "lighting.h"
#include "map_board.h"
#include "object_update.h"
#include "computer.h"
#include "u_800539F8.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "message_box.h"
#include "message_screens.h"
#include "menu_control.h"
#include "draw_2d.h"
#include "frame.h"
#include "music_and_relocate.h"
#include "object_load.h"
#include "package_file.h"
#include "pad.h"

/* Counts down the time of each button, and starts it for the ones that have just been pressed. */
static __inline__ s8 UpdateTimers(s8 *timers, s32 now, s32 before)
{
    s32 pressed = 0;
    s8 *time = timers;
    u32 bit = 0x8000;

    do {
        if (*time != 0) {
            (*time)--;
        } else if ((now & bit) && !(before & bit)) {
            *time = 15;
            pressed = 1;
        }
        bit >>= 1;
        time++;
    } while (bit != 0);
    return pressed;
}

s32 ShowMessage(s32 index)
{
    s32 shown;

    if (!(g_flags & 0x20000000)) {
        s32 flags = g_flags2;
        char *text;

        g_messageBox.kind = 0;
        g_messageBox.answer = NULL;
        text = g_messages[index];
        g_flags2 = flags | 2;
        OpenMessageBox(text);
        shown = 1;
    } else {
        shown = 0;
    }
    return shown;
}

void AskQuestion(s32 index, s32 kind, s8 *answer)
{
    g_messageBox.kind = 2;
    g_messageBox.choice = kind;
    g_messageBox.answer = answer;
    g_flags |= 0x20000000;
    g_flags2 &= ~2;
    *answer = -1;
    OpenMessageBox(g_messages[index]);
}

s32 IsQuestionOpen(void)
{
    s32 result = 0;

    if (g_flags & 0x20000000) {
        result = g_messageBox.kind == 2;
    }
    return result;
}

char *GetMessage(s32 index)
{
    return g_messages[index];
}

void CloseMessage(void)
{
    g_flags &= ~0x20000000;
    g_flags2 &= ~2;
}

/* Starts the timers of the buttons that a side has just pressed. Every fifth press counts. */
s8 CheckMashPress(s8 *timers, s32 side)
{
    return UpdateTimers(timers, g_playerButtons[side] & USED_BUTTONS, g_lastPlayerButtons[side] & USED_BUTTONS)
               ? (u32)NextRandom() % 5 == 0
               : 0;
}

/* The hits that a side has taken, flying off its bar. */
static __inline__ void DrawHits(HitLog *log, s32 x, s32 y)
{
    HitMark *mark;
    s32 mask;

    for (mark = &log->marks[7], mask = 0x80; mask != 0; mark--, mask >>= 1) {
        if (log->used & mask) {
            Picture *number;

            if (GetSheetImage(&log->sheets[mark->side + 3], mark->frame, &number) == 0) {
                log->used &= ~mask;
            } else {
                mark->frame++;
                DrawImage(((x - (PICTURE_WIDTH(number) >> 1) - mark->x) & 0xFFFF) | (y << 16),
                              0, (s32)number, 2);
            }
        }
    }
}

void DrawHealthBar(HitLog *log, s32 value, s32 step)
{
    Picture *picture;
    s32 x;
    s32 y;
    s32 left;

    GetSheetImage(&log->sheets[0], 0, &picture);
    if (log->place == 1) {
        x = (320 - PICTURE_WIDTH(picture)) >> 1;
        y = 180;
    } else {
        if (log->place == 0) {
            x = 20;
        } else {
            x = 300 - PICTURE_WIDTH(picture);
        }
        y = 172;
    }
    DrawImage((x & 0xFFFF) | (180 << 16), 0, (s32)picture, 0);
    x += 103;
    left = x;
    GetSheetImage(&log->sheets[1], 0, &picture);
    do {
        DrawImage((left & 0xFFFF) | ((y + log->yOffset + 13) << 16), 0, (s32)picture, 0);
        left -= 5;
        value -= step;
    } while (value > 0);
    left -= 4;
    GetSheetImage(&log->sheets[2], 0, &picture);
    DrawImage((left & 0xFFFF) | ((y + log->yOffset + 13) << 16), 0, (s32)picture, 0);
    DrawHits(log, x - 2, y + 4);
}

void AddHitMark(HitLog *log, s32 side, s32 x)
{
    log->used |= 1 << log->next;
    log->marks[log->next].side = side;
    if (side == 0) {
        x -= 2;
    } else {
        x += 2;
    }
    log->marks[log->next].x = x * 5;
    log->marks[log->next].frame = 0;
    log->next++;
    if (log->next == 8) {
        log->next = 0;
    }
}

void DrawLoadingPrompts(Camera *unused)
{
    Picture *picture;

    if (g_loadingScreen.time > 60) {
        GetSheetImage(&g_loadingScreen.sheets[g_loadingScreen.current], 0, &picture);
        if (g_loadingScreen.time < 75) {
            s32 level = ((g_loadingScreen.time - 60) << 12) / 15;

            g_drawColor = GREY((u32)(level * 0x80) >> 12);
            DrawImage(XY(123, 29), 0, (s32)picture, 3);
            DrawImage(XY(123, 31), 0, (s32)picture, 3);
            DrawImage(XY(125, 29), 0, (s32)picture, 3);
            DrawImage(XY(125, 31), 0, (s32)picture, 3);
            g_drawColor = RGB((u32)(level * 0x60) >> 12, (u32)(level * 0xB0) >> 12,
                             (u32)(level * 0xB0) >> 12);
            DrawImage(XY(124, 30), 0, (s32)picture, 2);
        } else {
            Picture *button;
            s32 value; /* a level of grey, then the position of the text */

            g_drawColor = 0x80808080;
            DrawImage(XY(123, 29), 0, (s32)picture, 3);
            DrawImage(XY(123, 31), 0, (s32)picture, 3);
            DrawImage(XY(125, 29), 0, (s32)picture, 3);
            DrawImage(XY(125, 31), 0, (s32)picture, 3);
            g_drawColor = 0x8060B0B0;
            DrawImage(XY(124, 30), 0, (s32)picture, 2);
            g_drawColor = 0;
            if (g_loadingScreen.time < 90) {
                value = (g_loadingScreen.time - 75) * 127 / 15;
                g_drawColor = GREY(value);
            }
            button = (Picture *)D_8011BF50[0].id;
            DrawShadowedImage(XY(200, 213), 0, (s32)button, 2);
            value = PICTURE_WIDTH(button) + 202;
            value = (value & 0xFFFF) | (215 << 16);
            DrawShadowedText(value, (s32) "Continue", 8, (s32)g_fontSheets);
        }
        g_drawColor = 0;
    }
}

void UpdateIntroScreen(void)
{
    if (g_loadingScreen.current == -1) {
        s32 index = g_settings.unk03 - 1;

        if (g_flags & 0x8000) {
            g_fileData = g_loadBuffer + 0x26800;
        } else {
            g_fileData = g_loadBuffer + 0x42000;
        }
        ReadPackageFile(index + 0x3E, g_fileData, 0);
        FadeOutScreen(0);
        while (!(s8)IsReadDone()) {
        }
        g_loadedFile = (s32)g_fileData;
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        LoadVramArea(g_fileData + GetFileOffset(2), 13, 1);
        g_imageBank = (ImageBank *)(g_fileData + GetFileOffset(1));
        RelocateImageBankAs((s32)g_imageBank, 13);
        SetImageBank(0, g_imageBank);
        BuildSheets(g_loadingScreen.sheets, 1, 0);
        g_loadingScreen.current = 0;
        StartScreenFade(0);
        g_loadingScreen.time = 0;
    }
    BeginFrame();
    LoadBackground((u32 *)g_backgroundPicture);
    DrawLoadingPrompts(g_cameras);
    if (g_fadeFrames != 0) {
        UpdateFade();
    }
    EndFrame();
    if (g_fadeFrames == 0) {
        ReadControllers(1);
        if (PRESSED(0) & PAD_CROSS) {
            QueueBankSfx(g_menuSounds, 2);
            FlushSfxQueue();
            if (g_loadingScreen.time < 75) {
                g_loadingScreen.time = 75;
            } else {
                g_loadingScreen.current = -1;
                func_800401DC(g_loadingScreen.sheets, 1);
                ForgetLoadedFile();
                if (g_flags & 0x8000) {
                    StartFileLoad(0x21, (s32)(g_loadBuffer + 0x26800));
                }
                FadeOutScreen(0);
                g_flags2 &= ~0x200000;
                if (g_flags & 0x8000) {
                    StartScreenFade(0);
                    while (!(s8)IsReadDone()) {
                    }
                    g_backgroundPicture = g_loadedFile + GetFileOffset(0);
                }
                if (g_flags2 & 0x4000000) {
                    g_flags2 &= ~0x4000000;
                    StopMusic();
                    CloseMusic(&g_sceneMusic);
                    if (!(g_flags2 & 0x80000)) {
                        g_flags |= 0x8040;
                    }
                }
            }
        } else {
            g_loadingScreen.time++;
        }
    }
}

void UpdateBriefingScreen(void)
{
    if (g_loadingScreen.current == -1) {
        s32 level;
        Object *object;

        if (!(g_flags2 & 0x20000)) {
            g_flags2 |= 0x20000;
        }
        if (g_flags2 & 0x40000) {
            s32 number = GetScenarioId();

            level = number - 0xC6;
            if (g_flags & 4) {
                level = number - 0xBA;
            }
        } else {
            level = 0;
        }
        g_fileData = g_loadBuffer + 0x42000;
        ReadPackageFile(0x24, g_fileData, 0);
        FadeOutScreen(0);
        while (!(s8)IsReadDone()) {
        }
        LoadVramArea(g_fileData + GetFileOffset(2), 11, 1);
        g_imageBank = (ImageBank *)(g_fileData + GetFileOffset(1));
        RelocateImageBankAs((s32)g_imageBank, 11);
        SetImageBank(4, g_imageBank);
        g_nextFile = 0;
        LoadObjects(&g_loadingScreen.object, 1, 0);
        g_fileData += GetFileOffset(2);
        ReadPackageFile(level + 0x25, g_fileData, 1);
        g_loadedFile = (s32)g_fileData;
        g_backgroundPicture = g_loadedFile + GetFileOffset(0);
        g_imageBank = (ImageBank *)(g_fileData + GetFileOffset(1));
        if (level == 0) {
            LoadVramArea(g_fileData + GetFileOffset(2), 12, 1);
        } else {
            LoadVramArea(g_fileData + GetFileOffset(2), 13, 1);
        }
        RelocateImageBankAs((s32)g_imageBank, 12);
        SetImageBank(0, g_imageBank);
        if (level == 0) {
            BuildSheets(&g_loadingScreen.sheets[0], 1, 0);
        } else {
            BuildSheets(&g_loadingScreen.sheets[1], 1, 0);
        }
        if (level == 0) {
            g_fileData += GetFileOffset(2);
            g_loadingScreen.current = 0;
            if (g_flags & 4) {
                ReadPackageFile(0x32, g_fileData, 1);
            } else {
                ReadPackageFile(0x26, g_fileData, 1);
            }
            LoadVramArea(g_fileData + GetFileOffset(1), 13, 0);
            g_imageBank = (ImageBank *)(g_fileData + GetFileOffset(0));
            RelocateImageBankAs((s32)g_imageBank, 13);
            SetImageBank(1, g_imageBank);
            BuildSheets(&g_loadingScreen.sheets[1], 1, 0);
        } else {
            g_loadingScreen.current = 1;
        }
        ResetWorld();
        g_world->ambientColor.vz = g_world->ambientColor.vy = g_world->ambientColor.vx = 0x100;
        ResetSceneLighting();
        g_world->sceneStarted |= 1;
        object = CloneObject(g_loadingScreen.object);
        if (object != NULL) {
            object->controlIndex = -1;
            object->heading = object->unkB8 = 0;
            object->position = g_cameras[0].view.to;
            SET_IDENTITY(&object->rotation);
            object->lastPosition = object->position;
            object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x3200;
            object->flags |= 0x500;
        }
        g_drawMenuCallback = DrawLoadingBackground;
        g_drawPromptsCallback = DrawLoadingPrompts;
        SetCameraWait(0);
        g_shownView.from = NULL;
        g_shownView.to = NULL;
        g_flags = (g_flags | 0x10) & ~0x17040;
        StartScreenFade(0);
        g_loadingScreen.time = 0;
    }
    if (g_fadeFrames == 0) {
        if (PRESSED(0) & PAD_CROSS) {
            QueueBankSfx(g_menuSounds, 2);
            FlushSfxQueue();
            if (g_loadingScreen.time < 75) {
                g_loadingScreen.time = 75;
            } else if (g_loadingScreen.current++ <= 0) {
                g_loadingScreen.time = 0;
            } else {
                g_loadingScreen.current = -1;
                EndScene();
                StopMusic();
                g_flags2 &= ~0x4000000;
                if (g_flags2 & 0x8000000) {
                    g_flags2 &= ~0x8000000;
                    CloseMenuMusic();
                } else {
                    CloseMusic(&g_sceneMusic);
                }
                g_drawMenuCallback = NULL;
                g_drawPromptsCallback = NULL;
                if (g_loadingScreen.object != NULL) {
                    func_800351FC(&g_loadingScreen.object, 1);
                    g_loadingScreen.object = NULL;
                }
                func_800401DC(&g_loadingScreen.sheets[0], 1);
                if (g_loadingScreen.sheets[1].id != 0) {
                    func_800401DC(&g_loadingScreen.sheets[1], 1);
                }
                ForgetLoadedFile();
                FadeOutScreen(0);
                g_flags = (g_flags & ~0x10) | 0x10000;
                if (g_flags2 & 0x40000) {
                    g_levelId = GetScenarioId() + 1;
                    ResetSceneLoad();
                    g_flags |= 0x200000;
                }
                g_flags2 &= ~0x60000;
            }
        } else {
            g_loadingScreen.time++;
        }
    }
}

void DrawLoadingBackground(void)
{
    LoadBackground((u32 *)g_backgroundPicture);
}
