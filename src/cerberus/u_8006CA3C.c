#include "common.h"
#include "settings.h"
#include "gte.h"
#include "u_8002F7F4.h"
#include "ui_common.h"
#include "u_8003A648.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_8006CA3C.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "message_box.h"
#include "u_80082498.h"
#include "u_8009D838.h"
#include "u_800A8698.h"

void DrawSummonPanel(s32 side, Team *team)
{
    SelectPanel panel;
    char text[40];
    Side *stats;

    panel.portrait = g_summonPick[side + 1];
    panel.side = side;
    stats = &D_800DE8EC[panel.portrait];
    panel.visible = panel.unk06 = stats->maxHealth;
    panel.unk0A = 0;
    panel.flags = 0;
    panel.picture = g_hudSheets[panel.portrait + 26].id;
    panel.value = (s32)stats->name;
    FillData((u8 *)panel.unk0C, 0xFF, sizeof(panel.unk0C));
    if (g_summonPick[0] < 20) {
        g_summonPick[0]++;
    }
    func_8006409C(&panel, g_summonPick[0], 70, 136);
    sprintf(text, "Player %d  -  Summon Warrior", side + 1);
    DrawShadowedText(XY(160, 20), (s32)text, 9, (s32)g_fontSheets);
    sprintf(text, "You have %d AUR", team->aur);
    DrawShadowedText(XY(160, 30), (s32)text, 9, (s32)g_fontSheets);
    if (!((team->characters >> panel.portrait) & 1)) {
        DrawShadowedText(XY(160, 80), (s32) "UNAVAILABLE", 9, (s32)g_fontSheets);
        g_drawColor = 0x80404040;
    }
    sprintf(text, "Cost: %d", D_800DE8EC[panel.portrait].unk3E);
    DrawShadowedText(XY(160, 186), (s32)text, 9, (s32)g_fontSheets);
    g_drawColor = 0;
    DrawSelectPrompt(16);
}

/* A place at a distance from where a view looks from, a little above the middle of it. */
#define PLACE_BEFORE_VIEW(position, view, distance)                              \
    do {                                                                         \
        s32 distance_;                                                           \
        s16 pitch_;                                                              \
                                                                                 \
        *(position) = (view).from;                                               \
        distance_ = (distance);                                                  \
        pitch_ = (view).unk00 - 0x20;                                            \
        (position)->x += FixedMul(                                               \
            FixedMul(Sine((view).heading) >> 2, distance_, 12),         \
            Sine(0x400 - pitch_) >> 2, 12);                             \
        (position)->y -= FixedMul(distance_, Sine(pitch_) >> 2, 12);    \
        (position)->z += FixedMul(                                               \
            FixedMul(Sine(0x400 - (view).heading) >> 2, distance_, 12), \
            Sine(0x400 - pitch_) >> 2, 12);                             \
    } while (0)

/* Fills in a Turn around an axis: the cosine of half the angle, and the axis times its sine. */
#define SET_AXIS_TURN(turn, axis, angle)                  \
    do {                                                  \
        s32 half_ = (angle) >> 1; /* and then its sine */ \
                                                          \
        (turn)->w = Sine(0x400 - half_);         \
        half_ = Sine(half_);                     \
        (turn)->x = (((axis)->x << 2) * half_) >> 14;     \
        (turn)->y = (((axis)->y << 2) * half_) >> 14;     \
        (turn)->z = (((axis)->z << 2) * half_) >> 14;     \
    } while (0)

