#include "common.h"
#include "fixed.h"
#include "frontend_imports.h"
#include "package_file.h"
#include "menu_screen.h"
#include "scratch.h"
#include "ui_common.h"
#include "draw_2d.h"
#include "camera.h"
#include "object_update.h"
#include "message_box.h"
#include "pad.h"
#include "object_load.h"
#include "sound_memory.h"
#include "menu_control.h"
#include "message_screens.h"

s32 g_menuLoaded;
/* Name guessed. */
s32 g_hurryState;
FILE_STATIC Object *g_loadedModels[2]; /* the two characters as loaded */
s32 g_menuState;
s32 g_menuLine;
s32 g_lastMenuLine;
s32 g_menuScreen;
s32 g_menuTransition;
s32 g_warLevel;
s32 g_lockedNoticeShown;
s32 g_mapScrollRow;
s32 g_playerSetup;
s32 g_lineMoveFrames;
s32 D_800DE68C;
Move *g_modelMove;
s32 g_menuClock;
s8 g_cyclePreviousPicture; /* the pictures of the first two levels (cycle, random) */
s8 g_cyclePicture;
s8 g_randomPicture;
FILE_STATIC s8 g_pictureFrames[2]; /* how long they have been shown */
PingPong g_linePulse;
s32 g_selectAnimTime;
s32 g_nextAnim;
s32 g_currentAnim;
s32 g_appearAnimTime;
s32 g_menuAppeared;
s32 g_moveStartZ;
s32 g_moveEndZ;
s32 g_moveStartX;
s32 g_moveEndX;
FILE_STATIC Object *g_shownModels[2]; /* the two characters on show */
s32 g_modelPartCounts[2];
Object *g_movingModel;
s32 g_modelMoveState;

void FreeMenuSheets(s32 id)
{
    s32 sound = 0;

    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(g_menuSheets[id], sound);
    }
    g_menuScreen = -1;
}

void CloseMenuScreens(void)
{
    s32 sound;
    s32 id;

    g_menuLoaded = 0;
    g_flags &= ~0x10;
    EndScene();
    sound = 0;
    id = g_menuScreen;
    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(g_menuSheets[id], sound);
    }
    g_menuScreen = -1;
    ForgetLoadedFile();
    func_800401DC(g_commonMenuSheet, 6);
    g_menuState = 0;
}

/* Loads the pictures, characters and sounds of the screens. */
void LoadMenuFiles(void)
{
    s32 screen;
    s32 i;
    s32 j;
    Object *object;
    u8 *bank;

    g_menuLoaded = 1;
    g_nextFile = 30;
    g_fileData = g_loadBuffer + 0x5000;
    ReadPackageFile(30, g_fileData, 1);
    LoadVramArea(g_fileData + GetFileOffset(0), 6, 1);
    SetSoundBankSlot(8);
    screen = GetFileSize(1);
    bank = g_fileData + GetFileOffset(1);
    TransferSamples(bank, GetFileSize(1) + GetFileSize(2));
    while (!IsSampleTransferDone()) {
    }
    g_nextFile++;
    ReadPackageFile(g_nextFile, g_fileData, 1);
    g_imageBank = (ImageBank *)(g_fileData + GetFileOffset(0));
    RelocateImageBankAs((s32)g_imageBank, 6);
    SetImageBank(4, g_imageBank);
    BuildSheets((SheetRef *)g_commonMenuSheet, 6, 0);
    g_menuSheets[0] = (SheetEntry *)g_commonMenuSheet;
    g_nextFile = 1;
    for (i = 0; i < 2; i++) {
        object = (Object *)(g_fileData + GetFileOffset(g_nextFile));
        RelocateObjectFile(object, g_imageBank);
        RelocateModels((s32 *)(g_fileData + GetFileOffset(g_nextFile + 1)), g_modelParts[i], 10);
        g_modelPartCounts[i] = 0;
        for (j = 0; j < 10; j++) {
            if (g_modelParts[i][j] == NULL) {
                break;
            }
            g_modelPartCounts[i]++;
        }
        object->animData = g_modelParts[i];
        g_loadedModels[i] = object;
        g_nextFile += 2;
    }
    for (i = 1; i < 5; i++) {
        g_menuImageFiles[i] = (s32)(g_fileData + GetFileOffset(g_nextFile));
        RelocateImageBankAs(g_menuImageFiles[i], i + 6);
        g_nextFile++;
    }
    g_menuScreenSounds = RelocateSfxBank((SfxBank *)(g_fileData + GetFileOffset(g_nextFile++)));
    OpenMenuMusic(screen);
}

void LoadMenuSheets(s32 menu)
{
    s32 index;
    s32 file;

    ReadPackageFile(menu + 0x1F, g_loadBuffer + 0x26800, 0);
    switch (menu) {
    case 1:
        g_menuSheets[1] = g_playersMenuSheet;
        index = 0x3F;
        break;
    case 2:
        g_menuSheets[2] = g_levelsMenuSheet;
        index = 0x52;
        break;
    case 3:
        g_menuSheets[3] = g_optionsMenuSheet;
        index = 0x1B;
        break;
    case 4:
        g_menuSheets[4] = g_mapsMenuSheet;
        index = 0x2B;
        break;
    }
    file = g_menuImageFiles[menu];
    g_imageBank = (ImageBank *)file;
    SetImageBank(0, (ImageBank *)file);
    BuildSheets(g_menuSheets[menu], index, 0);
}

