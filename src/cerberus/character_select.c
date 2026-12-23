#include "common.h"
#include "scratch.h"
#include "frontend_imports.h"
#include "ui_common.h"
#include "u_8005E2E4.h"
#include "character_select.h"
#include "message_screens.h"
#include "settings.h"
#include "lighting.h"
#include "u_800539F8.h"
#include "u_800634F0.h"
#include "draw_2d.h"
#include "pad.h"
#include "scene_load.h"
#include "u_800386AC.h"
#include "music_and_relocate.h"
#include "computer_fighter.h"
#include "u_8005CCB0.h"
#include "game_turn.h"

FILE_STATIC PingPong g_headingPulse;
s8 g_lastChoiceSide;
s8 g_lastChoiceEntry;
FILE_STATIC s8 g_survivorCount;  /* how many characters the winner has left */
FILE_STATIC s16 g_winnerTotalCost; /* the cost of all that the winner had */
FILE_STATIC s16 g_survivorPercent; /* the part of it that is left, in percent */
FILE_STATIC PingPong g_rankPulse;

void RememberLastChoice(s32 index)
{
    g_lastChoiceSide = index;
    g_lastChoiceEntry = g_selectStates[index].current;
}

void GetRememberedChoice(s32 *a, s32 *b)
{
    *a = g_lastChoiceSide;
    *b = g_lastChoiceEntry;
}

s32 GetCurrentChoice(s32 index)
{
    return g_selectStates[index].current;
}

/* Whether a character is one of five (2, 6, 11, 12 and 14); what they have in common is unknown. */
#define IS_SPECIAL(c) ((c) == 2 || (c) == 6 || (c) == 11 || (c) == 12 || (c) == 14)

static __inline__ s32 PickCharacter(SelectState *state)
{
    state->current = NextRandom() % (u32)state->count;
    return state->characters[state->current];
}

/* Picks two characters at random, not the same one twice and not two of the special ones. */
void PickRandomFighters(void)
{
    s32 first;
    s32 second;
    SelectState *other;

    first = PickCharacter(&g_selectStates[0]);
    RequestCharacter(0, first);
    StepFighterLoad(0, 0);
    other = &g_selectStates[1];
    do {
        second = PickCharacter(other);
    } while (second == first || (IS_SPECIAL(first) && IS_SPECIAL(second)));
    RequestCharacter(1, second);
    StepFighterLoad(1, 0);
}

/* Name guessed. */
s32 GetSideName(s32 index)
{
    return g_sideNames[index];
}

/* Name guessed. */
void GetOpponentNames(s32 index, s32 *out)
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
            GetUnitFightHealth(player, entry, (FightHealth *)&(panel).health);    \
        } else {                                                              \
            (panel).health = (panel).maxHealth = g_characters[(panel).portrait].maxHealth; \
            (panel).energy = (panel).maxEnergy = g_characters[(panel).portrait].maxEnergy; \
        }                                                                     \
        (panel).name = (state)->values[entry];                               \
    }

