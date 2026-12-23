#include "common.h"
#include "scratch.h"
#include "frontend_imports.h"
#include "u_80037384.h"
#include "u_8005E2E4.h"
#include "u_8006082C.h"
#include "u_80082498.h"
#include "settings.h"
#include "u_80038CA0.h"
#include "u_800539F8.h"
#include "u_800634F0.h"
#include "u_80098270.h"
#include "u_80099C40.h"
#include "u_80038560.h"
#include "u_800386AC.h"
#include "u_8009A3DC.h"
#include "u_8002B57C.h"
#include "u_8005CCB0.h"
#include "u_8005A098.h"

static PingPong D_800DE790;
s8 D_800DE7A0;
s8 D_800DE7A4;
static s8 D_800DE7A8;  /* how many characters the winner has left */
static s16 D_800DE7AC; /* the cost of all that the winner had */
static s16 D_800DE7B0; /* the part of it that is left, in percent */
static PingPong D_800DE7B4;

void func_8006082C(s32 index)
{
    D_800DE7A0 = index;
    D_800DE7A4 = D_800E06FC[index].current;
}

void func_8006085C(s32 *a, s32 *b)
{
    *a = D_800DE7A0;
    *b = D_800DE7A4;
}

s32 func_80060874(s32 index)
{
    return D_800E06FC[index].current;
}

/* Whether a character is one of five (2, 6, 11, 12 and 14); what they have in common is unknown. */
#define IS_SPECIAL(c) ((c) == 2 || (c) == 6 || (c) == 11 || (c) == 12 || (c) == 14)

static __inline__ s32 PickCharacter(SelectState *state)
{
    state->current = func_8005BAE0() % (u32)state->count;
    return state->characters[state->current];
}

/* Picks two characters at random, not the same one twice and not two of the special ones. */
void func_80060898(void)
{
    s32 first;
    s32 second;
    SelectState *other;

    first = PickCharacter(&D_800E06FC[0]);
    func_800572F0(0, first);
    func_80058DD8(0, 0);
    other = &D_800E06FC[1];
    do {
        second = PickCharacter(other);
    } while (second == first || (IS_SPECIAL(first) && IS_SPECIAL(second)));
    func_800572F0(1, second);
    func_80058DD8(1, 0);
}

s32 func_800609E8(s32 index)
{
    return D_800C9168[index];
}

void func_80060A04(s32 index, s32 *out)
{
    if (index < 4) {
        out[0] = D_800C9160;
    } else {
        out[0] = D_800C9144[index];
    }
    if (index == 0) {
        out[1] = D_800C9164;
    } else if (index >= 4) {
        out[1] = D_800C9160;
    } else {
        out[1] = D_800C9150[index];
    }
}

/* Fills in the panel for one entry of a player's list. */
#define SET_PANEL(panel, state, player, entry)                                \
    {                                                                         \
        (panel).portrait = (state)->characters[entry];                        \
        if (g_flags & 0x40000) {                                              \
            func_8003A394(player, entry, (FightHealth *)&(panel).visible);    \
        } else {                                                              \
            (panel).visible = (panel).unk06 = D_800DE8EC[(panel).portrait].maxHealth; \
            (panel).unk08 = (panel).unk0A = D_800DE8EC[(panel).portrait].maxEnergy; \
        }                                                                     \
        (panel).value = (state)->values[entry];                               \
    }

