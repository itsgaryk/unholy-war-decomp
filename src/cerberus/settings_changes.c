#include "common.h"
#include "settings_changes.h"
#include "music_and_relocate.h"

void ChangeSfxVolume(s32 steps)
{
    s16 step = g_settings.sfxVolume + steps * 455;

    step /= 455;
    g_settings.sfxVolume = step * 455;
    if (g_settings.sfxVolume < 0) {
        g_settings.sfxVolume = 0;
    } else if (g_settings.sfxVolume > 0x1000) {
        g_settings.sfxVolume = 0x1000;
    }
}

void ChangeMusicVolume(s32 steps)
{
    s32 volume = g_settings.musicVolume + steps * 455;

    volume = volume / 455 * 455;
    if (volume < 0) {
        volume = 0;
    } else if (volume > 0x1000) {
        volume = 0x1000;
    }
    if (volume != g_settings.musicVolume) {
        g_settings.musicVolume = volume;
        SetMusicVolume(g_settings.musicVolume);
    }
}

void ToggleMono(void)
{
    g_settings.mono = !g_settings.mono;
    SetStereo(!g_settings.mono);
}

void UpdateUnlockedLevels(void)
{
    s32 i;

    for (i = 1; i < 7; i++) {
        if (g_settings.levels[i] > g_settings.levels[0]) {
            g_settings.levels[0] = g_settings.levels[i];
        }
    }
    if (g_settings.levels[3] > g_settings.levels[2]) {
        g_settings.levels[2] = g_settings.levels[3];
    }
    if (g_settings.levels[3] > g_settings.levels[1]) {
        g_settings.levels[1] = g_settings.levels[3];
    } else if (g_settings.levels[2] > g_settings.levels[1]) {
        g_settings.levels[1] = g_settings.levels[2];
    }
    if (g_settings.levels[6] > g_settings.levels[5]) {
        g_settings.levels[5] = g_settings.levels[6];
    }
    if (g_settings.levels[6] > g_settings.levels[4]) {
        g_settings.levels[4] = g_settings.levels[6];
    } else if (g_settings.levels[5] > g_settings.levels[4]) {
        g_settings.levels[4] = g_settings.levels[5];
    }
    if (g_settings.levels[2] == 11) {
        g_flags2 |= 0x8000;
    }
    if (g_settings.levels[5] == 11) {
        g_flags2 |= 0x10000;
    }
    if (g_settings.levels[3] == 11) {
        g_flags2 |= 0x2000;
    }
    if (g_settings.levels[6] == 11) {
        g_flags2 |= 0x4000;
    }
}

void ApplySettings(Settings *settings)
{
    g_settings = *settings;
    UpdateUnlockedLevels();
    SetMusicVolume(g_settings.musicVolume);
    SetStereo(!g_settings.mono);
}

void CopySettings(Settings *settings)
{
    *settings = g_settings;
}