/* Draws the characters that a player can choose from, down one edge of the screen. */
void DrawCharacterList(s32 side)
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
        state = &g_selectStates[side];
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
        GetSheetImage(&g_selectSheets[side], 0, &frame);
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
            DrawImage((x & 0xFFFF) | (y << 16), 0, (s32)frame, 0);
            if (row >= 0 && row < state->count) {
                GetSheetImage(&g_portraitSheets[state->characters[row] + 4], 0, &picture);
                DrawImage(((x + 16) & 0xFFFF) | ((y + 8) << 16), 0, (s32)picture,
                              side == 0 ? 8 : 0);
                if (!((state->flags >> row) & 1)) {
                    GetSheetImage(&g_portraitSheets[1], 0, &picture);
                    DrawImage(((x + 13) & 0xFFFF) | ((y + 4) << 16), 0, (s32)picture, 0);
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
        GetSheetImage(&g_selectSheets[4], side, &picture);
        DrawImage((otherX & 0xFFFF) | (56 << 16), 0, (s32)picture, 0);
        GetSheetImage(&g_selectSheets[5], side, &picture);
        DrawImage((otherX & 0xFFFF) | (120 << 16), 0, (s32)picture, 0);
        GetSheetImage(&g_selectSheets[6], 0, &picture);
        DrawImage(currentX & 0xFFFF, XY(52, 56), (s32)picture, 0);
        DrawImage((currentX & 0xFFFF) | (184 << 16), XY(52, 56), (s32)picture, 0);
        if (state->unk02 >= 8) {
            SelectPanel panel;

            panel.side = side;
            panel.flags = 1;
            panel.picture = 0;
            FillData(panel.shotCosts, 0xFF, sizeof(panel.shotCosts));
            if (state->unk04 >= 6 && ((state->flags >> state->lastCursor) & 1)) {
                SET_PANEL(panel, state, side, state->lastCursor);
                DrawSelectPanel(&panel, (state->unk04 - 5) * 4, 16, 88);
            }
            if (state->unk04 < 5 && ((state->flags >> state->cursor) & 1)) {
                SET_PANEL(panel, state, side, state->cursor);
                if (state->unk02 >= 14) {
                    otherX = (5 - state->unk04) * 4;
                } else {
                    otherX = (state->unk02 - 7) * 20 / 7;
                }
                DrawSelectPanel(&panel, otherX, 16, 88);
            }
        }
    }
}

