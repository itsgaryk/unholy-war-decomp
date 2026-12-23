#include "common.h"
#include "card_menu.h"
#include "u_8005A098.h"
#include "scratch.h"
#include "u_8005C068.h"
#include "u_8005CCB0.h"
#include "u_800837B0.h"
#include "u_8009794C.h"
#include "u_80095D20.h"
#include "u_80098270.h"
#include "u_800991D4.h"
#include "u_80099C40.h"
#include "u_8009CC78.h"

char *D_800DE6CC;

#define PRESSED(player) (D_800DDD10[player] & ~D_800DDD18[player])
#define GREY(level) (((level) & 0xFF) << 16 | ((level) & 0xFF) << 8 | (level) | 0x80000000)

static inline void ResetStatus(s8 status)
{
    D_800E0AF8.choice = 0;
    D_800E0AF8.status = status;
}

/* The bottom of the screen: a message, or else what the buttons do. action is what the cross button
 * does, if anything, and starts at x. */
static inline void ShowFooter(char *message, char *action, s32 x)
{
    if (message != NULL) {
        func_80037384(XY(160, 195), message, 9, D_8011BF38);
    } else {
        if (action != NULL) {
            DrawnImage *image;

            func_8004045C(D_8011BF50, 0, &image);
            func_800374C0(XY(x, 213), 0, image, 0);
            x += IMAGE_WIDTH(image) + 4;
            x = func_80037384(XY(x & 0xFFFF, 215), action, 8, D_8011BF38) + 8;
        }
        func_80037848(x);
        if (PRESSED(D_800E0AF8.player) & 0x10) {
            func_8005CBDC(D_800DE8E4, 1);
            D_800E0AF8.flags &= ~CARD_OPEN;
        }
    }
}

static inline void SwitchColumn(s32 pressed)
{
    if (pressed & 0xA000) {
        D_800E0AF8.choice ^= 1;
    }
}

static inline void MoveChoice(u16 pressed)
{
    if (pressed & 0xF000) {
        func_8005CBDC(D_800DE8E4, 0);
        SwitchColumn(pressed);
        if (pressed & 0x5000) {
            D_800E0AF8.choice ^= 2;
        }
    }
}

#define SWITCH_ANSWER(answer)                                                                      \
    do {                                                                                           \
        func_8005CBDC(D_800DE8E4, 0);                                                              \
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
        D_800DE994 = colour;
    } else {
        D_800DE994 = 0x80404040;
    }
    func_80037384(XY(140, 201), D_800DE6DC, 9, D_8011BF38);
    D_800DE994 = 0;
    if (chosen == 1) {
        D_800DE994 = colour;
    } else {
        D_800DE994 = 0x80404040;
    }
    func_80037384(XY(180, 201), D_800DE6E0, 9, D_8011BF38);
    D_800DE994 = 0;
}

/* Asks a yes or no question. */
#define ASK(question, answer, colour)                                                              \
    {                                                                                              \
        func_80037384(XY(160, 189), question, 9, D_8011BF38);                                      \
        if (PRESSED(D_800E0AF8.player) & 0xA000) {                                                 \
            SWITCH_ANSWER(answer);                                                                 \
        }                                                                                          \
        DrawAnswers(answer, colour);                                                               \
    }