/* The buttons of a side that picks the next piece to place, and the model of the character. */
void UpdateSummonPick(s32 side, Team *team)
{
    u32 allowed;
    s32 current;
    s32 before;
    s32 cost;
    s32 pressed;
    s32 i;
    Object *model;

    allowed = (team->characters & 0x7F) != 0 ? 0x7F : 0;
    if (team->characters & 0x3F80) {
        allowed |= 0x3F80;
    }
    current = g_summonPick[side + 1];
    if (!(allowed & (1 << current))) {
        do {
            current++;
        } while (!(allowed & (1 << current)));
        g_summonPick[side + 1] = current;
    }
    cost = D_800DE8EC[current].unk3E;
    before = current;
    D_8011BE5C.choices = 0;
    if (((team->characters >> current) & 1) && team->aur >= cost) {
        D_8011BE5C.choices = 1;
    }
    pressed = g_playerButtons[side] & ~g_lastPlayerButtons[side];
    if (pressed & 0x10) {
        QueueBankSfx(g_menuSounds, 1);
        current = -1;
        func_8003E0E8();
    } else if (pressed & 0x40) {
        if (!((team->characters >> before) & 1)) {
            QueueBankSfx(D_800DE9B0, 25);
        } else if (D_8011BE5C.choices & 1) {
            if (func_8007B420(side)) {
                QueueBankSfx(D_800DE9B0, 17);
                current = -1;
                D_8011BE5C.state = TURN_PLACE;
                ClearGroundCellMarks();
                func_80079224(&D_8011CFEC[D_800DE9C4++], D_8011C1C8.state.side);
                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = D_8011CFEC[0].x + D_800C5F64[i].x;
                    pos.y = D_8011CFEC[0].y + D_800C5F64[i].y;
                    if (func_8003D2F4(&pos)) {
                        D_8011CFEC[D_800DE9C4++] = pos;
                    }
                }
                MarkGroundCells();
            } else {
                func_80082498(0x8000000B);
            }
        } else {
            func_80082498(0x80000007);
        }
    } else if (pressed & 0xA000) {
        QueueBankSfx(g_menuSounds, 0);
        if (pressed & 0x8000) {
            do {
                current--;
                if (current < 0) {
                    current = 13;
                }
            } while (!(allowed & (1 << current)));
        } else {
            do {
                current++;
                if (current >= 14) {
                    current = 0;
                }
            } while (!(allowed & (1 << current)));
        }
    }
    if (before != current || g_summonModel[0] == NULL) {
        if (g_summonModel[0] != NULL) {
            g_summonModel[0]->nodeFlags |= NODE_DELETE;
            if (g_summonModel[0]->unkC8 != NULL) {
                g_summonModel[0]->unkC8->flags &= ~NODE_HIDDEN;
            }
            g_summonModel[0] = NULL;
        }
        if (current != -1) {
            g_summonPick[0] = 0;
            g_summonPick[side + 1] = current;
            g_summonModel[0] = model = func_8003DC44(current + 12);
            if (model != NULL) {
                if (model->unkC8 != NULL) {
                    model->unkC8->flags |= NODE_HIDDEN;
                }
                if (!((team->characters >> current) & 1)) {
                    g_summonModel[0]->flags |= 0x100000;
                    *(s32 *)&g_summonModel[0]->red = 0x404040;
                }
                g_summonModel[0]->flags |= 0x8100;
                g_summonModel[0]->heading = g_summonModel[0]->targetHeading = 0x800;
                PLACE_BEFORE_VIEW(&g_summonModel[0]->position, g_cameras[0].view,
                                  FixedMul(0x19000, D_800DE980[current].distance, 12));
                g_summonModel[0]->lastPosition = g_summonModel[0]->position;
                g_summonModel[0]->unk74 = g_summonModel[0]->unk76 =
                    g_summonModel[0]->unk78 = g_summonModel[0]->unk7A = D_800DE958->unk04 >> 5;
            }
        }
    }
    if (g_summonModel[0] != NULL) {
        Vec3 axis;
        Vec3 turned;
        RotMatrix rotation;
        Turn turn;
        RotMatrix saved;

        axis.x = g_summonModel[0]->position.x - g_cameras[0].view.from.x;
        axis.y = g_summonModel[0]->position.y - g_cameras[0].view.from.y;
        axis.z = g_summonModel[0]->position.z - g_cameras[0].view.from.z;
        /* Turns it a quarter around, with y to hold the old x. */
        axis.y = axis.x;
        axis.x = -axis.z;
        axis.z = axis.y;
        axis.y = 0;
        func_8009EB70(&rotation, -(g_summonModel[0]->heading + 0x800));
        ROTATE_VECTOR(&rotation, &axis, &turned, &saved);
        VEC_NORMALIZE(&turned);
        SET_AXIS_TURN(&turn, &turned, (g_cameras[0].view.unk00 - 0x155) & 0xFFF);
        func_8009EB70(&g_summonModel[0]->rotation, g_summonModel[0]->heading + 0x800);
        gte_SetRotMatrix(&g_summonModel[0]->rotation);
        func_8009E338((MATRIX *)&g_summonModel[0]->rotation, &turn);
        g_summonModel[0]->heading = (g_summonModel[0]->heading + 0x33) & 0xFFF;
    }
}