/* Moves the character on show on: starts the wanted animation, fades it and turns it. */
void UpdateMenuModel(void)
{
    Object *model = g_shownModels[0];
    s32 time;
    s32 size;

    if (g_hurryState == 2) {
        model->animSpeed = 0x200;
        g_hurryState = 3;
    }
    if (g_nextAnim != -1) {
        model->flags &= ~0x400000;
        SetAnimFrame(model, 0, g_nextAnim);
        g_currentAnim = g_nextAnim;
        g_nextAnim = -1;
    }
    g_lastMenuLine = g_menuLine;
    time = GetAnimProgress(g_shownModels[0]);
    if (time >= 0xE66) {
        model->animSpeed = 0x80;
    }
    if (g_backgroundPicture == 0 && g_currentAnim >= 1 && g_currentAnim <= 6) {
        if (g_currentAnim & 1) {
            if (time < 0xC00) {
                size = 0;
            } else {
                size = (time - 0xC00) * 4;
                if (size > 0x1000) {
                    size = 0x1000;
                }
            }
            size = 0x1000 - size;
        } else if (time >= 0xC00) {
            size = 0x1000;
        } else {
            size = (0xC00 - time) * 4;
            size = 0x1000 - size;
        }
        ScaleLighting(size, size);
    }
    if (time >= 0x1000 && g_currentAnim != 7) {
        g_shownModels[0]->flags |= 0x400000;
        g_hurryState = 0;
        model->animSpeed = 0x80;
        if (g_menuTransition == 1) {
            g_menuTransition = 2;
        }
    }
    if (time >= 0xE66 && g_currentAnim == -1 && g_appearAnimTime == -2) {
        g_appearAnimTime = 0;
    }
    if (time >= 0x1000 && g_currentAnim == -1) {
        g_nextAnim = 7;
        return;
    }
    if (D_800DE68C != 0) {
        D_800DE68C--;
        model->unkB8 &= 0xFFF;
        model->heading &= 0xFFF;
        MakeRotationYX(&model->rotation, model->unkB8, model->heading);
    }
}

/* Starts the move of the character from one place of the menu to another. */
void StartModelMove(s32 to, s32 from)
{
    s32 anim = -1;
    s32 loop;
    s32 i = 0;
    s32 group = g_menuScreen - 1;

    while (1) {
        g_modelMove = &g_modelMoves[group][i];
        if (g_modelMove->from == -1) {
            break;
        }
        if (g_modelMove->from == from && g_modelMove->to == to) {
            anim = g_modelMove->anim;
            g_modelMoveState = 1;
            g_moveStartZ = g_modelMove->startZ;
            g_moveEndZ = g_modelMove->z;
            g_moveStartX = g_modelMove->startX;
            g_moveEndX = g_modelMove->x;
            loop = g_modelMove->loop;
            if (loop == 0) {
                g_lineMoveFrames = 6;
            } else {
                g_lineMoveFrames = 8;
            }
            break;
        }
        i++;
    }
    if (anim != -1) {
        SetAnimFrame(g_movingModel, 0, anim);
        if (loop != 0) {
            g_movingModel->animSpeed = 0x100;
        } else {
            g_movingModel->animSpeed = 0xC0;
        }
        g_movingModel->flags |= 0x400000;
    }
}

/* a / b, with 12 fraction bits. It was a macro: an inline function gives other registers. */
#define DIVIDE(a, b)                                                                               \
    ({                                                                                             \
        s32 scale_ = 0x40000000 / (b);                                                             \
        FixedMul(a, scale_, 18);                                                                   \
    })

/* Where something moving evenly from `from` to `to` (tenths) is at time t of 0..0x1000. */
static __inline__ s32 MoveEvenly(s32 t, s32 from, s32 to)
{
    from = (from << 12) / 10;
    to = (to << 12) / 10;
    return from + FixedMul(to - from, t, 12);
}

/* Where something moving from `from` to `to` (tenths) is at time t of 0..0x1000: it speeds up over
 * the first third, moves evenly, and slows down over the last third. */
s32 EaseInOut(s32 t, s32 from, s32 to)
{
    s32 endEven;
    s32 rampUp;
    s32 startEven;
    s32 rampDown;
    s32 distance;
    s32 speed;
    s32 result;

    from = (from << 12) / 10;
    to = (to << 12) / 10;
    rampUp = FixedMul(0x1000, 0x555, 12);
    rampDown = 0x1000 - FixedMul(0x1000, 0x555, 12);
    distance = to - from;
    startEven = from + FixedMul(distance, 0x555, 12);
    endEven = to - FixedMul(distance, 0x555, 12);
    if (t <= rampUp) {
        speed = DIVIDE(startEven - from, FixedMul(rampUp, rampUp, 12));
        result = FixedMul(FixedMul(speed, t, 12), t, 12) + from;
    } else if (t >= rampDown) {
        speed = DIVIDE(startEven - from, FixedMul(rampUp, rampUp, 12));
        result = to - FixedMul(speed, FixedMul(0x1000 - t, 0x1000 - t, 12), 12);
    } else {
        s32 base;

        speed = DIVIDE(endEven - startEven, rampDown - rampUp);
        base = startEven - FixedMul(speed, rampUp, 12);
        result = FixedMul(speed, t, 12) + base;
    }
    return result;
}

