#include "common.h"
#include "scratch.h"
#include "u_80037384.h"
#include "u_8005A098.h"
#include "u_8005C068.h"
#include "u_8005CCB0.h"
#include "u_800837B0.h"
#include "u_80095D20.h"
#include "u_80098270.h"
#include "u_800991D4.h"
#include "u_80099C40.h"

/* This is the end of the file that starts in u_80095D20.c: both reach D_800DE6CC through $gp. They are
 * apart only until that part is C, because its strings come first and are still assembly. */
char *D_800DE6CC;

/* Warns the player when the memory card has no saved game and no room for one. */
void func_800973F8(void)
{
    s32 command;
    s32 result;
    s32 tries;

    func_800C1770(0);
    D_800E0AFA = 0;
    func_80037710(0);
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
            result = func_800C19F8(0, D_800DE6CC, 1);
            if (result == 5) {
                CardFile files[15];
                s32 count;
                s32 blocks;

                func_800C2398(0, D_800DE6FC, files, &count, 0, 15);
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

        func_8005AFEC(0);
        now = SCRATCHPAD->ticks;
        remaining = 30;
        result = 75;
        for (;; now = func_80099E38(now, &remaining)) {
            func_800992E4();
            func_80098D6C(0);
            func_800986F0(XY(0xA0, 0x28), "WARNING:", 1, D_8011BF38);
            func_800986F0(XY(0xA0, 0x46), "You will need a Memory Card", 1, D_8011BF38);
            func_800986F0(XY(0xA0, 0x50), "(with at least 1 block free)", 1, D_8011BF38);
            func_800986F0(XY(0xA0, 0x5A), "in Memory Card Slot 1", 1, D_8011BF38);
            func_800986F0(XY(0xA0, 0x64), "to save your current game.", 1, D_8011BF38);
            func_800986F0(XY(0xA0, 0x82), "Better have one ready.", 1, D_8011BF38);
            if (--result < 0) {
                func_8003814C(120);
            }
            func_800993E4();
            if (result < 0) {
                func_8005D1B4(1);
                if (D_800DDD10[D_800E0AFA] & ~D_800DDD18[D_800E0AFA] & 0x40) {
                    func_8005CBDC(D_800DE8E4, 2);
                    func_8005CA00();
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
            result = func_800C19F8(0, D_800DE6CC, 1);
            if (result == 0) {
                SaveFile file;

                func_800C1B70(&file, 0, sizeof(file));
                func_800C25B8(0, &command, &result);
                func_800C1B28();
                if (result == 0) {
                    if (merge) {
                        Settings *settings = &file.settings;
                        for (i = 0; i < 7; i++) {
                            if (D_800C9FA4.levels[i] < settings->levels[i]) {
                                D_800C9FA4.levels[i] = settings->levels[i];
                            }
                        }
                        func_80083920();
                    } else {
                        func_80083ADC(&file.settings);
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

void func_80097738(s8 merge)
{
    s8 loaded = LoadGame(merge);

    if (merge == 0 && !loaded && !func_80099DEC(0) && !func_80099DEC(1)) {
        D_800C9FA4.unk01[1] = 0;
    }
    D_800C9FA4.levels[0] = 0xB;
}

void func_80097924(void)
{
    func_800C1470(1);
    func_800C14BC();
}