void DrawScenarioTip(void)
{
    s32 scene = func_8003C768();
    s32 tip;
    s32 y; /* the colour and the number of lines before */
    char *text;
    char *end;

    tip = scene - 125;
    if (g_settings.unk03 >= 4) {
        tip = scene - 113;
        y = 0x3C3C80;
    } else {
        y = 0x803C3C;
    }
    g_drawColor = (((((y >> 16) & 0xFF) * 4915 >> 12) & 0xFF) << 16) |
                 (((((y >> 8) & 0xFF) * 4915 >> 12) & 0xFF) << 8) | ((y & 0xFF) * 4915 >> 12) |
                 0x80000000;
    text = func_800825CC(tip);
    end = text;
    y = 1;
    while ((end = strchr(end, '\n')) != NULL) {
        end++;
        y++;
    }
    y = 120 - (y * 9 >> 1);
    while ((end = strchr(text, '\n')) != NULL) {
        if (text != end) {
            *end = '\0';
            DrawShadowedText(XY(160, y), (s32)text, 1, (s32)D_8011BF48);
            *end = '\n';
        }
        y += 9;
        text = end + 1;
    }
    DrawShadowedText(XY(160, y), (s32)text, 1, (s32)D_8011BF48);
    g_drawColor = 0;
}

#define ADD_HINT(hint, newIcon, isEnabled, newText)                           \
    {                                                                         \
        (hint)->icon = (newIcon);                                             \
        (hint)->enabled = (isEnabled);                                        \
        (hint)->text = (newText);                                             \
        (hint)++;                                                             \
    }

/* The same, but the text comes first: the match needs both. */
#define ADD_HINT_TEXT(hint, newIcon, isEnabled, newText)                      \
    {                                                                         \
        (hint)->icon = (newIcon);                                             \
        (hint)->text = (newText);                                             \
        (hint)->enabled = (isEnabled);                                        \
        (hint)++;                                                             \
    }

/* Draws a button in the row at the bottom. */
#define DRAW_BUTTON(x, icon, picture)                                         \
    {                                                                         \
        func_8004045C((u8 *)&g_fontSheets[icon], 0, &(picture));                \
        DrawShadowedImage(POSITION(x, 213), 0, (s32)(picture), 0);                \
    }

/* The match needs the loop that runs once. */
#define SHOW_CANCEL(shown, value)                                             \
    do {                                                                      \
        (shown) = (value);                                                    \
    } while (0)

/* Whether nothing is in the way of the texts over the map. */
#define IS_MAP_FREE()                                                         \
    (D_8011BE5C.state != TURN_PICK_NEW && !(g_flags & 0xC00000) && D_8011BE5C.unk03 != -4)

/* Draws what is over the map: whose turn it is, the ground under the cursor and what the buttons
 * do. */