void StartModelGesture(void)
{
    Move *move;

    SetAnimFrame(g_movingModel, 0, 3);
    g_modelMoveState = 2;
    g_movingModel->flags &= ~0x400000;
    QueueBankSfx(g_menuScreenSounds, 4);
    move = g_modelMove;
    if (move != NULL) {
        Object *model = g_movingModel;

        model->position.x = (move->x << 12) / 10;
        model->position.y = 0;
        model->position.z = (move->z << 12) / 10;
    }
}

void StopModelMove(void)
{
    g_modelMoveState = 0;
    g_movingModel->flags &= ~0x400000;
    SetAnimFrame(g_movingModel, 0, 0);
}

/* Moves the character along, and ends its move. */
void StepModelMove(void)
{
    s32 t = GetAnimProgress(g_movingModel);

    if (g_modelMoveState != 1 && g_modelMoveState != 3) {
        return;
    }
    if (t >= 0x1000) {
        if (g_modelMoveState == 1) {
            g_movingModel->position.x = MoveEvenly(0x1000, g_moveStartX, g_moveEndX);
            g_movingModel->position.z = EaseInOut(0x1000, g_moveStartZ, g_moveEndZ);
        }
        g_modelMoveState = 0;
        g_movingModel->flags &= ~0x400000;
        SetAnimFrame(g_movingModel, 0, 0);
    } else if (g_modelMoveState == 1) {
        g_movingModel->position.x = MoveEvenly(t, g_moveStartX, g_moveEndX);
        g_movingModel->position.z = EaseInOut(t, g_moveStartZ, g_moveEndZ);
    }
}

/* Puts the camera and the second character where the menu starts. */
void PlaceMenuModel(void)
{
    Move *move;

    if (g_shownModels[0] != NULL) {
        g_shownModels[0]->nodeFlags |= 1;
    }
    if (g_shownModels[1] != NULL) {
        g_shownModels[1]->nodeFlags &= ~1;
    }
    g_cameras[0].view.to.x = g_cameras[0].view.to.y = g_cameras[0].view.to.z = 0;
    g_cameras[0].view.from.x = 0;
    g_cameras[0].view.from.y = 0x52000;
    g_cameras[0].view.from.z = 0;
    MeasureView(&g_cameras[0].view);
    g_cameras[0].view.heading = 0x800;
    move = &g_modelMoves[g_menuScreen - 1][0];
    g_modelMove = move;
    g_movingModel->position.x = MoveEvenly(0x1000, 0, move->startX);
    g_movingModel->position.z = EaseInOut(0x1000, 0, move->startZ);
    g_modelMove = NULL;
}

/* Looks a picture of a sheet up. */
#define GET_PICTURE(sheet, index, picture) (*(picture) = (sheet)[index].image)

/* Draws the moving mark beside a line of a menu, and its glow. */
static __inline__ void DrawCursor(s32 menu, s32 first, s32 x, s32 y, s32 shade)
{
    s32 frame;
    s32 next;
    s32 image;

    frame = first + (NextRandom() & 7);
    GET_PICTURE(g_menuSheets[menu], frame, &image);
    next = frame + 8;
    DrawImage(POSITION(x, y), 0, image, 2);
    g_drawColor = GREY(shade);
    GET_PICTURE(g_menuSheets[menu], next, &image);
    DrawImage(POSITION(x, y), 0, image, 2);
    g_drawColor = 0;
}

void DrawMenuPointer(s32 menu)
{
    s32 pulse = g_menuClock % 400;
    s32 x;
    s32 y;
    s32 first;
    s32 choice;
    s32 shade;

    if (pulse > 200) {
        pulse = 400 - pulse;
    }
    shade = pulse + 0x30;
    choice = g_menuLine;
    if (menu == 1) {
        x = 0;
        y = choice * 21 + 125;
        first = 31;
    } else if (menu == 2) {
        x = 0;
        y = choice * 17 + 112;
        first = 50;
    } else if (menu == 3) {
        x = 0;
        y = choice * 19 + 36;
        if (choice == 4) {
            x = -7;
            y += 48;
        } else if (choice == 3) {
            y += 20;
        }
        first = 11;
    }
    DrawCursor(menu, first, x, y, shade);
}

void DrawMenuMarker(s32 menu)
{
    s32 pulse = g_menuClock % 400;
    s32 x;
    s32 shade;
    s32 y;
    s32 first;
    s32 choice;

    if (pulse > 200) {
        pulse = 400 - pulse;
    }
    shade = pulse + 0x30;
    if (menu == 1) {
        x = 99;
        choice = g_menuLine;
        y = choice * 20 + 139;
        if (choice == 2) {
            x = 101;
            y -= 2;
        }
        first = 47;
    } else if (menu == 2) {
        x = 99;
        choice = g_menuLine;
        first = 66;
        y = choice * 17 + 129;
    } else if (menu == 3) {
        return;
    }
    DrawCursor(menu, first, x, y, shade);
}

/* The index of the level at a place of the menu that shows two rows of two at a time. */
static __inline__ s32 LevelAt(s32 row, s32 column)
{
    return (g_mapScrollRow + row) * 2 + column;
}

/* The next three were macros in the original: the compiler moves nothing across their loops. */
#define RESET_COLOR()                                                                              \
    do {                                                                                           \
        g_drawColor = 0;                                                                           \
    } while (0)