/* Draws the characters that a player can choose from, down one edge of the screen. */
void func_80060A7C(s32 side)
{
    SelectState *state;
    Picture *frame;
    Picture *picture;
    s32 lastX;
    s32 shift;
    s32 count;
    s32 currentX;
    s32 otherX;
    s32 row;
    s32 y;
    s32 x;
    s32 i;
    s32 top;

    if (!(g_flags & 0x40000) || !(g_flags & (4 << side))) {
        state = &D_800E06FC[side];
        if (state->unk04 != 0) {
            currentX = 12 - state->unk04 * 12 / 10;
        } else {
            currentX = 12;
        }
        if (side == 0) {
            otherX = -12;
            lastX = -currentX;
            currentX -= 12;
        } else {
            otherX = 268;
            lastX = currentX + 256;
            currentX = 268 - currentX;
        }
        if (state->unk02 < 7) {
            if (side == 0) {
                shift = state->unk02 * 64 / 7 - 64;
            } else {
                shift = 64 - state->unk02 * 64 / 7;
            }
        } else {
            shift = 0;
        }
        func_8004045C(&D_800E06BC[side], 0, &frame);
        count = 5;
        if (state->unk04 != 0) {
            count = 6;
            if (state->lastCursor < state->cursor) {
                y = state->cursor * 48 - state->unk04 * 48 / 10;
            } else {
                y = state->cursor * 48 + state->unk04 * 48 / 10;
            }
            top = y / 48;
            row = top - 2;
            y = top * 48 - y;
        } else {
            y = 0;
            row = state->cursor - 2;
        }
        for (i = 0; i < count; i++) {
            if (row == state->cursor) {
                x = currentX;
            } else if (row == state->lastCursor) {
                x = lastX;
            } else {
                x = otherX;
            }
            x += shift;
            func_80098270((x & 0xFFFF) | (y << 16), 0, (s32)frame, 0);
            if (row >= 0 && row < state->count) {
                func_8004045C(&D_800E0600[state->characters[row] + 4], 0, &picture);
                func_80098270(((x + 16) & 0xFFFF) | ((y + 8) << 16), 0, (s32)picture,
                              side == 0 ? 8 : 0);
                if (!((state->flags >> row) & 1)) {
                    func_8004045C(&D_800E0600[1], 0, &picture);
                    func_80098270(((x + 13) & 0xFFFF) | ((y + 4) << 16), 0, (s32)picture, 0);
                }
            }
            y += 48;
            row++;
        }
        if (side == 0) {
            otherX = -12;
            currentX = 0;
        } else {
            otherX = 268;
            currentX = 268;
        }
        otherX += shift;
        currentX += shift;
        func_8004045C(&D_800E06BC[4], side, &picture);
        func_80098270((otherX & 0xFFFF) | (56 << 16), 0, (s32)picture, 0);
        func_8004045C(&D_800E06BC[5], side, &picture);
        func_80098270((otherX & 0xFFFF) | (120 << 16), 0, (s32)picture, 0);
        func_8004045C(&D_800E06BC[6], 0, &picture);
        func_80098270(currentX & 0xFFFF, XY(52, 56), (s32)picture, 0);
        func_80098270((currentX & 0xFFFF) | (184 << 16), XY(52, 56), (s32)picture, 0);
        if (state->unk02 >= 8) {
            SelectPanel panel;

            panel.side = side;
            panel.flags = 1;
            panel.picture = 0;
            func_80098F48(panel.unk0C, 0xFF, sizeof(panel.unk0C));
            if (state->unk04 >= 6 && ((state->flags >> state->lastCursor) & 1)) {
                SET_PANEL(panel, state, side, state->lastCursor);
                func_8006409C(&panel, (state->unk04 - 5) * 4, 16, 88);
            }
            if (state->unk04 < 5 && ((state->flags >> state->cursor) & 1)) {
                SET_PANEL(panel, state, side, state->cursor);
                if (state->unk02 >= 14) {
                    otherX = (5 - state->unk04) * 4;
                } else {
                    otherX = (state->unk02 - 7) * 20 / 7;
                }
                func_8006409C(&panel, otherX, 16, 88);
            }
        }
    }
}