void DrawMapHud(void)
{
    ButtonHint hints[5];
    char text[40];
    s32 side = D_8011C1C8.state.side;
    Team *team = &D_8011C1C8.teams[side];
    ButtonHint *hint;
    s8 canCancel;
    s32 confirm;
    s32 x;

    if (D_8011BE5C.phase < 0) {
        if (D_8011BE5C.state == TURN_MOVE && D_8011BE5C.phase == -5) {
            s32 names[2];
            TextSize size;

            func_80038EB0(0x800, 0x800);
            sprintf(text, "Scenario %d: %s", func_8003C768() - 199, FindText(func_8003C768()));
            DrawShadowedText(XY(160, 40), (s32)text, 9, (s32)g_fontSheets);
            func_8009D7E8();
            if (g_settings.unk03 != 0) {
                DrawScenarioTip();
            }
            GetOpponentNames(g_settings.unk03, names);
            sprintf(text, "%s (%s) goes first", names[D_8011C1C8.state.side],
                    GetSideName(D_8011C1C8.state.side));
            func_800371D0(text, &size, (u8 *)g_fontSheets);
            size.width = 160 - (size.width >> 1);
            sprintf(text, D_800DDDC8, names[D_8011C1C8.state.side]);
            size.width =
                DrawShadowedText(POSITION(size.width, 190), (s32)text, 8, (s32)g_fontSheets);
            if (D_8011C1C8.state.side == 0) {
                g_drawColor = 0x80803C3C;
            } else {
                g_drawColor = 0x803C3C80;
            }
            size.width = DrawShadowedText(POSITION(size.width, 190),
                                       GetSideName(D_8011C1C8.state.side), 8, (s32)g_fontSheets);
            g_drawColor = 0;
            sprintf(text, ") goes first");
            DrawShadowedText(POSITION(size.width, 190), (s32)text, 8, (s32)g_fontSheets);
            DrawContinuePrompt(120);
        }
    } else {
        char number[12];
        MapPos pos;
        Picture *picture;
        Picture *icon;

        if (IS_MAP_FREE()) {
            sprintf(number, D_800DDDD0, ((D_8011C1C8.state.turn - 1) >> 1) + 1);
            DrawShadowedText(XY(160, 26), (s32)number, 9, (s32)g_fontSheets);
            if (D_8011C1C8.state.side == 0) {
                g_drawColor = 0x80A04B4B;
            } else {
                g_drawColor = 0x804B4BA0;
            }
            DrawShadowedText(XY(160, 36), GetSideName(D_8011C1C8.state.side), 9, (s32)g_fontSheets);
            g_drawColor = 0;
            sprintf(number, D_800DDDC0, team->aur);
            DrawShadowedText(XY(160, 46), (s32)number, 9, (s32)g_fontSheets);
        }
        func_8006BC14();
        func_8009D7E8();
        if (g_flags & (4 << side)) {
            return;
        }
        if (!func_80082598() && IS_MAP_FREE()) {
            s32 terrain;
            s32 name;

            if (D_8011BE5C.state == TURN_MOVE) {
                func_8003C8F4(&func_800572CC(D_8011C1C8.state.side)->position, &pos);
                terrain = MAP_CELL(&pos)->terrain - 1;
            } else if (func_8003D2F4(&g_cursorCell)) {
                terrain = MAP_CELL(&g_cursorCell)->terrain - 1;
            } else {
                terrain = -1;
            }
            if ((u32)terrain < 14) {
                name = FindText(terrain);
            } else if (terrain == 14) {
                name = (s32)D_800DDDD8;
            } else {
                name = 0;
            }
            if (name != 0) {
                func_8004045C((u8 *)&g_hudSheets[23], 0, &picture);
                DrawImage(XY(10, 168), 0, (s32)picture, 0);
                func_8004045C((u8 *)&g_hudSheets[terrain + 8], 0, &picture);
                DrawImage(XY(16, 175), 0, (s32)picture, 0);
                DrawShadowedText(XY(16, 201), name, 8, (s32)g_fontSheets);
            }
        }
        hint = hints;
        confirm = 0;
        canCancel = 1;
        switch (D_8011BE5C.state) {
        case 6: {
            char *texts[2];
            s32 kind = func_8007E9B0((s32 *)texts);

            if (texts[0] == NULL) {
                goto none;
            }
            if (kind != 4) {
                confirm = 1;
            }
            ADD_HINT_TEXT(hint, 3, 1, texts[0]);
            if (texts[1] != NULL) {
                DrawShadowedText(XY(304, 200), (s32)texts[1], 10, (s32)g_fontSheets);
            }
            break;
        }
        case 2:
            if (g_summonModel[0] != NULL) {
                func_80038EB0(0x800, 0x800);
            }
            DrawSummonPanel(side, team);
            ADD_HINT_TEXT(hint, 3, D_8011BE5C.choices & 1, D_800DDDE0);
            break;
        case 11:
            confirm = 1;
            ADD_HINT_TEXT(hint, 3, 1, D_800DDDE4);
            break;
        case 10:
        case 12:
            confirm = 1;
            ADD_HINT_TEXT(hint, 3, 1, D_800DDDEC);
            break;
        case 8:
            if (g_flags & 0x400000) {
                goto none;
            }
            confirm = 1;
            ADD_HINT(hint, 3, D_8011BE5C.action != -1, D_800DDDF4);
            break;
        case 9:
            ADD_HINT(hint, 3, 1, D_800DDDFC);
            ADD_HINT(hint, 6, (D_8011BE5C.choices >> 1) & 1, D_800DDE04);
            ADD_HINT(hint, 4, D_8011BE5C.choices & 1, D_800DDE0C);
            break;
        case 3:
            if (D_8011BE5C.phase == -2) {
                goto none;
            }
            ADD_HINT(hint, 3, 1, D_800DDE14);
            break;
        case 1:
            SHOW_CANCEL(canCancel, 0);
            if (D_8011BE5C.phase == 0 && D_8011BE5C.baseAction == 0) {
                confirm = 1;
            }
            if (D_8011BE5C.phase == -2 || (g_flags & 0x6000) || func_800311E8()) {
                goto none;
            }
            if (D_8011BE5C.action == 3) {
                ADD_HINT(hint, 3, 1, D_800DDE1C);
                ADD_HINT(hint, 6, 1, D_800DDE24);
            } else if (D_8011BE5C.action == 1) {
                ADD_HINT(hint, 3, D_8011BE5C.choices & 1, D_800DDE2C);
                ADD_HINT(hint, 6, (D_8011BE5C.choices >> 2) & 1,
                         (char *)D_800DE980[D_8011BF0C[0]->character].special.unk00);
            } else if (D_8011BE5C.action == 2) {
                ADD_HINT(hint, 3, 1, D_800DDDE0);
                ADD_HINT(hint, 6, 1, D_800DDDEC);
            }
            if (D_8011BE5C.baseAction != 0) {
                SHOW_CANCEL(canCancel, 1);
            } else {
                s32 next;

                hint->icon = 5;
                hint->text = D_800DDE34;
                next = FindNextUnit(team, team->current,
                                    D_8011C1C8.state.movedUnits ^ D_8011C1C8.state.poweredUnits,
                                    func_80079224(&pos, side) &&
                                        func_8003CBEC(side, &pos) == NO_UNIT);
                if (next == NO_UNIT || next == team->current) {
                    hint->enabled = 0;
                } else {
                    hint->enabled = 1;
                }
                hint++;
            }
            break;
        default:
    none:
            SHOW_CANCEL(canCancel, 0);
            break;
        }
        if ((g_flags & (4 << D_8011C1C8.state.side)) || D_8011BE5C.phase != 0 ||
            (g_flags & 0xC00000) || D_8011C1C8.state.actionsLeft == 0) {
            if (D_8011C1C8.state.actionsLeft == 0) {
                g_hudFlashFrames = 0;
            }
            confirm = 0;
        }
        DrawMarkedPiecesHud(confirm);
        if (func_80082598() || D_8011BE5C.loading != 0 || hint == hints) {
            return;
        }
        hint->icon = END_OF_HINTS;
        hint = hints;
        x = 16;
        if (D_8011BE5C.state == TURN_PICK_NEW) {
            x = 96;
        }
        do {
            if (hint->icon != NO_ICON) {
                DRAW_BUTTON(x, hint->icon, icon);
                x += PICTURE_WIDTH(icon) + 2;
            }
            x = DrawShadowedText(POSITION(x, 215), (s32)hint->text, hint->enabled ? 8 : 4,
                              (s32)g_fontSheets) + 2;
            hint++;
        } while (hint->icon != END_OF_HINTS);
        do { /* runs once, as in SHOW_CANCEL */
            if (canCancel) {
                DRAW_BUTTON(x, 5, icon);
                DrawShadowedText(POSITION(x + PICTURE_WIDTH(icon) + 2, 215), (s32)D_800DDE3C, 8,
                              (s32)g_fontSheets);
            }
        } while (0);
        if (!(g_flags & 0x6000) && !func_800311E8() && D_8011BE5C.state != TURN_ASK_END) {
            DRAW_BUTTON(260, 4, icon);
            DrawShadowedText(POSITION(260 + PICTURE_WIDTH(icon) + 2, 215), (s32)D_800DDE44, 8,
                          (s32)g_fontSheets);
        }
    }
}