/* One frame of a player's choice of a character. */
void UpdateCharacterChoice(s32 side)
{
    SelectState *state = &g_selectStates[side];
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
            DrawCharacterList(side);
        }
        StepFighterLoad(side, 1);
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
    pressed = g_playerButtons[side];
    held = g_lastPlayerButtons[side];
    if (state->unk04 == 0) {
        if (state->unk02 < 24) {
            pressed = 0;
        } else {
            pressed &= ~held;
        }
        if (state->unk02 >= 24 && (g_flags & (4 << side))) {
            result =
                ChooseComputerFighter(side, state->current, g_selectStates[1 - side].current, g_levelId);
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
            QueueBankSfx(g_menuSounds, 2);
            if (pressed & 0x10) {
                count = 0;
                i = state->count - 1;
                do {
                    if ((state->flags >> i) & 1) {
                        list[count++] = i;
                    }
                } while (i--);
                choice = list[NextRandom() % (u32)count];
                if (g_flags & 0x8000000) {
                    s8 *theirs = g_selectStates[1 - side].characters;
                    s8 taken = state->characters[choice];

                    if (taken == theirs[g_selectStates[1 - side].current]) {
                        do {
                            choice = list[NextRandom() % (u32)count];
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
                RequestCharacter(side, state->characters[choice]);
                StepFighterLoad(side, 0);
                g_flags &= ~(0x400 << side);
            }
        } else if (pressed & 0x80) {
            if (state->characters[state->cursor] < 14) {
                while (!IsReadDone()) {
                }
                QueueBankSfx(g_titleSounds, 3);
                StartPictureChoice(side, state->characters[state->cursor]);
            }
        } else if ((g_flags & 0x40000) && (pressed & 0x20)) {
            QueueBankSfx(g_menuSounds, 2);
            g_selectStates[0].unk02 = 0;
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
                QueueBankSfx(g_selectSounds, side + 3);
            }
        }
    } else {
        state->unk04--;
    }
    DrawCharacterList(side);
}

/* What the button that was just drawn does. */
#define DRAW_ACTION(text)                                                                          \
    DrawShadowedText(POSITION(x + PICTURE_WIDTH(picture) + 4, y + 2), (s32)text, 8,                \
                     (s32)g_fontSheets)

/* The button that a sheet of g_fontSheets shows, and what it does. */
#define DRAW_BUTTON(sheet, text)                                              \
    do {                                                                      \
        GetSheetImage(sheet, 0, &picture);                                    \
        DrawShadowedImage(POSITION(x, y), 0, (s32)picture, 0);                    \
        DRAW_ACTION(text);                                                    \
    } while (0)

/* One frame of the choice of characters. Returns 1 once both fighters are there. */
s8 UpdateCharacterSelect(s8 open)
{
    Picture *picture;
    SelectState *shown = NULL;
    s32 i;
    s32 n;
    s32 x;
    s32 y;

    for (i = 0; i < 2; i++) {
        if (g_selectStates[i].unk02 != 0) {
            if (shown == NULL || shown->unk02 < g_selectStates[i].unk02) {
                shown = &g_selectStates[i];
            }
        } else if (g_selectStates[i].values == NULL) {
            g_selectStates[i].values = g_selectStates[i].valueStore;
            for (n = 0; n < g_selectStates[i].count; n++) {
                g_selectStates[i].values[n] = (s32)g_characters[g_selectStates[i].characters[n]].name;
            }
        }
    }
    if (!open && shown == NULL) {
        return 0;
    }
    if (g_headingPulse.speed == 0) {
        InitPingPong(&g_headingPulse, 7, 0x30003, 0xFF007F);
    }
    /* Below, x is first how far the slide has got and then a position, and y is a shade before it
     * is a height: needed to match. */
    if (shown != NULL &&
        (!(g_flags & 0x40000) || !(g_flags & (4 << (shown - g_selectStates)))) &&
        shown->unk02 >= 18) {
        GetSheetImage(&g_selectSheets[3], 0, &picture);
        if (shown->unk02 >= 24) {
            x = (320 - PICTURE_WIDTH(picture)) >> 1;
            y = StepPingPong(&g_headingPulse);
        } else {
            x = shown->unk02 - 17;
            y = x * 127 / 7;
            x = -PICTURE_WIDTH(picture) +
                (((320 - PICTURE_WIDTH(picture)) >> 1) + PICTURE_WIDTH(picture)) * x / 7;
        }
        g_drawColor = GREY(y);
        DrawShadowedImage(POSITION(x, 70), 0, (s32)picture, 2);
        g_drawColor = 0;
        if (shown->unk02 >= 24) {
            x = 84;
        } else {
            x = shown->unk02 - 17;
            x = x * 184 / 7 - 100;
        }
        GetSheetImage(&g_fontSheets[3], 0, &picture);
        DrawShadowedImage(POSITION(x, 156), 0, (s32)picture, 0);
        y = 156;
        DRAW_ACTION("Select Character");
        y += PICTURE_HEIGHT(picture) + 4;
        DRAW_BUTTON(&g_fontSheets[5], "Random Character");
        y += PICTURE_HEIGHT(picture) + 4;
        DRAW_BUTTON(&g_fontSheets[6], "Character Info");
        if (g_flags & 0x40000) {
            y += PICTURE_HEIGHT(picture) + 4;
            DRAW_BUTTON(&g_fontSheets[4], g_retreatText);
        }
    }
    for (i = 0; i < 2; i++) {
        UpdateCharacterChoice(i);
    }
    if (!(g_flags & 0xC00)) {
        for (i = 0; i < 2; i++) {
            Object *object = GetSideObject(i);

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

void DrawConvergingImage(s32 step, s32 x, s32 y, s32 sprite)
{
    /* How far the pictures have come, then their grey. The original has one variable for both. */
    s32 t = (step << 12) / 15;
    s32 radius = 200 - ((t * 200) >> 12);
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;

    t = (t * 0x3F) >> 12;
    g_drawColor = ((u8)t << 16) | ((u8)t << 8) | t | 0x80000000;
    left = (x - radius) & 0xFFFF;
    top = (y - radius) << 16;
    DrawImage(left | top, 0, sprite, 4);
    right = (x + radius) & 0xFFFF;
    DrawImage(right | top, 0, sprite, 4);
    bottom = (y + radius) << 16;
    DrawImage(right | bottom, 0, sprite, 4);
    DrawImage(left | bottom, 0, sprite, 4);
    DrawImage(left | (y << 16), 0, sprite, 4);
    DrawImage(right | (y << 16), 0, sprite, 4);
    DrawImage((x & 0xFFFF) | top, 0, sprite, 4);
    DrawImage((x & 0xFFFF) | bottom, 0, sprite, 4);
    g_drawColor = 0;
}

/* Draws the two-part heading of a screen: the parts slide in one after the other. */
void DrawScreenHeading(s32 kind, s32 step, s32 offset)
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
                first = g_settings.unk00 + 6;
            } }
    }
    GetSheetImage(g_headingSheets, first, &picture);
    x = PICTURE_WIDTH(picture);
    GetSheetImage(g_headingSheets, second, &picture);
    x += 8 + PICTURE_WIDTH(picture);
    x = 0xA0 - (x >> 1);
    GetSheetImage(g_headingSheets, first, &picture);
    if (step < 15) {
        DrawConvergingImage(step, x, y, (s32)picture);
    } else {
        DrawShadowedImage((u16)x | (y << 16), 0, (s32)picture, 2);
    }
    if (step >= 10) {
        x += 8 + PICTURE_WIDTH(picture);
        GetSheetImage(g_headingSheets, second, &picture);
        if (step < 25) {
            DrawConvergingImage(step - 10, x, y, (s32)picture);
        } else {
            DrawShadowedImage((u16)x | (y << 16), 0, (s32)picture, 2);
        }
    }
}

