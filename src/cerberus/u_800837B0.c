#include "common.h"
#include "u_800837B0.h"
#include "u_8009A3DC.h"

void func_800837B0(s32 steps)
{
    s16 step = D_800C9FA4.unk0C + steps * 455;

    step /= 455;
    D_800C9FA4.unk0C = step * 455;
    if (D_800C9FA4.unk0C < 0) {
        D_800C9FA4.unk0C = 0;
    } else if (D_800C9FA4.unk0C > 0x1000) {
        D_800C9FA4.unk0C = 0x1000;
    }
}

void func_80083840(s32 steps)
{
    s32 volume = D_800C9FA4.musicVolume + steps * 455;

    volume = volume / 455 * 455;
    if (volume < 0) {
        volume = 0;
    } else if (volume > 0x1000) {
        volume = 0x1000;
    }
    if (volume != D_800C9FA4.musicVolume) {
        D_800C9FA4.musicVolume = volume;
        func_8009A978(D_800C9FA4.musicVolume);
    }
}

void func_800838E8(void)
{
    D_800C9FA4.mono = !D_800C9FA4.mono;
    func_8009ADD4(!D_800C9FA4.mono);
}

void func_80083920(void)
{
    s32 i;

    for (i = 1; i < 7; i++) {
        if (D_800C9FA4.levels[i] > D_800C9FA4.levels[0]) {
            D_800C9FA4.levels[0] = D_800C9FA4.levels[i];
        }
    }
    if (D_800C9FA4.levels[3] > D_800C9FA4.levels[2]) {
        D_800C9FA4.levels[2] = D_800C9FA4.levels[3];
    }
    if (D_800C9FA4.levels[3] > D_800C9FA4.levels[1]) {
        D_800C9FA4.levels[1] = D_800C9FA4.levels[3];
    } else if (D_800C9FA4.levels[2] > D_800C9FA4.levels[1]) {
        D_800C9FA4.levels[1] = D_800C9FA4.levels[2];
    }
    if (D_800C9FA4.levels[6] > D_800C9FA4.levels[5]) {
        D_800C9FA4.levels[5] = D_800C9FA4.levels[6];
    }
    if (D_800C9FA4.levels[6] > D_800C9FA4.levels[4]) {
        D_800C9FA4.levels[4] = D_800C9FA4.levels[6];
    } else if (D_800C9FA4.levels[5] > D_800C9FA4.levels[4]) {
        D_800C9FA4.levels[4] = D_800C9FA4.levels[5];
    }
    if (D_800C9FA4.levels[2] == 11) {
        SCRATCHPAD->flags2 |= 0x8000;
    }
    if (D_800C9FA4.levels[5] == 11) {
        SCRATCHPAD->flags2 |= 0x10000;
    }
    if (D_800C9FA4.levels[3] == 11) {
        SCRATCHPAD->flags2 |= 0x2000;
    }
    if (D_800C9FA4.levels[6] == 11) {
        SCRATCHPAD->flags2 |= 0x4000;
    }
}

void func_80083ADC(Settings *settings)
{
    D_800C9FA4 = *settings;
    func_80083920();
    func_8009A978(D_800C9FA4.musicVolume);
    func_8009ADD4(!D_800C9FA4.mono);
}

void func_80083B68(Settings *settings)
{
    *settings = D_800C9FA4;
}