/* Breaks a text at a space, and draws the second word 12 lines further down. */
#define DRAW_TWO_LINES(text, space, x, y)                                                          \
    do {                                                                                           \
        y -= 12;                                                                                   \
        *(space) = 0;                                                                              \
        DrawShadowedText(POSITION(x, y), (s32)(text), 9, (s32)g_fontSheets);                       \
        y += 12;                                                                                   \
        *(space) = ' ';                                                                            \
        DrawShadowedText(POSITION(x, y), (s32)((space) + 1), 9, (s32)g_fontSheets);                \
    } while (0)

/* `space` is a variable of the caller: DrawMenu has the level in it before. */
#define DRAW_NAME(name, x, y, space)                                                               \
    do {                                                                                           \
        space = (s32)strchr(name, ' ');                                                            \
        if (space != 0) {                                                                          \
            DRAW_TWO_LINES(name, (char *)space, x, y);                                             \
        } else {                                                                                   \
            DrawShadowedText(POSITION(x, y), (s32)(name), 9, (s32)g_fontSheets);                   \
        }                                                                                          \
    } while (0)

/* Draws the menu: 1 is the choice of players, 2 the levels of a war, 3 the options, 4 the maps. */
void DrawMenu(void)
{
    s32 names[2];
    s32 image;
    s32 pulse;
    s32 shade;
    s32 menu;
    s32 x;
    s32 y;
    s32 i;
    s32 j;
    s32 frame;
    char *text;
    s32 count;

    if (g_backgroundPicture != 0) {
        LoadBackground(g_backgroundPicture);
    } else {
        SetLightLevels(NULL, 0, -1, -1, NULL);
        DrawViewportGradient(GetFlatLitColor(&g_world->backgroundTop), GetFlatLitColor(&g_world->backgroundBottom));
    }
    if (g_menuScreen == 1) {
        pulse = g_menuClock % 400;
        g_menuClock += 15;
        if (pulse > 200) {
            pulse = 400 - pulse;
        }
        shade = pulse + 48;
        menu = 1;
        if (g_allPlayersCheat != 0) {
            DrawString(POSITION(304, 200), (s32) "All players", 2, (s32)g_fontSheets);
        }
        if (g_allLevelsCheat != 0) {
            DrawString(POSITION(304, 210), (s32) "All levels", 2, (s32)g_fontSheets);
        }
        if (g_playerSetup == 0 || g_playerSetup == 2 || g_playerSetup == 6) {
            GET_PICTURE(g_menuSheets[menu], 20, &image);
            DrawImage(POSITION(47, 73), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(g_menuSheets[menu], 21, &image);
                DrawImage(POSITION(47, 94), 0, image, 0);
            }
            text = (char *)GetSideName(0);
        } else if (g_playerSetup == 1 || g_playerSetup == 3 || g_playerSetup == 5) {
            GET_PICTURE(g_menuSheets[menu], 22, &image);
            DrawImage(POSITION(47, 73), 0, image, 0);
            if (g_flags2 & 0x4000) {
                GET_PICTURE(g_menuSheets[menu], 23, &image);
                DrawImage(POSITION(47, 94), 0, image, 0);
            }
            text = (char *)GetSideName(1);
        } else {
            GET_PICTURE(g_menuSheets[menu], 17, &image);
            DrawImage(POSITION(52, 72), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(g_menuSheets[menu], 18, &image);
                DrawImage(POSITION(119, 87), 0, image, 0);
            }
            if (g_flags2 & 0x4000) {
                GET_PICTURE(g_menuSheets[menu], 19, &image);
                DrawImage(POSITION(44, 87), 0, image, 0);
            }
            text = g_allText;
        }
        GetOpponentNames(g_settings.unk01[1], names);
        g_drawColor = 0x80803C3C;
        DrawString(POSITION(88, 60), (s32)text, 9, (s32)g_fontSheets);
        DrawString(POSITION(88, 122), names[0], 9, (s32)g_fontSheets);
        g_drawColor = 0;
        if (g_playerSetup == 1 || g_playerSetup == 2 || g_playerSetup == 8) {
            GET_PICTURE(g_menuSheets[menu], 27, &image);
            DrawImage(POSITION(190, 73), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(g_menuSheets[menu], 28, &image);
                DrawImage(POSITION(190, 94), 0, image, 0);
            }
            text = (char *)GetSideName(0);
        } else if (g_playerSetup == 0 || g_playerSetup == 3 || g_playerSetup == 7) {
            GET_PICTURE(g_menuSheets[menu], 29, &image);
            DrawImage(POSITION(190, 73), 0, image, 0);
            if (g_flags2 & 0x4000) {
                GET_PICTURE(g_menuSheets[menu], 30, &image);
                DrawImage(POSITION(190, 94), 0, image, 0);
            }
            text = (char *)GetSideName(1);
        } else {
            GET_PICTURE(g_menuSheets[menu], 24, &image);
            DrawImage(POSITION(194, 72), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(g_menuSheets[menu], 25, &image);
                DrawImage(POSITION(187, 87), 0, image, 0);
            }
            if (g_flags2 & 0x4000) {
                GET_PICTURE(g_menuSheets[menu], 26, &image);
                DrawImage(POSITION(262, 87), 0, image, 0);
            }
            text = g_allText;
        }
        g_drawColor = 0x803C3C80;
        DrawString(POSITION(232, 60), (s32)text, 9, (s32)g_fontSheets);
        DrawString(POSITION(232, 122), names[1], 9, (s32)g_fontSheets);
        g_drawColor = 0;
        for (i = 0; i < 3; i++) {
            j = i * 2 + 11; /* the picture of the line */

            y = i * 20 + 146;
            x = 104;
            if (i == 2) {
                x += 2;
                y -= 2;
            }
            if (g_menuLine == i) {
                g_drawColor = GREY(shade);
                GET_PICTURE(g_menuSheets[menu], j + 1, &image);
                DrawImage(POSITION(x, y), 0, image, 2);
                g_drawColor = 0;
                GET_PICTURE(g_menuSheets[menu], j, &image);
                DrawImage(POSITION(x, y), 0, image, 2);
            }
        }
        if (g_modelMoveState >= 2) {
            DrawMenuMarker(1);
            DrawMenuPointer(1);
        }
    } else if (g_menuScreen == 3) {
        pulse = g_menuClock % 400;
        g_menuClock += 15;
        if (pulse > 200) {
            pulse = 400 - pulse;
        }
        shade = pulse + 48;
        menu = 3;
        if (g_menuLine == 4) {
            g_drawColor = GREY(shade);
            GET_PICTURE(g_menuSheets[menu], 2, &image);
            DrawImage(POSITION(102, 178), 0, image, 2);
            g_drawColor = 0;
            GET_PICTURE(g_menuSheets[menu], 1, &image);
            DrawImage(POSITION(102, 178), 0, image, 2);
        }
        GET_PICTURE(g_menuSheets[menu], 3, &image);
        x = 179;
        y = 65;
        count = (s16)(g_settings.sfxVolume / 455);
        for (i = 0; i < count; i++, x += 10) {
            DrawImage(POSITION(x, y), 0, image, 0);
        }
        x = 179;
        y = 83;
        count = (s16)(g_settings.musicVolume / 455);
        for (i = 0; i < count; i++, x += 10) {
            DrawImage(POSITION(x, y), 0, image, 0);
        }
        frame = 5;
        if (g_settings.mono) {
            frame = 4;
        }
        GET_PICTURE(g_menuSheets[menu], frame, &image);
        DrawImage(POSITION(194, 102), 0, image, 0);
        if (g_modelMoveState >= 2) {
            DrawMenuMarker(3);
            DrawMenuPointer(3);
        }
    } else if (g_menuScreen == 2) {
        char title[40];

        pulse = g_menuClock % 400;
        g_menuClock += 15;
        if (pulse > 200) {
            pulse = 400 - pulse;
        }
        shade = pulse + 48;
        menu = 2;
        if (g_allMapsCheat != 0) {
            DrawString(POSITION(304, 200), (s32) "All maps", 2, (s32)g_fontSheets);
        } else if (g_settings.levels[g_settings.unk03] < g_warLevel - 1) {
            g_drawColor = 0x80202080;
        }
        frame = g_warLevel * 3;
        x = 51;
        GET_PICTURE(g_menuSheets[menu], frame, &image);
        DrawImage(POSITION(x, 67), 0, image, 0);
        x += PICTURE_WIDTH((Picture *)image);
        GET_PICTURE(g_menuSheets[menu], frame + 1, &image);
        DrawImage(POSITION(x, 54), 0, image, 0);
        x += PICTURE_WIDTH((Picture *)image);
        GET_PICTURE(g_menuSheets[menu], frame + 2, &image);
        DrawImage(POSITION(x, 67), 0, image, 0);
        g_drawColor = 0;
        sprintf(title, g_levelTitleFormat, g_warLevel + 1, FindText(g_warLevel + 200));
        DrawShadowedText(POSITION(160, 90), (s32)title, 9, (s32)g_fontSheets);
        GetOpponentNames(g_settings.unk03, names);
        y = 67;
        if (g_settings.levels[1] >= g_warLevel) {
            GET_PICTURE(g_menuSheets[menu], 36, &image);
            DrawImage(POSITION(52, 68), 0, image, 0);
        }
        if (g_settings.levels[2] >= g_warLevel) {
            GET_PICTURE(g_menuSheets[menu], 37, &image);
            DrawImage(POSITION(52, 89), 0, image, 0);
        }
        if (g_settings.levels[3] >= g_warLevel) {
            GET_PICTURE(g_menuSheets[menu], 38, &image);
            DrawImage(POSITION(59, 80), 0, image, 0);
        }
        text = (char *)GetSideName(0);
        g_drawColor = 0x80803C3C;
        DrawString(POSITION(88, 56), (s32)text, 9, (s32)g_fontSheets);
        DrawString(POSITION(88, 114), names[0], 9, (s32)g_fontSheets);
        g_drawColor = 0;
        if (g_settings.levels[4] >= g_warLevel) {
            GET_PICTURE(g_menuSheets[menu], 39, &image);
            DrawImage(POSITION(251, 68), 0, image, 0);
        }
        if (g_settings.levels[5] >= g_warLevel) {
            GET_PICTURE(g_menuSheets[menu], 40, &image);
            DrawImage(POSITION(251, 89), 0, image, 0);
        }
        if (g_settings.levels[6] >= g_warLevel) {
            GET_PICTURE(g_menuSheets[menu], 41, &image);
            DrawImage(POSITION(238, 80), 0, image, 0);
        }
        text = (char *)GetSideName(1);
        g_drawColor = 0x803C3C80;
        DrawString(POSITION(232, 56), (s32)text, 9, (s32)g_fontSheets);
        DrawString(POSITION(232, 114), names[1], 9, (s32)g_fontSheets);
        g_drawColor = 0;
        if (g_lockedNoticeShown != 0) {
            char *lines[4] = {
                "To play this War against the AI,",
                "you must first complete all",
                "previous Wars at the current",
                "or higher difficulty setting.",
            };

            DrawRect(POSITION(20, 134), POSITION(280, 72), 0x31000, 0x808080);
            DrawRectOutline(POSITION(24, 138), POSITION(272, 64), 0x202080);
            y = 145;
            for (i = 0; i < 4U; i++, y += 14) {
                DrawShadowedText(POSITION(160, y), (s32)lines[i], 9, (s32)g_fontSheets);
            }
            return;
        }
        i = g_menuLine;
        frame = i + 42;
        switch (i) {
        case 0:
            x = 102;
            y = 132;
            break;
        case 1:
            x = 104;
            y = 149;
            break;
        case 2:
            x = 104;
            y = 163;
            break;
        case 3:
            x = 104;
            y = 180;
            break;
        }
        g_drawColor = GREY(shade);
        GET_PICTURE(g_menuSheets[menu], frame + 4, &image);
        if (i == 0) {
            DrawImage(POSITION(x + 13, y - 2), 0, image, 2);
        } else if (i == 1) {
            DrawImage(POSITION(x + 1, y - 2), 0, image, 2);
        } else {
            DrawImage(POSITION(x, y), 0, image, 2);
        }
        g_drawColor = 0;
        GET_PICTURE(g_menuSheets[menu], frame, &image);
        DrawImage(POSITION(x, y), 0, image, 2);
        if (g_modelMoveState >= 2) {
            DrawMenuMarker(2);
            DrawMenuPointer(2);
        }
    } else if (g_menuScreen == 4) {
        s32 cursorRow;
        s32 cursorColumn;

        if (g_cyclePicture == -1) {
            g_cyclePicture = PickRandomMap(-1);
            g_cyclePreviousPicture = PickRandomMap(g_cyclePicture);
        }
        if (g_randomPicture == -1) {
            g_randomPicture = PickRandomMap(-1);
        }
        pulse = g_menuClock % 120;
        g_menuClock += 3;
        if (pulse > 60) {
            pulse = 120 - pulse;
        }
        shade = pulse + 98;
        menu = 4;
        cursorRow = g_menuLine / 2;
        cursorColumn = g_menuLine % 2;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 2; j++) {
                s32 step;

                x = i * 110 + 55;
                frame = LevelAt(i - 1, j);
                /* 79 to a row. The product is taken apart like this in the original too. */
                step = j;
                step = step * 4 + j;
                y = j * 84 - step + 55;
                if (frame >= g_menuItemCount) {
                    continue;
                }
                if (cursorRow == i + g_mapScrollRow - 1 && cursorColumn == j) {
                    g_drawColor = GREY(shade);
                }
                if (frame == 0) {
                    if (g_pictureFrames[0] < 30) {
                        s32 level = (30 - g_pictureFrames[0]) * 127 / 30;

                        GET_PICTURE(g_menuSheets[4], g_cyclePreviousPicture, &image);
                        g_drawColor = GREY(level);
                        DrawImage(POSITION(x, y), 0, image, 2);
                        level = 127 - level;
                        g_drawColor = GREY(level);
                    }
                    GET_PICTURE(g_menuSheets[4], g_cyclePicture, &image);
                    DrawImage(POSITION(x, y), 0, image, 2);
                    if (++g_pictureFrames[0] == 60) {
                        g_pictureFrames[0] = 0;
                        g_cyclePreviousPicture = g_cyclePicture;
                        g_cyclePicture = PickRandomMap(g_cyclePicture);
                    }
                } else {
                    if (frame == 1) {
                        GET_PICTURE(g_menuSheets[4], g_randomPicture, &image);
                        if (++g_pictureFrames[1] == 3) {
                            g_pictureFrames[1] = 0;
                            g_randomPicture = PickRandomMap(g_randomPicture);
                        }
                    } else {
                        if (frame == 16 && g_menuItemCount == 17 && (g_flags2 & 0x10000)) {
                            frame = 17;
                        }
                        GET_PICTURE(g_menuSheets[4], frame - 2, &image);
                    }
                    DrawImage(POSITION(x, y), 0, image, 0);
                }
                RESET_COLOR();
                if (cursorRow == i + g_mapScrollRow - 1) {
                    y += 62;
                    if (cursorColumn == j) {
                        char *name;
                        s32 left = x + 48;

                        if (frame == 0) {
                            name = WRITABLE_TEXT("Cycle Levels");
                        } else if (frame == 1) {
                            name = WRITABLE_TEXT("Random Level");
                        } else {
                            name = (char *)FindText(frame - 2);
                        }
                        DRAW_NAME(name, left, y, frame);
                    }
                }
            }
        }
        GET_PICTURE(g_menuSheets[menu], 18, &image);
        DrawImage(POSITION(54, 67), 0, image, 0);
        DrawImage(POSITION(55, 146), 0, image, 0);
        GET_PICTURE(g_menuSheets[menu], 19, &image);
        DrawImage(POSITION(261, 67), 0, image, 0);
        DrawImage(POSITION(262, 146), 0, image, 0);
        x = 54;
        y = 54;
        frame = 20;
        for (i = 0; i < 2; i++) {
            if (cursorRow == g_mapScrollRow - 1 && cursorColumn == i) {
                g_drawColor = GREY(shade);
            }
            GET_PICTURE(g_menuSheets[menu], frame, &image);
            DrawImage(POSITION(x, y), 0, image, 0);
            g_drawColor = 0;
            y += 79;
        }
        x = 164;
        y = 54;
        frame = 21;
        for (i = 0; i < 2; i++) {
            if (cursorRow == g_mapScrollRow && cursorColumn == i) {
                g_drawColor = GREY(shade);
            }
            GET_PICTURE(g_menuSheets[menu], frame, &image);
            DrawImage(POSITION(x, y), 0, image, 0);
            g_drawColor = 0;
            y += 79;
        }
        if (g_mapScrollRow >= 2) {
            g_drawColor = GREY(shade);
            GET_PICTURE(g_menuSheets[menu], 23, &image);
            DrawImage(POSITION(19, 121), 0, image, 2);
            g_drawColor = 0;
            GET_PICTURE(g_menuSheets[menu], 22, &image);
            DrawImage(POSITION(19, 121), 0, image, 2);
        }
        if (g_mapScrollRow < (g_menuItemCount - 1) / 2) {
            g_drawColor = GREY(shade);
            GET_PICTURE(g_menuSheets[menu], 25, &image);
            DrawImage(POSITION(284, 121), 0, image, 2);
            g_drawColor = 0;
            GET_PICTURE(g_menuSheets[menu], 24, &image);
            DrawImage(POSITION(284, 121), 0, image, 2);
        }
    }
}