/* One frame of a player's choice of a character. */
void func_80061140(s32 side)
{
    SelectState *state = &D_800E06FC[side];
    s8 list[0x10];
    s32 pressed;
    s32 held;
    s32 result;
    s32 choice;
    s8 cursor;
    s8 count;
    s8 i;

    if (!(g_flags & (0x400 << side))) {
        if (state->unk02 != 0) {
            state->unk02--;
            func_80060A7C(side);
        }
        func_80058DD8(side, 1);
        return;
    }
    if (state->unk02 == 0) {
        s32 flags = state->flags;

        state->cursor = 0;
        while (!((flags >> state->cursor) & 1)) {
            if (++state->cursor == state->count) {
                state->cursor = 0;
            }
        }
        state->unk02 = 1;
        state->unk04 = 0;
        state->lastCursor = state->cursor;
    } else if (state->unk02 < 24) {
        state->unk02++;
    }
    pressed = D_800DDD00[side];
    held = D_800DDD08[side];
    if (state->unk04 == 0) {
        if (state->unk02 < 24) {
            pressed = 0;
        } else {
            pressed &= ~held;
        }
        if (state->unk02 >= 24 && (g_flags & (4 << side))) {
            result = func_800ABE70(side, state->current, D_800E06FC[1 - side].current, D_800DE9AC);
            if (result == 0) {
                if (state->unk02 >= 24) {
                    pressed |= 0x10;
                }
            } else if (result < 0) {
                pressed |= 0x20;
            } else {
                state->cursor = result;
                pressed |= 0x40;
            }
        }
        if (pressed & 0x50) {
            func_8005CBDC(D_800DE8E4, 2);
            if (pressed & 0x10) {
                count = 0;
                i = state->count - 1;
                do {
                    if ((state->flags >> i) & 1) {
                        list[count++] = i;
                    }
                } while (i--);
                choice = list[func_8005BAE0() % (u32)count];
                if (g_flags & 0x8000000) {
                    s8 *theirs = D_800E06FC[1 - side].characters;
                    s8 taken = state->characters[choice];

                    if (taken == theirs[D_800E06FC[1 - side].current]) {
                        do {
                            choice = list[func_8005BAE0() % (u32)count];
                        } while (state->characters[choice] == taken);
                    }
                }
                state->unk05 = 1;
            } else {
                cursor = state->cursor;
                if ((state->flags >> cursor) & 1) {
                    choice = cursor;
                    state->unk05 = 0;
                } else {
                    choice = -1;
                }
            }
            if (choice != -1) {
                state->current = choice;
                func_800572F0(side, state->characters[choice]);
                func_80058DD8(side, 0);
                g_flags &= ~(0x400 << side);
            }
        } else if (pressed & 0x80) {
            if (state->characters[state->cursor] < 14) {
                while (!func_8009CDA0()) {
                }
                func_8005CBDC(D_800DE8BC, 3);
                func_8008E254(side, state->characters[state->cursor]);
            }
        } else if ((g_flags & 0x40000) && (pressed & 0x20)) {
            func_8005CBDC(D_800DE8E4, 2);
            D_800E06FC[0].unk02 = 0;
            g_flags |= 0x200;
        }
        if (pressed & 0x5000) {
            state->lastCursor = state->cursor;
            if (pressed & 0x1000) {
                if (--state->cursor < 0) {
                    state->cursor = 0;
                }
            } else if (++state->cursor >= state->count) {
                state->cursor = state->count - 1;
            }
            if (state->lastCursor != state->cursor) {
                state->unk04 = 10;
                func_8005CBDC(D_800DE950, side + 3);
            }
        }
    } else {
        state->unk04--;
    }
    func_80060A7C(side);
}

/* What the button that was just drawn does. */
#define DRAW_ACTION(text)                                                     \
    func_80037384(POSITION(x + PICTURE_WIDTH(picture) + 4, y + 2), (s32)text, 8, (s32)D_8011BF38)

/* The button that a sheet of D_8011BF38 shows, and what it does. */
#define DRAW_BUTTON(sheet, text)                                              \
    do {                                                                      \
        func_8004045C(sheet, 0, &picture);                                    \
        func_800374C0(POSITION(x, y), 0, (s32)picture, 0);                    \
        DRAW_ACTION(text);                                                    \
    } while (0)