/* Shows what the winner has left: the pieces one after the other, then their part of all that the
 * player had, then a word for it. True when the player has seen it. */
s8 UpdateSurvivorsScreen(s32 side, SelectState *state)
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

    DrawScreenHeading(side, time, 0);
    if (time >= 32) {
        if (time < 39) {
            x = (time - 32) * 180 / 7 - 20;
        } else {
            x = 160;
        }
        DrawShadowedText(POSITION(x, 78), (s32)"Survivors", 9, (s32)g_fontSheets);
    }
    if (time >= 39) {
        perRow = 7;
        gap = 8;
        if (g_survivorCount >= 8) {
            x = 7;
            if (g_survivorCount >= 15) {
                x = 8;
                perRow = 8;
                gap = 7;
            }
        } else {
            x = g_survivorCount;
        }
        picture = (Picture *)g_portraitSheets[4].id;
        x = 160 + ((x * PICTURE_WIDTH(picture) + (x - 1) * gap) >> 1) + gap;
        y = 98;
        total = 0;
        for (i = 0; i < g_survivorCount; i++) {
            if (i == perRow) {
                x = g_survivorCount - i;
                x = 160 + ((x * PICTURE_WIDTH(picture) + (x - 1) * gap) >> 1) + gap;
                y += PICTURE_HEIGHT(picture) + 8;
            }
            character = g_survivorCharacters[i];
            if (time < i * 15 + 39) {
                break;
            }
            picture = (Picture *)g_portraitSheets[character + 4].id;
            x -= PICTURE_WIDTH(picture) + gap;
            if (time < (i + 1) * 15 + 39) {
                s32 since = time - 39;
                s32 left = (since - i * 15) * 320 / 15 - 320;

                x += left;
                DrawImage(POSITION(x, y), 0, (s32)picture, 0);
                break;
            }
            total += g_survivorCosts[i];
            DrawImage(POSITION(x, y), 0, (s32)picture, 0);
        }
        if (time >= 54 && time < g_survivorCount * 15 + 54) {
            sprintf(text, "%04d/%04d", total, g_winnerTotalCost);
            if (time > g_survivorCount * 15 + 39) {
                s32 since = time - 39;

                x = 128 - ((since - g_survivorCount * 15) << 7) / 15;
                g_drawColor = GREY(x);
            }
            DrawShadowedText(XY(160, 192), (s32)text, 9, (s32)g_fontSheets);
            g_drawColor = 0;
        }
        if (time >= g_survivorCount * 15 + 39) {
            if (time < g_survivorCount * 15 + 54) {
                s32 since = time - 39;

                x = (since - g_survivorCount * 15) * 320 / 15 - 160;
                sprintf(text, g_zeroPercentText);
                DrawShadowedText(POSITION(x, 192), (s32)text, 9, (s32)g_fontSheets);
            } else if (time < g_survivorCount * 15 + 99) {
                y = (total * 100 + g_winnerTotalCost - 1) / g_winnerTotalCost;
                if (y <= 0) {
                    y = 1;
                } else if (y == 100 && g_survivorPercent != y) {
                    y = 99;
                }
                if (time > g_survivorCount * 15 + 84) {
                    s32 since = time - 84;

                    x = 128 - ((since - g_survivorCount * 15) << 7) / 15;
                    g_drawColor = GREY(x);
                } else {
                    y = y * (time - g_survivorCount * 15 - 54) / 30;
                }
                sprintf(text, g_percentFormat, y);
                DrawShadowedText(XY(160, 192), (s32)text, 9, (s32)g_fontSheets);
                g_drawColor = 0;
            }
        }
        if (time > g_survivorCount * 15 + 84) {
            struct {
                s32 part; /* up to this one */
                char *name;
            } ranks[12] = {
                { 4, "PATHETIC" },
                { 9, "MEDIOCRE" },
                { 14, g_modestText },
                { 19, "SKILLFUL" },
                { 24, "IMPRESSIVE" },
                { 29, "MASTERFUL" },
                { 39, g_grandText },
                { 59, "GLORIOUS" },
                { 79, D_800DDDA4 },
                { 94, D_800DDDAC },
                { 99, "UNBELIEVABLE" },
                { 100, "FLAWLESS" },
            };

            x = 160;
            if (time < g_survivorCount * 15 + 99) {
                s32 since = time - 84;

                x = (since - g_survivorCount * 15) * 320 / 15 - 160;
            } else {
                y = StepPingPong(&g_rankPulse);
                g_drawColor = GREY(y);
            }
            for (y = 0; y < sizeof(ranks) / sizeof(ranks[0]); y++) {
                if (ranks[y].part >= g_survivorPercent) {
                    break;
                }
            }
            sprintf(text, "%s VICTORY", ranks[y].name);
            DrawShadowedText(POSITION(x, 192), (s32)text, 9, (s32)g_fontSheets);
            g_drawColor = 0;
        }
    }
    state->unk02 += state->unk04;
    if (state->unk02 >= g_survivorCount * 15 + 99) {
        DrawContinuePrompt(120);
        state->unk02 = g_survivorCount * 15 + 99;
        if ((NEWLY_HELD(0) & PAD_CROSS) || (NEWLY_HELD(1) & PAD_CROSS)) {
            state->unk02 = 0;
            return 1;
        }
    } else if ((g_playerButtons[0] & PAD_CROSS) || (g_playerButtons[1] & PAD_CROSS)) {
        if (state->unk04 < 4) {
            state->unk04++;
        }
    }
    return 0;
}