/* Sets the screen up: the view, the two warriors on show and the callbacks. */
/* Puts one of the two warriors on show, `offset` away from where the camera looks. */
static __inline__ Object *ShowModel(s32 index, Object *type, s32 x, s32 y, s32 z)
{
    Object *model = CloneObject(type);

    if (model == NULL) {
        return NULL;
    }
    model->position = g_cameras[0].view.to;
    x += model->position.x;
    y += model->position.y;
    z += model->position.z;
    model->position.x = x;
    model->position.y = y;
    model->position.z = z;
    model->lastPosition = model->position;
    model->heading = 0;
    model->unk74 = model->unk76 = model->unk78 = model->unk7A = 0x180;
    model->unkB8 = 0;
    MakeRotationYX(&model->rotation, 0, model->heading);
    model->flags |= 0x500;
    model->controlIndex = -1;
    g_shownModels[index] = model;
    return model;
}

void SetUpMenuScene(void)
{
    Object *model;
    s32 i;

    for (i = 0; i < 2; i++) {
        g_shownModels[i] = NULL;
    }
    ResetWorld();
    g_world->ambientColor.vx = 0x100;
    g_world->ambientColor.vy = 0x100;
    g_world->ambientColor.vz = 0x100;
    ResetSceneLighting();
    g_world->sceneStarted |= 1;
    FillData((u8 *)&g_cameras[0].view, 0, sizeof(View));
    D_80124818 = 0x7FFFF000;
    SetCameraScreenDistance(g_cameras, GetDefaultScreenDistance(g_cameras));
    ShowModel(0, g_loadedModels[0], 0, 0x5000, 0);
    model = ShowModel(1, g_loadedModels[1], 0, 0, -0x800);
    model->nodeFlags |= 1;
    g_movingModel = model;
    g_world->backgroundTop.r = 2;
    g_world->backgroundTop.g = 0;
    g_world->backgroundTop.b = 0x2A;
    g_world->backgroundBottom.r = 0x4B;
    g_world->backgroundBottom.g = 0x2A;
    g_world->backgroundBottom.b = 7;
    g_hurryState = 1;
    g_currentAnim = -1;
    g_drawMenuCallback = DrawMenu;
    g_drawPromptsCallback = DrawMenuPrompts;
    SetCameraWait(0);
    g_shownView.from = NULL;
    g_shownView.to = NULL;
    g_flags = (g_flags | 0x10) & ~0x7000;
    InitPingPong(&g_linePulse, 7, 0x70000, 0x7F003F);
}