/* One frame of the choice of characters. Returns 1 once both fighters are there. */
s8 func_800616A0(s8 open)
{
    Picture *picture;
    SelectState *shown = NULL;
    s32 i;
    s32 n;
    s32 x;
    s32 y;

    for (i = 0; i < 2; i++) {
        if (D_800E06FC[i].unk02 != 0) {
            if (shown == NULL || shown->unk02 < D_800E06FC[i].unk02) {
                shown = &D_800E06FC[i];
            }
        } else if (D_800E06FC[i].values == NULL) {
            D_800E06FC[i].values = D_800E06FC[i].valueStore;
            for (n = 0; n < D_800E06FC[i].count; n++) {
                D_800E06FC[i].values[n] = (s32)D_800DE8EC[D_800E06FC[i].characters[n]].name;
            }
        }
    }
    if (!open && shown == NULL) {
        return 0;
    }
    if (D_800DE790.speed == 0) {
        func_8005E9FC(&D_800DE790, 7, 0x30003, 0xFF007F);
    }
    /* Below, x is first how far the slide has got and then a position, and y is a shade before it
     * is a height: needed to match. */
    if (shown != NULL &&
        (!(g_flags & 0x40000) || !(g_flags & (4 << (shown - D_800E06FC)))) &&
        shown->unk02 >= 18) {
        func_8004045C(&D_800E06BC[3], 0, &picture);
        if (shown->unk02 >= 24) {
            x = (320 - PICTURE_WIDTH(picture)) >> 1;
            y = func_8005EA70(&D_800DE790);
        } else {
            x = shown->unk02 - 17;
            y = x * 127 / 7;
            x = -PICTURE_WIDTH(picture) +
                (((320 - PICTURE_WIDTH(picture)) >> 1) + PICTURE_WIDTH(picture)) * x / 7;
        }
        D_800DE994 = GREY(y);
        func_800374C0(POSITION(x, 70), 0, (s32)picture, 2);
        D_800DE994 = 0;
        if (shown->unk02 >= 24) {
            x = 84;
        } else {
            x = shown->unk02 - 17;
            x = x * 184 / 7 - 100;
        }
        func_8004045C(&D_8011BF38[3], 0, &picture);
        func_800374C0(POSITION(x, 156), 0, (s32)picture, 0);
        y = 156;
        DRAW_ACTION("Select Character");
        y += PICTURE_HEIGHT(picture) + 4;
        DRAW_BUTTON(&D_8011BF38[5], "Random Character");
        y += PICTURE_HEIGHT(picture) + 4;
        DRAW_BUTTON(&D_8011BF38[6], "Character Info");
        if (g_flags & 0x40000) {
            y += PICTURE_HEIGHT(picture) + 4;
            DRAW_BUTTON(&D_8011BF38[4], D_800DDD7C);
        }
    }
    for (i = 0; i < 2; i++) {
        func_80061140(i);
    }
    if (!(g_flags & 0xC00)) {
        for (i = 0; i < 2; i++) {
            Object *object = func_800572CC(i);

            if (object != NULL) {
                s32 state = ((WarriorData *)object->data)->unk3F8;

                if (state != 0 && state != 3 && state != 8) {
                    return 0;
                }
            }
        }
        return 1;
    }
    return 0;
}

void func_80061ED8(s32 step, s32 x, s32 y, s32 sprite)
{
    /* How far the pictures have come, then their grey. The original has one variable for both. */
    s32 t = (step << 12) / 15;
    s32 radius = 200 - ((t * 200) >> 12);
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;

    t = (t * 0x3F) >> 12;
    D_800DE994 = ((u8)t << 16) | ((u8)t << 8) | t | 0x80000000;
    left = (x - radius) & 0xFFFF;
    top = (y - radius) << 16;
    func_80098270(left | top, 0, sprite, 4);
    right = (x + radius) & 0xFFFF;
    func_80098270(right | top, 0, sprite, 4);
    bottom = (y + radius) << 16;
    func_80098270(right | bottom, 0, sprite, 4);
    func_80098270(left | bottom, 0, sprite, 4);
    func_80098270(left | (y << 16), 0, sprite, 4);
    func_80098270(right | (y << 16), 0, sprite, 4);
    func_80098270((x & 0xFFFF) | top, 0, sprite, 4);
    func_80098270((x & 0xFFFF) | bottom, 0, sprite, 4);
    D_800DE994 = 0;
}

/* Draws the two-part heading of a screen: the parts slide in one after the other. */
void func_80062078(s32 kind, s32 step, s32 offset)
{
    Picture *picture;
    s32 y;
    s32 first;
    s32 second;
    s32 x;

    if (step < 25) {
        y = 100;
    } else if (step < 32) {
        y = 100 - (step - 25) * (60 - offset) / 7;
    } else {
        y = offset + 40;
    }
    if (kind == 0) {
        first = !(g_flags & 2) << 2;
        second = 1;
    } else {
        second = 3;
        if (g_flags & 2) { first = 2; } else { first = 5; if (g_flags & 8) {
                first = D_800C9FA4.unk00 + 6;
            } }
    }
    func_8004045C(D_8011D64C, first, &picture);
    x = PICTURE_WIDTH(picture);
    func_8004045C(D_8011D64C, second, &picture);
    x += 8 + PICTURE_WIDTH(picture);
    x = 0xA0 - (x >> 1);
    func_8004045C(D_8011D64C, first, &picture);
    if (step < 15) {
        func_80061ED8(step, x, y, (s32)picture);
    } else {
        func_800374C0((u16)x | (y << 16), 0, (s32)picture, 2);
    }
    if (step >= 10) {
        x += 8 + PICTURE_WIDTH(picture);
        func_8004045C(D_8011D64C, second, &picture);
        if (step < 25) {
            func_80061ED8(step - 10, x, y, (s32)picture);
        } else {
            func_800374C0((u16)x | (y << 16), 0, (s32)picture, 2);
        }
    }
}