/* The memory card's load screen, called for every frame. */
void func_80095D20(void)
{
    s32 result; /* of the card, then the colour of the chosen slot */
    s32 pressed;

    if (!(g_flags2 & 8)) {
        if (g_flags & 0x8000) {
            func_80037600(7, D_800DE9A4 + 0x26800);
            D_800E0AF8.buffer =
                (SaveBlock *)(D_800DE9A4 + (func_8009CED0(0) + 0x26800) + func_8009CEB8(0));
        } else {
            func_80037600(7, D_800DE9A4 + 0x42000);
            D_800E0AF8.buffer = (SaveBlock *)(D_800DE9A4 + 0x69100);
        }
        ResetStatus(-2);
        D_800E0AF8.unk09 = -1;
        D_800E0AF8.unk08 = 0;
        D_800E0AF8.flags = CARD_OPEN;
        g_flags2 = (g_flags2 | 8) & ~0x1000000;
        func_8005E9FC(&D_800E0AF8.glow, 7, 0x70000, 0xFF0055);
        func_800C25A4(func_80097974);
        func_800C1770(0);
        func_80037710(0);
        while (!func_8009CDA0()) {
        }
        D_800DE9A8 = D_800DE998 + func_8009CED0(0);
        func_8005AFEC(0);
    }
    func_8005D1B4(1);
    if (!(D_800E0AF8.flags & CARD_LOADED)) {
        if (D_800E0AF8.flags & CARD_ANSWERED) {
            D_800E0AF8.flags &= ~CARD_ANSWERED;
            result = D_800E0AF8.result;
            switch (D_800E0AF8.event) {
            case 1:
            case 2:
                if (result == 1 || result == 2) {
                    D_800E0AF8.unk08 = 3;
                    D_800E0AF8.flags &= ~CARD_LISTED;
                    func_800C1554(0);
                } else if (result == 3) {
                    result = -2;
                    D_800E0AF8.unk08 = 0;
                    D_800E0AF8.flags &= ~CARD_LISTED;
                    func_800C1770(0);
                } else if (result == 4) {
                unformatted:
                    D_800E0AF8.unk08 = 3;
                    D_800E0AF8.flags &= ~CARD_LISTED;
                    func_800C1554(0);
                } else if (result == 0) {
                    if (D_800E0AF8.status == 4) {
                        result = 4;
                        goto unformatted;
                    }
                    if (D_800E0AF8.flags & CARD_LISTED) {
                        func_800C1554(0);
                    } else {
                        result = func_800C19F8(0, D_800DE6CC, 1);
                        if (result != 0) {
                            D_800E0AF8.unk08 = 3;
                            func_800C1554(0);
                        } else {
                            D_800E0AF8.unk08 = 0;
                            D_800E0AF8.flags |= CARD_BUSY;
                            func_800C1B70(D_800E0AF8.buffer, 0, SAVE_SIZE);
                            result = -1;
                        }
                    }
                }
                break;
            case 5:
                if (result == 0) {
                    D_800E0AF8.flags |= CARD_LISTED;
                    func_80079E78(D_800E0AF8.labels, D_800E0AF8.buffer->matches);
                }
                func_800C1B28();
                D_800E0AF8.flags &= ~CARD_BUSY;
                func_800C1554(0);
                break;
            }
            D_800E0AF8.status = result;
        }
    }
    func_800992E4();
    func_8009978C((u32 *)D_800DE9A8);
    result = func_8005EA70(&D_800E0AF8.glow);
    result = GREY(result);
    if (D_800E0AF8.flags & CARD_LOADED) {
        if (--D_800E0AF8.timer == 0) {
            D_800E0AF8.flags &= ~CARD_OPEN;
        }
        func_800957C4(result);
    } else if (D_800E0AF8.flags & CARD_LISTED) {
        if (!(D_800E0AF8.flags & CARD_BUSY)) {
            pressed = PRESSED(D_800E0AF8.player);
            if (pressed & 0x40) {
                if (D_800E0AF8.labels[D_800E0AF8.choice].unk00 != -1) {
                    func_80079A88(D_800E0AF8.buffer->matches, D_800E0AF8.choice);
                    D_800E0AF8.timer = 30;
                    D_800E0AF8.unk08 = 1;
                    D_800E0AF8.flags |= CARD_LOADED;
                } else {
                    D_800E0AF8.unk09 = -1;
                    D_800E0AF8.unk08 = 3;
                }
            } else {
                MoveChoice(pressed);
            }
        }
        func_800957C4(result);
    } else if (D_800E0AF8.status >= 0) {
        func_80037384(XY(160, 116), D_800CA0A0[D_800E0AF8.status], 9, D_8011BF38);
    }
    if (D_800E0AF8.flags & CARD_LOADED) {
        ShowFooter("Loading...", NULL, 0);
    } else if (D_800E0AF8.status == -2 || (D_800E0AF8.flags & CARD_BUSY)) {
        ShowFooter("Accessing...", NULL, 0);
    } else if (D_800E0AF8.status == 0) {
        ShowFooter(NULL, D_800DE6E4, 100);
    } else {
        ShowFooter(NULL, NULL, 130);
    }
    if (D_800DE9BC == 2) {
        func_8005B010();
    }
    func_800993E4();
    func_80095B5C();
    if (!(D_800E0AF8.flags & CARD_OPEN)) {
        func_800959F4();
    }
}

static inline void FillHeader(SaveHeader *header)
{
    header->magic[0] = 'S';
    header->magic[1] = 'C';
    header->iconType = 0x11;
    header->blocks = 1;
    func_800383C4("The Unholy War", header->title, 0x20);
    func_80098F48(header->unused, 0, sizeof(header->unused));
    header->palette = D_800CA080;
    header->icon = D_800CA000;
}

static inline void FillBlock(SaveBlock *block)
{
    FillHeader(&block->header);
    func_80083B68(&block->settings);
}

