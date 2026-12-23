#include "common.h"
#include "level_load.h"
#include "u_8005CCB0.h"
#include "image_sheets.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "message_screens.h"
#include "question.h"
#include "draw_2d.h"
#include "music_and_relocate.h"
#include "u_8009AE98.h"
#include "u_8009B4E0.h"
#include "package_file.h"
#include "sound_memory.h"

s8 g_loadStep;
s8 g_loadSubStep;
s32 g_musicHeaderChannel;

s32 IsLevelLoaded(void)
{
    return g_loadStep == 0;
}

/* Loads a level, one step a frame: 1 and 2 pass on sound samples, 3 the background picture in strips
 * of 15 rows, 5 turns the files into what the game works with. Returns whether there is more to do. */
s8 UpdateLevelLoad(void)
{
    RECT rect;
    u8 *data;

    if (g_loadStep == 0) {
        return 0;
    }
    if (!IsReadDone()) {
        return 1;
    }
    switch (g_loadStep) {
    case 1:
        if (g_loadSubStep == 0) {
            u8 *samples;

            g_loadSubStep = 1;
            SetSoundBankSlot(2);
            samples = g_loadBuffer + GetFileOffset(0);
            TransferSamples(samples, GetFileSize(0));
            g_musicHeaderChannel = GetFileSize(0);
            g_soundMemoryNext += GetFileSize(0);
        } else if (IsSampleTransferDone()) {
            if (g_levelId >= 200) {
                g_loadStep = 2;
                g_loadSubStep = 0;
                ReadPackageFile(g_nextFile++, g_loadBuffer, 0);
            } else {
                g_loadStep = 3;
                g_loadSubStep = 0;
                ReadPackageFile(g_nextFile++, g_loadBuffer, 0);
            }
        }
        break;
    case 2:
        if (g_loadSubStep == 0) {
            u8 *samples;

            g_loadSubStep = 1;
            SpuSetTransferStartAddr(g_soundMemoryNext);
            samples = g_loadBuffer + GetFileOffset(0);
            TransferSamples(samples, GetFileSize(0));
        } else if (IsSampleTransferDone()) {
            g_loadStep = 3;
            g_loadSubStep = 0;
            ReadPackageFile(g_nextFile++, g_loadBuffer, 0);
        }
        break;
    case 3:
        rect.y = g_vramAreas[4].y + g_loadSubStep * 15;
        if (rect.y >= g_vramAreas[4].y + g_vramAreas[4].h) {
            g_loadSubStep = 0;
            g_loadStep = 5;
            ReadPackageFile(g_nextFile++, g_loadBuffer, 0);
            break;
        }
        rect.x = g_vramAreas[4].x;
        rect.w = g_vramAreas[4].w;
        rect.h = 15;
        if (rect.y + 15 > g_vramAreas[4].y + g_vramAreas[4].h) {
            rect.h = g_vramAreas[4].y + g_vramAreas[4].h - rect.y;
        }
        LoadImage(&rect,
                  (u32 *)((u16 *)(g_loadBuffer + GetFileOffset(0)) + g_loadSubStep * 15 * rect.w));
        g_loadSubStep++;
        break;
    case 5:
        data = g_loadBuffer + GetFileOffset(0);
        if (g_loadSubStep == 0) {
            u8 *images;

            ((Package *)data)->base = (s32)(data + 0xD0);
            g_levelPackage = data;
            images = g_loadBuffer + GetFileOffset(2);
            RelocateImageBank((LoadedBank *)images, (s32)images, -1);
            SetImageBank(4, (ImageBank *)images);
            g_loadSubStep = 1;
            break;
        }
        if (g_loadSubStep == 1) {
            SetSoundBankSlot(2);
            RelocatePackage((Package *)data, g_imageBank);
            g_sceneData = (SceneData *)(g_loadBuffer + GetFileOffset(3));
            g_fileData = g_loadBuffer;
            g_nextFile = 4;
            if (g_levelId >= 200) {
                g_nextFile = 6;
                LoadMapAssets();
            } else {
                LoadSelectAssets();
                LoadPickups();
            }
            LoadSurfaceEffects();
            LoadSceneWeapons();
            LoadSceneSummons();
            g_loadSubStep = 2;
            break;
        }
        if (g_loadSubStep == 2) {
            if (GetFileSize(1) > 0) {
                g_levelSounds = RelocateSfxBank((SfxBank *)(g_loadBuffer + GetFileOffset(1)));
            } else {
                g_levelSounds = NULL;
            }
            if (g_levelId >= 200) {
                u8 *header;

                header = g_loadBuffer + GetFileOffset(4);
                OpenMusic((s32)header, (s32)(g_loadBuffer + GetFileOffset(5)), g_musicHeaderChannel,
                              &g_sceneMusic);
            } else {
                OpenMusic(0, g_sceneData->musicFile, g_sceneData->musicChannel, &g_sceneMusic);
            }
            g_loadStep = 0;
            g_loadSubStep = 0;
        }
        return 0;
    }
    return 1;
}

void StartLevelLoad(s32 index)
{
    g_loadStep = 1;
    g_nextFile = index;
    g_loadSubStep = 0;
    ReadPackageFile(g_nextFile++, g_loadBuffer, 0);
}