/* Shows what the winner has left: the pieces one after the other, then their part of all that the
 * player had, then a word for it. True when the player has seen it. */
s8 func_80062320(s32 side, SelectState *state)
{
    char text[24];
    s32 time = state->unk02;
    Picture *picture;
    s32 perRow;
    s32 gap;
    s32 total;
    s32 i;
    s32 character;
    s32 x; /* also a count of pictures and the brightness */
    s32 y; /* also the part in percent, the brightness and an index into ranks */

    func_80062078(side, time, 0);
    if (time >= 32) {
        if (time < 39) {
            x = (time - 32) * 180 / 7 - 20;
        } else {
            x = 160;
        }
        func_80037384(POSITION(x, 78), (s32)"Survivors", 9, (s32)D_8011BF38);
    }
    if (time >= 39) {
        perRow = 7;
        gap = 8;
        if (D_800DE7A8 >= 8) {
            x = 7;
            if (D_800DE7A8 >= 15) {
                x = 8;
                perRow = 8;
                gap = 7;
            }
        } else {
            x = D_800DE7A8;
        }
        picture = (Picture *)D_800E0600[4].id;
        x = 160 + ((x * PICTURE_WIDTH(picture) + (x - 1) * gap) >> 1) + gap;
        y = 98;
        total = 0;
        for (i = 0; i < D_800DE7A8; i++) {
            if (i == perRow) {
                x = D_800DE7A8 - i;
                x = 160 + ((x * PICTURE_WIDTH(picture) + (x - 1) * gap) >> 1) + gap;
                y += PICTURE_HEIGHT(picture) + 8;
            }
            character = D_800E07BC[i];
            if (time < i * 15 + 39) {
                break;
            }
            picture = (Picture *)D_800E0600[character + 4].id;
            x -= PICTURE_WIDTH(picture) + gap;
            if (time < (i + 1) * 15 + 39) {
                s32 since = time - 39;
                s32 left = (since - i * 15) * 320 / 15 - 320;

                x += left;
                func_80098270(POSITION(x, y), 0, (s32)picture, 0);
                break;
            }
            total += D_800E07CC[i];
            func_80098270(POSITION(x, y), 0, (s32)picture, 0);
        }
        if (time >= 54 && time < D_800DE7A8 * 15 + 54) {
            sprintf(text, "%04d/%04d", total, D_800DE7AC);
            if (time > D_800DE7A8 * 15 + 39) {
                s32 since = time - 39;

                x = 128 - ((since - D_800DE7A8 * 15) << 7) / 15;
                D_800DE994 = GREY(x);
            }
            func_80037384(XY(160, 192), (s32)text, 9, (s32)D_8011BF38);
            D_800DE994 = 0;
        }
        if (time >= D_800DE7A8 * 15 + 39) {
            if (time < D_800DE7A8 * 15 + 54) {
                s32 since = time - 39;

                x = (since - D_800DE7A8 * 15) * 320 / 15 - 160;
                sprintf(text, D_800DDD84);
                func_80037384(POSITION(x, 192), (s32)text, 9, (s32)D_8011BF38);
            } else if (time < D_800DE7A8 * 15 + 99) {
                y = (total * 100 + D_800DE7AC - 1) / D_800DE7AC;
                if (y <= 0) {
                    y = 1;
                } else if (y == 100 && D_800DE7B0 != y) {
                    y = 99;
                }
                if (time > D_800DE7A8 * 15 + 84) {
                    s32 since = time - 84;

                    x = 128 - ((since - D_800DE7A8 * 15) << 7) / 15;
                    D_800DE994 = GREY(x);
                } else {
                    y = y * (time - D_800DE7A8 * 15 - 54) / 30;
                }
                sprintf(text, D_800DDD8C, y);
                func_80037384(XY(160, 192), (s32)text, 9, (s32)D_8011BF38);
                D_800DE994 = 0;
            }
        }
        if (time > D_800DE7A8 * 15 + 84) {
            struct {
                s32 part; /* up to this one */
                char *name;
            } ranks[12] = {
                { 4, "PATHETIC" },
                { 9, "MEDIOCRE" },
                { 14, D_800DDD94 },
                { 19, "SKILLFUL" },
                { 24, "IMPRESSIVE" },
                { 29, "MASTERFUL" },
                { 39, D_800DDD9C },
                { 59, "GLORIOUS" },
                { 79, D_800DDDA4 },
                { 94, D_800DDDAC },
                { 99, "UNBELIEVABLE" },
                { 100, "FLAWLESS" },
            };

            x = 160;
            if (time < D_800DE7A8 * 15 + 99) {
                s32 since = time - 84;

                x = (since - D_800DE7A8 * 15) * 320 / 15 - 160;
            } else {
                y = func_8005EA70(&D_800DE7B4);
                D_800DE994 = GREY(y);
            }
            for (y = 0; y < sizeof(ranks) / sizeof(ranks[0]); y++) {
                if (ranks[y].part >= D_800DE7B0) {
                    break;
                }
            }
            sprintf(text, "%s VICTORY", ranks[y].name);
            func_80037384(POSITION(x, 192), (s32)text, 9, (s32)D_8011BF38);
            D_800DE994 = 0;
        }
    }
    state->unk02 += state->unk04;
    if (state->unk02 >= D_800DE7A8 * 15 + 99) {
        func_8003814C(120);
        state->unk02 = D_800DE7A8 * 15 + 99;
        if ((NEWLY_HELD(0) & PAD_CROSS) || (NEWLY_HELD(1) & PAD_CROSS)) {
            state->unk02 = 0;
            return 1;
        }
    } else if ((D_800DDD00[0] & PAD_CROSS) || (D_800DDD00[1] & PAD_CROSS)) {
        if (state->unk04 < 4) {
            state->unk04++;
        }
    }
    return 0;
}