void StartWarriorAction(void)
{
    if (!func_80058DD8(D_8011C1C8.state.side, 1)) {
        if (D_8011BE5C.loading == 0) {
            D_8011BE5C.loading = 1;
            if (D_8011BE5C.action == 0) {
                if (D_8011BE5C.phase != -2) {
                    QueueBankSfx(D_800DE9B0, 13);
                    MarkGroundCells();
                }
            } else if (D_8011BE5C.action == 2) {
                QueueBankSfx(D_800DE9B0, 7);
                ClearGroundCellMarks();
                func_8007E9D8(1);
                MarkGroundCells();
            }
        }
    } else {
        Team *team = &D_8011C1C8.teams[D_8011C1C8.state.side];
        Object *object;

        func_80058DD8(D_8011C1C8.state.side, 2);
        D_8011BF0C[0]->object->nodeFlags |= NODE_HIDDEN;
        object = func_800572CC(D_8011C1C8.state.side);
        func_80078000(object, D_8011C1C8.state.side, team->current);
        D_800DE90C = 0;
        object->flags |= 0x8000;
        func_8003C8F4(&object->position, D_8011D670);
        if (D_8011BE5C.action == 0) {
            D_8011BE5C.state = TURN_MOVE;
            if (D_8011BE5C.phase != -2) {
                object->flags &= ~0x400;
                if (D_8011BE5C.loading == 0) {
                    QueueBankSfx(D_800DE9B0, 13);
                    MarkGroundCells();
                }
            }
        } else if (D_8011BE5C.action == 2) {
            func_8003BF1C();
            D_8011BE5C.state = TURN_POWER;
            D_8011BE5C.action = -1;
            if (D_8011BE5C.loading == 0) {
                QueueBankSfx(D_800DE9B0, 7);
                ClearGroundCellMarks();
                func_8007E9D8(1);
                MarkGroundCells();
            }
        }
        D_8011BE5C.loading = 0;
    }
}