void ContinueModelGesture(void)
{
    if (g_modelMoveState == 2) {
        g_modelMoveState = 3;
        g_movingModel->flags |= 0x400000;
    }
}

/* Picks the frame of an animated picture on this screen, or the brightness of a menu line. */
s32 AnimateMenuImage(s32 frame, s32 kind, s32 speed, BankImage *image)
{
    s32 result = frame;

    if (kind == 2 || kind == 3 || kind == 4) {
        if (g_menuAppeared == 0 || g_menuTransition != 0) {
            return 0;
        }
        if (kind == 2) {
            result = g_menuLine == 0;
        } else if (kind == 3) {
            result = g_menuLine == 1;
        } else if (kind == 4) {
            result = g_menuLine == 2;
        } else {
            return result;
        }
        if (result == 1) {
            image->red = image->green = image->blue = StepPingPong(&g_linePulse);
        } else {
            image->red = image->green = image->blue = 0x7F;
        }
    } else if (kind == 0x10) {
        if (g_currentAnim == 7 && g_selectAnimTime >= 0) {
            g_selectAnimTime++;
            result = FixedMul(g_selectAnimTime, speed, 16);
            if (result == 15) {
                g_selectAnimTime = -1;
            }
        } else {
            result = 0;
        }
    } else if (kind == 0xF) {
        if (g_menuAppeared != 0) {
            result = 14;
        } else if (g_appearAnimTime < 0) {
            result = 0;
        } else {
            g_appearAnimTime++;
            result = FixedMul(g_appearAnimTime, speed, 16);
            if (result == 14) {
                g_menuAppeared = 1;
                g_appearAnimTime--;
            }
        }
    }
    return result;
}