/* Whether nobody is left to choose. */
#define NONE_LEFT(player) (g_selectStates[player].flags == 0)
#define IS_OUT(player, entry) (((g_selectStates[player].flags >> (entry)) ^ 1) & 1)

/* The same as GetRememberedChoice. */
static __inline__ void GetLastChoice(s32 *side, s32 *entry)
{
    *side = g_lastChoiceSide;
    *entry = g_lastChoiceEntry;
}

/* What follows a fight, one frame at a time: the next choice of characters or the final result.
 * True when all is over. */
s8 UpdateFightAftermath(void)
{
    s32 side;
    s32 entry;
    SelectState *state;
    WarriorData *data;

    if (g_flags & 2) {
        return ShowMatchResults(g_lastChoiceSide);
    }
    if (g_flags & 0x40000) {
        Object *object;

        for (side = 0; side < 2; side++) {
            if (!NONE_LEFT(side)) {
                break;
            }
        }
        if (side == 2) {
            g_levelId = GetScenarioId();
            g_flags = (g_flags | 0x10000000) & ~0xE00;
            return 0;
        }
        GetLastChoice(&side, &entry);
        if (side == -1 || IS_OUT(side, entry)) {
            g_levelId = GetScenarioId();
            g_flags = (g_flags | 0x10000000) & ~0xE00;
            return 0;
        }
        object = GetSideObject(side);
        if (g_selectStates[0].unk02 == 0) {
            object->flags |= 0x9000;
            g_selectStates[0].unk02 = 30;
            RemoveWarriorExtras(object);
            FadeOutMusic();
        }
        g_selectStates[0].unk02--;
        entry = (g_selectStates[0].unk02 << 12) / 30;
        SetDarkness(0x1000 - entry);
        ScaleLighting(entry, entry);
        if (g_selectStates[0].unk02 == 0) {
            g_fadeState = 3;
            g_fadeLevel = 0xE66;
            g_levelId = GetScenarioId();
            object->flags |= 0x100;
            ResetSceneLoad();
            g_flags = (g_flags | 0x10040) & ~0xE00;
        }
        return 0;
    }
    if (HasStageList()) {
        for (side = 0; side < 2; side++) {
            if (NONE_LEFT(side)) {
                break;
            }
        }
        if (side == 2) {
            g_levelId = TakeNextStage();
            g_flags = (g_flags | 0x10000000) & ~0x200;
            return 0;
        }
    }
    state = NULL;
    for (side = 0; side < 2; side++) {
        if (!NONE_LEFT(side)) {
            state = &g_selectStates[side];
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

            object = GetSideObject(side);
            /* BUG: data is not set without an object, but is read below. */
            if (object != NULL) {
                data = object->data;
            }
            GetLastChoice(&lastSide, &lastEntry);
            if (lastSide != -1 && IS_OUT(lastSide, lastEntry)) {
                lastSide = -1;
            }
            g_winnerTotalCost = 0;
            g_survivorCount = 0;
            left = 0;
            for (i = 0, character = state->characters; i < state->count; i++, character++) {
                cost = g_characters[*character].unk3E;
                g_winnerTotalCost += cost;
                if (!IS_OUT(side, i) &&
                    (i != g_selectStates[side].current || data->health > 0)) {
                    if (side == lastSide && i == lastEntry) {
                        cost = (cost * data->health + data->maxHealth - 1) / data->maxHealth;
                    }
                    g_survivorCharacters[g_survivorCount] = *character;
                    left += cost;
                    g_survivorCosts[g_survivorCount] = cost;
                    g_survivorCount++;
                }
            }
            if (left == g_winnerTotalCost) {
                g_survivorPercent = 100;
            } else {
                g_survivorPercent = left * 100 / g_winnerTotalCost;
                if (g_survivorPercent <= 0) {
                    g_survivorPercent = 1;
                } else if (g_survivorPercent >= 100) {
                    g_survivorPercent = 99;
                }
            }
            state->unk04 = 1;
            InitPingPong(&g_rankPulse, 7, 0x30003, 0xFF007F);
        }
        if (UpdateSurvivorsScreen(side, state)) {
            g_flags2 |= 0x100000;
            return 1;
        }
        return 0;
    }
    DrawShadowedText(XY(160, 120), (s32)"Tie Match", 1, (s32)g_fontSheets);
    state = g_selectStates;
    if (++state->unk02 >= 90) {
        DrawContinuePrompt(120);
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
const char g_unusedJumpText[] = "Hold X to jump";

void SetSelectableCharacters(s32 player, s8 *list, s32 *values)
{
    SelectState *state = &g_selectStates[player];
    s32 first;
    s32 left;
    s32 n;

    state->unk07 = 0;
    state->current = 0;
    g_lastChoiceSide = -1;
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