/* Whether nobody is left to choose. */
#define NONE_LEFT(player) (D_800E06FC[player].flags == 0)
#define IS_OUT(player, entry) (((D_800E06FC[player].flags >> (entry)) ^ 1) & 1)

/* The same as func_8006085C. */
static __inline__ void GetLastChoice(s32 *side, s32 *entry)
{
    *side = D_800DE7A0;
    *entry = D_800DE7A4;
}

/* What follows a fight, one frame at a time: the next choice of characters or the final result.
 * True when all is over. */
s8 func_80062C0C(void)
{
    s32 side;
    s32 entry;
    SelectState *state;
    WarriorData *data;

    if (g_flags & 2) {
        return func_80079F08(D_800DE7A0);
    }
    if (g_flags & 0x40000) {
        Object *object;

        for (side = 0; side < 2; side++) {
            if (!NONE_LEFT(side)) {
                break;
            }
        }
        if (side == 2) {
            D_800DE9AC = func_8003C768();
            g_flags = (g_flags | 0x10000000) & ~0xE00;
            return 0;
        }
        GetLastChoice(&side, &entry);
        if (side == -1 || IS_OUT(side, entry)) {
            D_800DE9AC = func_8003C768();
            g_flags = (g_flags | 0x10000000) & ~0xE00;
            return 0;
        }
        object = func_800572CC(side);
        if (D_800E06FC[0].unk02 == 0) {
            object->flags |= 0x9000;
            D_800E06FC[0].unk02 = 30;
            func_80054B58(object);
            func_8009A58C();
        }
        D_800E06FC[0].unk02--;
        entry = (D_800E06FC[0].unk02 << 12) / 30;
        func_800545F8(0x1000 - entry);
        func_80038EB0(entry, entry);
        if (D_800E06FC[0].unk02 == 0) {
            D_800DE9BC = 3;
            D_800DE9BE = 0xE66;
            D_800DE9AC = func_8003C768();
            object->flags |= 0x100;
            func_80038560();
            g_flags = (g_flags | 0x10040) & ~0xE00;
        }
        return 0;
    }
    if (func_80038850()) {
        for (side = 0; side < 2; side++) {
            if (NONE_LEFT(side)) {
                break;
            }
        }
        if (side == 2) {
            D_800DE9AC = func_800387F8();
            g_flags = (g_flags | 0x10000000) & ~0x200;
            return 0;
        }
    }
    state = NULL;
    for (side = 0; side < 2; side++) {
        if (!NONE_LEFT(side)) {
            state = &D_800E06FC[side];
            break;
        }
    }
    if (state != NULL) {
        if (state->unk02 == 0) {
            s32 lastSide;
            s32 lastEntry;
            Object *object;
            s8 *character;
            s32 left;
            s32 cost;
            s32 i;

            object = func_800572CC(side);
            /* BUG: data is not set without an object, but is read below. */
            if (object != NULL) {
                data = object->data;
            }
            GetLastChoice(&lastSide, &lastEntry);
            if (lastSide != -1 && IS_OUT(lastSide, lastEntry)) {
                lastSide = -1;
            }
            D_800DE7AC = 0;
            D_800DE7A8 = 0;
            left = 0;
            for (i = 0, character = state->characters; i < state->count; i++, character++) {
                cost = D_800DE8EC[*character].unk3E;
                D_800DE7AC += cost;
                if (!IS_OUT(side, i) &&
                    (i != D_800E06FC[side].current || data->health > 0)) {
                    if (side == lastSide && i == lastEntry) {
                        cost = (cost * data->health + data->maxHealth - 1) / data->maxHealth;
                    }
                    D_800E07BC[D_800DE7A8] = *character;
                    left += cost;
                    D_800E07CC[D_800DE7A8] = cost;
                    D_800DE7A8++;
                }
            }
            if (left == D_800DE7AC) {
                D_800DE7B0 = 100;
            } else {
                D_800DE7B0 = left * 100 / D_800DE7AC;
                if (D_800DE7B0 <= 0) {
                    D_800DE7B0 = 1;
                } else if (D_800DE7B0 >= 100) {
                    D_800DE7B0 = 99;
                }
            }
            state->unk04 = 1;
            func_8005E9FC(&D_800DE7B4, 7, 0x30003, 0xFF007F);
        }
        if (func_80062320(side, state)) {
            g_flags2 |= 0x100000;
            return 1;
        }
        return 0;
    }
    func_80037384(XY(160, 120), (s32)"Tie Match", 1, (s32)D_8011BF38);
    state = D_800E06FC;
    if (++state->unk02 >= 90) {
        func_8003814C(120);
        state->unk02 = 90;
        if ((NEWLY_HELD(0) & PAD_CROSS) || (NEWLY_HELD(1) & PAD_CROSS)) {
            state->unk02 = 0;
            g_flags2 |= 0x100000;
            return 1;
        }
    }
    return 0;
}