/* Draws which buttons do something on this screen. */
void DrawMenuPrompts(void)
{
    s32 grey;
    s32 x;

    if (g_menuScreen == 1) {
        grey = g_menuLine != 2;
    } else if (g_menuScreen == 3) {
        if (g_menuLine == 3 || g_menuLine == 4) {
            grey = 0;
        } else {
            grey = 1;
        }
    } else if (g_menuScreen == 2) {
        if (g_lockedNoticeShown != 0) {
            DrawContinuePrompt(0x78);
            return;
        }
        if (g_menuLine == 2 || g_menuLine == 3) {
            grey = 0;
        } else {
            grey = 1;
        }
    } else {
        grey = 0;
        if (g_menuScreen != 4 && (g_menuAppeared == 0 || g_menuTransition != 0)) {
            return;
        }
    }
    if (grey == 0) {
        x = DrawAcceptPrompt(0x62);
    } else {
        x = DrawSelectPrompt(0x58);
    }
    DrawExitPrompt(x + 8);
}

/* Draws the message box, and closes it on a button. The pad moves between the two answers. */
void UpdateMessageBox(void)
{
    s32 x;
    s32 y;
    s32 i;
    s32 shade;

    if (!(g_flags & 0x20000000) && !(g_flags2 & 2)) {
        return;
    }
    if (g_messageBox.source == NULL) {
        if (g_messageBox.answer != NULL) {
            *g_messageBox.answer = g_messageBox.choice;
        }
        g_flags &= ~0x20000000;
        g_flags2 &= ~2;
        return;
    }
    if (g_time > g_messageBox.openTime) {
        if (g_flags & 0x20000000) {
            s32 pressed = NEWLY_HELD(g_messageBox.player);

            if ((pressed & 0x9F0) && (g_messageBox.kind != 2 || (pressed & PAD_CROSS))) {
                g_messageBox.source = NULL;
                return;
            }
        } else if (g_messageBox.openTime + 60 < g_time ||
                   (NEWLY_HELD(g_messageBox.player) & ~0x800)) {
            g_messageBox.source = NULL;
            return;
        }
    }
    x = g_messageBox.x;
    y = g_messageBox.y;
    x -= 2;
    y -= 2;
    DrawRect(POSITION(x, y),
                  POSITION((u16)(g_messageBox.width + 4), g_messageBox.height + 4), 0x1000, 0);
    x++;
    y++;
    DrawRect(POSITION(x, y),
                  POSITION((u16)(g_messageBox.width + 2), g_messageBox.height + 2), 0x1000,
                  g_messageBox.player == 0 ? 0x803C3C : 0x3C3C80);
    x++;
    y++;
    DrawRect(POSITION(x, y), POSITION(g_messageBox.width, g_messageBox.height), 0x1000, 0);
    x += g_messageBox.width >> 1;
    y += g_messageBox.lineHeight >> 1;
    if (g_messageBox.player == 0) {
        g_drawColor = 0x80803C3C;
    } else {
        g_drawColor = 0x803C3C80;
    }
    if (g_messageBox.kind == 2) {
        if (NEWLY_HELD(g_messageBox.player) & (PAD_UP | PAD_DOWN)) {
            QueueBankSfx(g_menuSounds, 0);
            g_messageBox.choice = 1 - g_messageBox.choice;
        }
        for (i = 0; i < g_messageBox.lineCount - 2; i++) {
            DrawString(POSITION(x, y), (s32)g_messageBox.lines[i], 9, (s32)g_messageSheets);
            y += g_messageBox.lineHeight;
        }
        g_drawColor = 0;
        shade = StepPingPong(&g_messageBox.pulse);
        if (g_messageBox.choice == 0) {
            g_drawColor = GREY(shade);
        } else {
            g_drawColor = 0x80404040;
        }
        DrawString(POSITION(x, y), (s32)g_messageBox.lines[i], 9, (s32)g_messageSheets);
        i++;
        y += g_messageBox.lineHeight;
        if (g_messageBox.choice == 1) {
            g_drawColor = GREY(shade);
        } else {
            g_drawColor = 0x80404040;
        }
        DrawString(POSITION(x, y), (s32)g_messageBox.lines[i], 9, (s32)g_messageSheets);
        g_drawColor = 0;
        DrawAcceptPrompt(0x7C);
    } else {
        for (i = 0; i < g_messageBox.lineCount; i++) {
            DrawString(POSITION(x, y), (s32)g_messageBox.lines[i], 9, (s32)g_messageSheets);
            y += g_messageBox.lineHeight;
        }
        g_drawColor = 0;
    }
}