/* Changes one of the counts of the match. */
static __inline__ void ChangeCount(s8 *count, s32 change)
{
    *count += change;
}

/* The piece whose turn it is has arrived somewhere: moves the camera there and gives it the
 * cell. */
void FinishMove(void)
{
    MapPos from;
    MapPos to;
    View view;
    Object *object;
    s32 index;

    func_8003C8F4(&D_8011BE5C.unit->object->position, &to);
    if (!func_8003D2F4(&to)) {
        return;
    }
    object = func_800572CC(D_8011C1C8.state.side);
    func_8003C8F4(&object->position, &from);
    if (!SAME_CELL(&from, &to)) {
        GET_VIEW(&view);
        view.to = D_8011BE5C.unit->object->position;
        func_80031220(&view, 0);
    }
    func_8003C8F4(&D_8011BE5C.unit->position, &from);
    SET_CELL_OWNER(&from, -1, -1);
    object->position = D_8011BE5C.unit->object->position;
    index = D_8011C1C8.teams[D_8011C1C8.state.side].current;
    SET_CELL_OWNER(&to, D_8011C1C8.state.side, index);
    if (D_8011BE5C.phase != -2 && D_8011BE5C.state != TURN_ATTACK && func_8006C3CC(&to)) {
        QueueBankSfx(D_800DE9B0, 14);
        D_8011BE5C.state = TURN_ATTACK;
        return;
    }
    func_8003F524(D_8011C1C8.state.side, !SAME_CELL(&from, &to));
    if (D_8011BE5C.phase == -2) {
        D_8011BE5C.unit->position = D_8011BE5C.unit->object->position;
        func_8007809C(D_8011BE5C.unit, D_8011C1C8.state.side, index);
        D_8011C1C8.state.movedUnits |= 1 << index;
        D_8011C1C8.state.poweredUnits |= 1 << index;
    } else if (!SAME_CELL(&from, &to)) {
        QueueBankSfx(D_800DE9B0, 14);
        QueueBankSfx(D_800DE9B0, 12);
        g_hudFlashFrames = 7;
        ChangeCount(&D_8011C1C8.state.actionsLeft, -1);
        D_8011C1C8.state.movedUnits |= 1 << index;
    }
}