/* Nothing uses this text. It must have been in code that the compiler left out. */
const char D_80018CA4[] = "Hold X to jump";

void func_800632F4(s32 player, s8 *list, s32 *values)
{
    SelectState *state = &D_800E06FC[player];
    s32 first;
    s32 left;
    s32 n;

    state->unk07 = 0;
    state->current = 0;
    D_800DE7A0 = -1;
    state->unk02 = 0;
    state->values = NULL;
    if (list == SELECT_ALL) {
        state->flags = (1 << state->count) - 1;
        return;
    }
    n = 0;
    state->count = 0;
    state->flags = 0;
    if ((s32)list == 0) {
        left = 7;
        first = 0;
    } else if ((s32)list == 1) {
        left = 7;
        first = 7;
    } else if ((s32)list == 2) {
        left = 14;
        first = 0;
    } else {
        state->values = state->valueStore;
        first = *list;
        left = 16;
        while (first != -1 && left-- != 0) {
            state->flags |= 1 << n;
            state->characters[n] = first;
            state->values[n] = *values;
            list++;
            state->count++;
            first = *list;
            n++;
            values++;
        }
        return;
    }
    while (left-- != 0) {
        u16 flags = state->flags;
        state->flags = flags | (1 << n);
        state->characters[n++] = first++;
        state->count++;
    }
    if (g_flags2 & 0x2000) {
        if ((s32)list != 1) {
            state->flags |= 1 << n;
            state->characters[n] = 14;
            n++;
            state->count++;
        }
    }
    if (g_flags2 & 0x4000) {
        if ((s32)list != 0) {
            state->flags |= 1 << n;
            state->characters[n] = 15;
            state->count++;
        }
    }
}