/* The memory card's save screen, called for every frame. */
void func_8009646C(void)
{
    s32 result; /* of the card, then the colour of what is chosen */
    s32 pressed;
    s32 i;

    if (!(g_flags2 & 4)) {
        func_80037600(8, D_800DE9A4 + 0x42000);
        D_800E0AF8.buffer = (SaveBlock *)(D_800DE9A4 + 0x69100);
        ResetStatus(-2);
        D_800E0AF8.unk09 = -1;
        D_800E0AF8.unk08 = 0;
        D_800E0AF8.flags = CARD_OPEN;
        g_flags2 |= 4;
        func_8005E9FC(&D_800E0AF8.glow, 7, 0x70000, 0xFF0055);
        func_800C25A4(func_80097974);
        func_800C1770(0);
        func_80037710(0);
        while (!func_8009CDA0()) {
        }
        D_800DE9A8 = D_800DE998 + func_8009CED0(0);
        func_8005AFEC(0);
    }
    func_8005D1B4(1);
    if (!(D_800E0AF8.flags & CARD_SAVED)) {
        if (D_800E0AF8.flags & CARD_ANSWERED) {
            D_800E0AF8.flags &= ~CARD_ANSWERED;
            result = D_800E0AF8.result;
            switch (D_800E0AF8.event) {
            case 1:
            case 2:
                if (result == 1 || result == 2) {
                    if (D_800E0AF8.flags & (CARD_FULL | CARD_ASK_FORMAT | CARD_FORMAT)) {
                        D_800E0AF8.unk09 = -1;
                    }
                    D_800E0AF8.unk08 = 3;
                    D_800E0AF8.flags &= ~CARD_STATE;
                    func_800C1554(0);
                } else if (result == 3) {
                    result = -2;
                    D_800E0AF8.unk08 = 0;
                    D_800E0AF8.flags &= ~CARD_STATE;
                    func_800C1770(0);
                } else if (result == 4) {
                unformatted:
                    if (D_800E0AF8.flags & CARD_FORMAT) {
                        D_800E0AF8.flags &= ~CARD_FORMAT_STATE;
                        result = func_800C2950(0);
                        if (result == 0) {
                            goto create;
                        }
                        func_800C1554(0);
                    } else {
                        if (!(D_800E0AF8.flags & CARD_ASK_FORMAT)) {
                            D_800E0AF8.unk08 = 3;
                            D_800E0AF8.flags |= CARD_ASK_FORMAT;
                            D_800E0AF8.choice = 1;
                        }
                        func_800C1554(0);
                    }
                } else if (result == 0) {
                    if (D_800E0AF8.flags & (CARD_ASK_FORMAT | CARD_FORMAT)) {
                        result = 4;
                        goto unformatted;
                    }
                    if (D_800E0AF8.flags & CARD_FULL) {
                        result = 7;
                        func_800C1554(0);
                    } else if (!(D_800E0AF8.flags & CARD_LISTED)) {
                        D_800E0AF8.unk08 = 0;
                        result = func_800C19F8(0, D_800DE6CC, 1);
                        if (result == 5) {
                        create:
                            result = func_800C26C8(0, D_800DE6CC, 1);
                            if (result == 0) {
                                for (i = 0; i < SAVE_SLOTS; i++) {
                                    D_800E0AF8.labels[i].unk00 = -1;
                                }
                                func_80098F48((u8 *)D_800E0AF8.buffer, 0, SAVE_SIZE);
                                D_800E0AF8.flags |= CARD_CREATING;
                                goto write;
                            }
                            if (result == 7) {
                                D_800E0AF8.flags |= CARD_FULL;
                            }
                            D_800E0AF8.unk08 = 3;
                            func_800C1554(0);
                        } else if (result == 0) {
                            D_800E0AF8.flags |= CARD_BUSY;
                            func_800C1B70(D_800E0AF8.buffer, 0, SAVE_SIZE);
                            result = -1;
                        } else {
                            D_800E0AF8.unk08 = 3;
                            func_800C1554(0);
                        }
                    } else if (D_800E0AF8.flags & CARD_SAVE) {
                        D_800E0AF8.flags |= CARD_SAVING;
                    write:
                        D_800E0AF8.flags = (D_800E0AF8.flags & ~CARD_SAVE) | CARD_BUSY;
                        FillBlock(D_800E0AF8.buffer);
                        result = func_800C19F8(0, D_800DE6CC, 2);
                        if (result == 0) {
                            func_800C1D5C(D_800E0AF8.buffer, 0, SAVE_SIZE);
                        } else {
                            D_800E0AF8.flags &= ~CARD_BUSY;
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
                    D_800E0AF8.flags |= CARD_LISTED;
                    func_80079E78(D_800E0AF8.labels, D_800E0AF8.buffer->matches);
                    if (D_800E0AF8.flags & CARD_SAVING) {
                        D_800E0AF8.flags |= CARD_SAVED;
                        D_800E0AF8.timer = 60;
                    }
                }
                func_800C1B28();
                D_800E0AF8.flags &= ~(CARD_CREATING | CARD_SAVING | CARD_BUSY);
                func_800C1554(0);
                break;
            }
            D_800E0AF8.status = result;
        }
    }
    func_800992E4();
    func_8009978C((u32 *)D_800DE9A8);
    result = func_8005EA70(&D_800E0AF8.glow);
    result = GREY(result);
    if (D_800E0AF8.flags & CARD_SAVED) {
        if (--D_800E0AF8.timer == 0) {
            D_800E0AF8.flags &= ~CARD_OPEN;
        }
        func_800957C4(result);
    } else if (D_800E0AF8.flags & CARD_LISTED) {
        if (!(D_800E0AF8.flags & (CARD_BUSY | CARD_SAVE))) {
            if (D_800E0AF8.flags & CARD_ASK_OVERWRITE) {
                if (PRESSED(D_800E0AF8.player) & 0x40) {
                    if (D_800E0AF8.timer == 0) {
                        D_800E0AF8.unk08 = 2;
                        func_80079D40(D_800E0AF8.buffer->matches, D_800E0AF8.choice);
                        D_800E0AF8.flags |= CARD_SAVE;
                    } else {
                        func_8005CBDC(D_800DE8E4, 2);
                    }
                    D_800E0AF8.flags &= ~CARD_ASK_OVERWRITE;
                } else {
                    ASK("Overwrite save game?", D_800E0AF8.timer, result);
                }
            } else {
                pressed = PRESSED(D_800E0AF8.player);
                if (pressed & 0x40) {
                    if (D_800E0AF8.labels[D_800E0AF8.choice].unk00 != -1) {
                        D_800E0AF8.timer = 1;
                        D_800E0AF8.flags |= CARD_ASK_OVERWRITE;
                        func_8005CBDC(D_800DE8E4, 2);
                    } else {
                        D_800E0AF8.unk08 = 2;
                        func_80079D40(D_800E0AF8.buffer->matches, D_800E0AF8.choice);
                        D_800E0AF8.flags |= CARD_SAVE;
                    }
                } else {
                    MoveChoice(pressed);
                }
            }
        }
        func_800957C4(result);
    } else if (D_800E0AF8.status >= 0) {
        func_80037384(XY(160, 116), D_800CA0A0[D_800E0AF8.status], 9, D_8011BF38);
        if (D_800E0AF8.status == 4) {
            if (PRESSED(D_800E0AF8.player) & 0x40) {
                func_8005CBDC(D_800DE8E4, 2);
                if (D_800E0AF8.choice == 0) {
                    D_800E0AF8.flags |= CARD_FORMAT;
                } else {
                    D_800E0AF8.flags &= ~CARD_OPEN;
                }
            } else if (!(D_800E0AF8.flags & CARD_FORMAT)) {
                ASK("Format memory card?", D_800E0AF8.choice, result);
            }
        } else if (D_800E0AF8.status == 7) {
            func_80037384(XY(160, 195), "Saving games requires 1 block.", 9, D_8011BF38);
        }
    }
    if (D_800E0AF8.flags & CARD_SAVED) {
        ShowFooter("Game saved.", NULL, 0);
    } else if ((D_800E0AF8.flags & CARD_ASK_OVERWRITE) ||
               (D_800E0AF8.status == 4 && !(D_800E0AF8.flags & CARD_FORMAT))) {
        func_80037EBC(124);
    } else if (D_800E0AF8.flags & CARD_FORMAT) {
        ShowFooter("Formatting...", NULL, 0);
    } else if (D_800E0AF8.flags & (CARD_SAVING | CARD_SAVE)) {
        ShowFooter("Saving...", NULL, 0);
    } else if (D_800E0AF8.flags & CARD_CREATING) {
        ShowFooter("Finding 1 block for 4 saves...", NULL, 0);
    } else if (D_800E0AF8.status == -2 || (D_800E0AF8.flags & (CARD_BUSY | CARD_SAVE))) {
        ShowFooter("Accessing...", NULL, 0);
    } else if (D_800E0AF8.status == 0) {
        ShowFooter(NULL, D_800DE6EC, 100);
    } else if (D_800E0AF8.status == 4) {
        ShowFooter(NULL, D_800DE6F4, 124);
    } else {
        ShowFooter(NULL, NULL, 130);
    }
    if (D_800DE9BC == 2) {
        func_8005B010();
    }
    func_800993E4();
    func_80095B5C();
    if (!(D_800E0AF8.flags & CARD_OPEN)) {
        func_800959F4();
    }
}

/* Warns the player when the memory card has no saved game and no room for one. */
void func_800973F8(void)
{
    s32 command; /* of the card, then the index of a file: the original used one variable */
    s32 result; /* of the card, then the frames until the warning can be closed */
    s32 tries;

    func_800C1770(0);
    D_800E0AF8.player = 0;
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
                if (D_800DDD10[D_800E0AF8.player] & ~D_800DDD18[D_800E0AF8.player] & 0x40) {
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