/* Brings in the warrior of the current piece. */
static __inline__ void BringWarrior(void)
{
    func_800572F0(D_8011C1C8.state.side, D_8011BF0C[0]->character);
    func_80058DD8(D_8011C1C8.state.side, 0);
    D_8011BE5C.action = 0;
    D_8011BE5C.choices = 0;
    if (D_800DE980[D_8011BF0C[0]->character].movement != 0) {
        D_8011BE5C.choices++; /* sets it to 1, but the original adds */
    }
}

/* Goes on with the first piece of a side that has a turn to lose (TeamUnit.insaneTurns): the computer
 * moves it to one of the nearest cells. Returns 0 when there is none left. */
s8 MoveInsaneUnit(Team *team, PieceInfo **info)
{
    s32 side;
    MapPos pos;
    View view;

    if (D_8011BE5C.loading != 0) {
        StartWarriorAction();
        if (D_8011BE5C.loading != 0) {
            return 1;
        }
    }
    side = D_8011C1C8.state.side;
    if (D_8011BE5C.state == TURN_CHOOSE) {
        s32 i;
        TeamUnit *unit;

        for (i = 0, unit = team->units; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && !((D_8011C1C8.state.movedUnits >> i) & 1) && unit->insaneTurns > 0) {
                if (!(g_flags & 0x6000) && !func_800311E8()) {
                    team->current = i;
                    D_8011BF0C[0] = unit;
                    func_8003CD1C();
                    func_8003CCF0();
                    func_8003C8F4(&unit->position, &pos);
                    if (!SAME_CELL(&pos, D_8011D670)) {
                        func_8003F760();
                        D_8011D670[0] = pos;
                    }
                    D_8011BE5C.state = TURN_WAIT;
                    BringWarrior();
                    func_80058DD8(side, 1);
                    StartWarriorAction();
                    func_80082498(0x80000035);
                    D_8011BE5C.goal.to = &unit->position;
                    D_8011BE5C.viewTime = 7;
                }
                *info = &D_800DE980[unit->character];
                return 1;
            }
        }
        return 0;
    }
    if (D_8011BE5C.state == TURN_MOVE && !(g_flags & 0x6000) && !func_800311E8()) {
        if (D_8011BE5C.action == -1) {
            if ((g_playerButtons[side] & 0x40) && !(g_lastPlayerButtons[side] & 0x40)) {
                FinishMove();
            }
        } else {
            MapPos found[50];
            s32 count = 0;
            s32 nearest = -1;
            s32 left = D_800DE9C4;

            while (left-- != 0) {
                MapPos *cell = &D_8011CFEC[left];
                s32 distance = func_8003BF58(cell) >> 12;

                if (distance < nearest) {
                    break;
                }
                if (func_8007B93C((CellRef *)cell, &D_800DE980[D_8011BF0C[0]->character],
                                  D_8011BF0C[0]->character) <= 0) {
                    found[count++] = *cell;
                    nearest = distance;
                }
            }
            if (count != 0) {
                pos = found[NextRandom() % count];
                GET_VIEW(&view);
                view.to = D_8011BF0C[0]->object->position;
                func_80031220(&view, 0);
                D_8011BE5C.action = -1;
                func_8003A700(&pos, &D_8011BF0C[0]->object->position);
            } else {
                func_8003F524(side, 1);
                D_8011C1C8.state.movedUnits |= 1 << team->current;
                D_8011C1C8.state.poweredUnits |= 1 << team->current;
            }
        }
    }
    return 1;
}

void RetireUnit(s32 side, s32 index)
{
    s32 value;

    QueueBankSfx(D_800DE9B0, 18);
    value = D_800DE8EC[D_8011C1C8.teams[side].units[index].character].unk3E >> 1;
    D_8011C1C8.teams[side].aur += value;
    D_8011C1C8.teams[side].totals[TOTAL_AUR] += value;
    func_8003DF18(&D_8011C1C8.teams[side].units[index], side, index, 0);
}
