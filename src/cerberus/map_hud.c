#include "common.h"
#include "settings.h"
#include "gte.h"
#include "u_8002F7F4.h"
#include "ui_common.h"
#include "u_8003A648.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "map_hud.h"
#include "u_80071BFC.h"
#include "map_powers.h"
#include "message_box.h"
#include "message_screens.h"
#include "u_8009D838.h"
#include "computer_player.h"

void DrawSummonPanel(s32 side, Team *team)
{
    SelectPanel panel;
    char text[40];
    Side *stats;

    panel.portrait = g_summonPick[side + 1];
    panel.side = side;
    stats = &g_characters[panel.portrait];
    panel.health = panel.maxHealth = stats->maxHealth;
    panel.maxEnergy = 0;
    panel.flags = 0;
    panel.picture = g_hudSheets[panel.portrait + 26].id;
    panel.name = (s32)stats->name;
    FillData((u8 *)panel.shotCosts, 0xFF, sizeof(panel.shotCosts));
    if (g_summonPick[0] < 20) {
        g_summonPick[0]++;
    }
    DrawSelectPanel(&panel, g_summonPick[0], 70, 136);
    sprintf(text, "Player %d  -  Summon Warrior", side + 1);
    DrawShadowedText(XY(160, 20), (s32)text, 9, (s32)g_fontSheets);
    sprintf(text, "You have %d AUR", team->aur);
    DrawShadowedText(XY(160, 30), (s32)text, 9, (s32)g_fontSheets);
    if (!((team->characters >> panel.portrait) & 1)) {
        DrawShadowedText(XY(160, 80), (s32) "UNAVAILABLE", 9, (s32)g_fontSheets);
        g_drawColor = 0x80404040;
    }
    sprintf(text, "Cost: %d", g_characters[panel.portrait].unk3E);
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
    cost = g_characters[current].unk3E;
    before = current;
    g_turn.choices = 0;
    if (((team->characters >> current) & 1) && team->aur >= cost) {
        g_turn.choices = 1;
    }
    pressed = g_playerButtons[side] & ~g_lastPlayerButtons[side];
    if (pressed & 0x10) {
        QueueBankSfx(g_menuSounds, 1);
        current = -1;
        ReturnToMap();
    } else if (pressed & 0x40) {
        if (!((team->characters >> before) & 1)) {
            QueueBankSfx(g_strategySounds, 25);
        } else if (g_turn.choices & 1) {
            if (FindSummonCells(side)) {
                QueueBankSfx(g_strategySounds, 17);
                current = -1;
                g_turn.state = TURN_PLACE;
                ClearGroundCellMarks();
                GetBaseCell(&g_reachedCells[g_reachedCount++], g_match.state.side);
                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = g_reachedCells[0].x + g_neighbourSteps[i].x;
                    pos.y = g_reachedCells[0].y + g_neighbourSteps[i].y;
                    if (IsCellOnMap(&pos)) {
                        g_reachedCells[g_reachedCount++] = pos;
                    }
                }
                MarkGroundCells();
            } else {
                ShowMessage(0x8000000B);
            }
        } else {
            ShowMessage(0x80000007);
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
            g_summonModel[0] = model = CreateMapObject(current + 12);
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
                                  FixedMul(0x19000, g_pieceInfo[current].distance, 12));
                g_summonModel[0]->lastPosition = g_summonModel[0]->position;
                g_summonModel[0]->unk74 = g_summonModel[0]->unk76 =
                    g_summonModel[0]->unk78 = g_summonModel[0]->unk7A = g_map->cellSize >> 5;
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
        MakeRotationY(&rotation, -(g_summonModel[0]->heading + 0x800));
        ROTATE_VECTOR(&rotation, &axis, &turned, &saved);
        VEC_NORMALIZE(&turned);
        SET_AXIS_TURN(&turn, &turned, (g_cameras[0].view.unk00 - 0x155) & 0xFFF);
        MakeRotationY(&g_summonModel[0]->rotation, g_summonModel[0]->heading + 0x800);
        gte_SetRotMatrix(&g_summonModel[0]->rotation);
        ApplyTurn((MATRIX *)&g_summonModel[0]->rotation, &turn);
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
    text = GetMessage(tip);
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
            DrawShadowedText(XY(160, y), (s32)text, 1, (s32)g_messageSheets);
            *end = '\n';
        }
        y += 9;
        text = end + 1;
    }
    DrawShadowedText(XY(160, y), (s32)text, 1, (s32)g_messageSheets);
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
        GetSheetImage((u8 *)&g_fontSheets[icon], 0, &(picture));                \
        DrawShadowedImage(POSITION(x, 213), 0, (s32)(picture), 0);                \
    }

/* The match needs the loop that runs once. */
#define SHOW_CANCEL(shown, value)                                             \
    do {                                                                      \
        (shown) = (value);                                                    \
    } while (0)

/* Whether nothing is in the way of the texts over the map. */
#define IS_MAP_FREE()                                                         \
    (g_turn.state != TURN_PICK_NEW && !(g_flags & 0xC00000) && g_turn.phase != -4)

/* Draws what is over the map: whose turn it is, the ground under the cursor and what the buttons
 * do. */
void DrawMapHud(void)
{
    ButtonHint hints[5];
    char text[40];
    s32 side = g_match.state.side;
    Team *team = &g_match.teams[side];
    ButtonHint *hint;
    s8 canCancel;
    s32 confirm;
    s32 x;

    if (g_turn.phase < 0) {
        if (g_turn.state == TURN_MOVE && g_turn.phase == -5) {
            s32 names[2];
            TextSize size;

            ScaleLighting(0x800, 0x800);
            sprintf(text, "Scenario %d: %s", func_8003C768() - 199, FindText(func_8003C768()));
            DrawShadowedText(XY(160, 40), (s32)text, 9, (s32)g_fontSheets);
            func_8009D7E8();
            if (g_settings.unk03 != 0) {
                DrawScenarioTip();
            }
            GetOpponentNames(g_settings.unk03, names);
            sprintf(text, "%s (%s) goes first", names[g_match.state.side],
                    GetSideName(g_match.state.side));
            MeasureText(text, &size, (u8 *)g_fontSheets);
            size.width = 160 - (size.width >> 1);
            sprintf(text, g_openParenFormat, names[g_match.state.side]);
            size.width =
                DrawShadowedText(POSITION(size.width, 190), (s32)text, 8, (s32)g_fontSheets);
            if (g_match.state.side == 0) {
                g_drawColor = 0x80803C3C;
            } else {
                g_drawColor = 0x803C3C80;
            }
            size.width = DrawShadowedText(POSITION(size.width, 190),
                                       GetSideName(g_match.state.side), 8, (s32)g_fontSheets);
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
            sprintf(number, g_turnFormat, ((g_match.state.turn - 1) >> 1) + 1);
            DrawShadowedText(XY(160, 26), (s32)number, 9, (s32)g_fontSheets);
            if (g_match.state.side == 0) {
                g_drawColor = 0x80A04B4B;
            } else {
                g_drawColor = 0x804B4BA0;
            }
            DrawShadowedText(XY(160, 36), GetSideName(g_match.state.side), 9, (s32)g_fontSheets);
            g_drawColor = 0;
            sprintf(number, g_aurFormat, team->aur);
            DrawShadowedText(XY(160, 46), (s32)number, 9, (s32)g_fontSheets);
        }
        DrawUnitPanels();
        func_8009D7E8();
        if (g_flags & (4 << side)) {
            return;
        }
        if (!IsQuestionOpen() && IS_MAP_FREE()) {
            s32 terrain;
            s32 name;

            if (g_turn.state == TURN_MOVE) {
                PositionToCell(&GetSideObject(g_match.state.side)->position, &pos);
                terrain = MAP_CELL(&pos)->terrain - 1;
            } else if (IsCellOnMap(&g_cursorCell)) {
                terrain = MAP_CELL(&g_cursorCell)->terrain - 1;
            } else {
                terrain = -1;
            }
            if ((u32)terrain < 14) {
                name = FindText(terrain);
            } else if (terrain == 14) {
                name = (s32)g_waterText;
            } else {
                name = 0;
            }
            if (name != 0) {
                GetSheetImage((u8 *)&g_hudSheets[23], 0, &picture);
                DrawImage(XY(10, 168), 0, (s32)picture, 0);
                GetSheetImage((u8 *)&g_hudSheets[terrain + 8], 0, &picture);
                DrawImage(XY(16, 175), 0, (s32)picture, 0);
                DrawShadowedText(XY(16, 201), name, 8, (s32)g_fontSheets);
            }
        }
        hint = hints;
        confirm = 0;
        canCancel = 1;
        switch (g_turn.state) {
        case 6: {
            char *texts[2];
            s32 kind = GetPowerPrompt((s32 *)texts);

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
                ScaleLighting(0x800, 0x800);
            }
            DrawSummonPanel(side, team);
            ADD_HINT_TEXT(hint, 3, g_turn.choices & 1, g_buyText);
            break;
        case 11:
            confirm = 1;
            ADD_HINT_TEXT(hint, 3, 1, g_placeText);
            break;
        case 10:
        case 12:
            confirm = 1;
            ADD_HINT_TEXT(hint, 3, 1, g_retireText);
            break;
        case 8:
            if (g_flags & 0x400000) {
                goto none;
            }
            confirm = 1;
            ADD_HINT(hint, 3, g_turn.action != -1, g_attackText);
            break;
        case 9:
            ADD_HINT(hint, 3, 1, g_passText);
            ADD_HINT(hint, 6, (g_turn.choices >> 1) & 1, g_saveText);
            ADD_HINT(hint, 4, g_turn.choices & 1, g_loadText);
            break;
        case 3:
            if (g_turn.phase == -2) {
                goto none;
            }
            ADD_HINT(hint, 3, 1, g_doneText);
            break;
        case 1:
            SHOW_CANCEL(canCancel, 0);
            if (g_turn.phase == 0 && g_turn.baseAction == 0) {
                confirm = 1;
            }
            if (g_turn.phase == -2 || (g_flags & 0x6000) || GetCameraWait()) {
                goto none;
            }
            if (g_turn.action == 3) {
                ADD_HINT(hint, 3, 1, g_baseText);
                ADD_HINT(hint, 6, 1, g_playerText);
            } else if (g_turn.action == 1) {
                ADD_HINT(hint, 3, g_turn.choices & 1, g_moveText);
                ADD_HINT(hint, 6, (g_turn.choices >> 2) & 1,
                         (char *)g_pieceInfo[D_8011BF0C[0]->character].special.unk00);
            } else if (g_turn.action == 2) {
                ADD_HINT(hint, 3, 1, g_buyText);
                ADD_HINT(hint, 6, 1, g_retireText);
            }
            if (g_turn.baseAction != 0) {
                SHOW_CANCEL(canCancel, 1);
            } else {
                s32 next;

                hint->icon = 5;
                hint->text = g_nextText;
                next = FindNextUnit(team, team->current,
                                    g_match.state.movedUnits ^ g_match.state.poweredUnits,
                                    GetBaseCell(&pos, side) &&
                                        GetCellUnit(side, &pos) == NO_UNIT);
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
        if ((g_flags & (4 << g_match.state.side)) || g_turn.phase != 0 ||
            (g_flags & 0xC00000) || g_match.state.actionsLeft == 0) {
            if (g_match.state.actionsLeft == 0) {
                g_hudFlashFrames = 0;
            }
            confirm = 0;
        }
        DrawMarkedPiecesHud(confirm);
        if (IsQuestionOpen() || g_turn.loading != 0 || hint == hints) {
            return;
        }
        hint->icon = END_OF_HINTS;
        hint = hints;
        x = 16;
        if (g_turn.state == TURN_PICK_NEW) {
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
                DrawShadowedText(POSITION(x + PICTURE_WIDTH(icon) + 2, 215), (s32)g_cancelText, 8,
                              (s32)g_fontSheets);
            }
        } while (0);
        if (!(g_flags & 0x6000) && !GetCameraWait() && g_turn.state != TURN_ASK_END) {
            DRAW_BUTTON(260, 4, icon);
            DrawShadowedText(POSITION(260 + PICTURE_WIDTH(icon) + 2, 215), (s32)g_helpText, 8,
                          (s32)g_fontSheets);
        }
    }
}

void StartWarriorAction(void)
{
    if (!StepFighterLoad(g_match.state.side, 1)) {
        if (g_turn.loading == 0) {
            g_turn.loading = 1;
            if (g_turn.action == 0) {
                if (g_turn.phase != -2) {
                    QueueBankSfx(g_strategySounds, 13);
                    MarkGroundCells();
                }
            } else if (g_turn.action == 2) {
                QueueBankSfx(g_strategySounds, 7);
                ClearGroundCellMarks();
                RunPower(1);
                MarkGroundCells();
            }
        }
    } else {
        Team *team = &g_match.teams[g_match.state.side];
        Object *object;

        StepFighterLoad(g_match.state.side, 2);
        D_8011BF0C[0]->object->nodeFlags |= NODE_HIDDEN;
        object = GetSideObject(g_match.state.side);
        AttachStatusMarks(object, g_match.state.side, team->current);
        g_movePathLength = 0;
        object->flags |= 0x8000;
        PositionToCell(&object->position, g_movePath);
        if (g_turn.action == 0) {
            g_turn.state = TURN_MOVE;
            if (g_turn.phase != -2) {
                object->flags &= ~0x400;
                if (g_turn.loading == 0) {
                    QueueBankSfx(g_strategySounds, 13);
                    MarkGroundCells();
                }
            }
        } else if (g_turn.action == 2) {
            func_8003BF1C();
            g_turn.state = TURN_POWER;
            g_turn.action = -1;
            if (g_turn.loading == 0) {
                QueueBankSfx(g_strategySounds, 7);
                ClearGroundCellMarks();
                RunPower(1);
                MarkGroundCells();
            }
        }
        g_turn.loading = 0;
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

    PositionToCell(&g_turn.unit->object->position, &to);
    if (!IsCellOnMap(&to)) {
        return;
    }
    object = GetSideObject(g_match.state.side);
    PositionToCell(&object->position, &from);
    if (!SAME_CELL(&from, &to)) {
        GET_VIEW(&view);
        view.to = g_turn.unit->object->position;
        MoveCameraTo(&view, 0);
    }
    PositionToCell(&g_turn.unit->position, &from);
    SET_CELL_OWNER(&from, -1, -1);
    object->position = g_turn.unit->object->position;
    index = g_match.teams[g_match.state.side].current;
    SET_CELL_OWNER(&to, g_match.state.side, index);
    if (g_turn.phase != -2 && g_turn.state != TURN_ATTACK && FindAttackCells(&to)) {
        QueueBankSfx(g_strategySounds, 14);
        g_turn.state = TURN_ATTACK;
        return;
    }
    ReturnUnitToMap(g_match.state.side, !SAME_CELL(&from, &to));
    if (g_turn.phase == -2) {
        g_turn.unit->position = g_turn.unit->object->position;
        PlaceStatusMarks(g_turn.unit, g_match.state.side, index);
        g_match.state.movedUnits |= 1 << index;
        g_match.state.poweredUnits |= 1 << index;
    } else if (!SAME_CELL(&from, &to)) {
        QueueBankSfx(g_strategySounds, 14);
        QueueBankSfx(g_strategySounds, 12);
        g_hudFlashFrames = 7;
        ChangeCount(&g_match.state.actionsLeft, -1);
        g_match.state.movedUnits |= 1 << index;
    }
}

/* Brings in the warrior of the current piece. */
static __inline__ void BringWarrior(void)
{
    RequestCharacter(g_match.state.side, D_8011BF0C[0]->character);
    StepFighterLoad(g_match.state.side, 0);
    g_turn.action = 0;
    g_turn.choices = 0;
    if (g_pieceInfo[D_8011BF0C[0]->character].movement != 0) {
        g_turn.choices++; /* sets it to 1, but the original adds */
    }
}

/* Goes on with the first piece of a side that has a turn to lose (TeamUnit.insaneTurns): the computer
 * moves it to one of the nearest cells. Returns 0 when there is none left. */
s8 MoveInsaneUnit(Team *team, PieceInfo **info)
{
    s32 side;
    MapPos pos;
    View view;

    if (g_turn.loading != 0) {
        StartWarriorAction();
        if (g_turn.loading != 0) {
            return 1;
        }
    }
    side = g_match.state.side;
    if (g_turn.state == TURN_CHOOSE) {
        s32 i;
        TeamUnit *unit;

        for (i = 0, unit = team->units; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && !((g_match.state.movedUnits >> i) & 1) && unit->insaneTurns > 0) {
                if (!(g_flags & 0x6000) && !GetCameraWait()) {
                    team->current = i;
                    D_8011BF0C[0] = unit;
                    ResetCursor();
                    ClearCursorTargets();
                    PositionToCell(&unit->position, &pos);
                    if (!SAME_CELL(&pos, g_movePath)) {
                        func_8003F760();
                        g_movePath[0] = pos;
                    }
                    g_turn.state = TURN_WAIT;
                    BringWarrior();
                    StepFighterLoad(side, 1);
                    StartWarriorAction();
                    ShowMessage(0x80000035);
                    g_turn.goal.to = &unit->position;
                    g_turn.viewTime = 7;
                }
                *info = &g_pieceInfo[unit->character];
                return 1;
            }
        }
        return 0;
    }
    if (g_turn.state == TURN_MOVE && !(g_flags & 0x6000) && !GetCameraWait()) {
        if (g_turn.action == -1) {
            if ((g_playerButtons[side] & 0x40) && !(g_lastPlayerButtons[side] & 0x40)) {
                FinishMove();
            }
        } else {
            MapPos found[50];
            s32 count = 0;
            s32 nearest = -1;
            s32 left = g_reachedCount;

            while (left-- != 0) {
                MapPos *cell = &g_reachedCells[left];
                s32 distance = GetCellDistance(cell) >> 12;

                if (distance < nearest) {
                    break;
                }
                if (GetCellRefusal((CellRef *)cell, &g_pieceInfo[D_8011BF0C[0]->character],
                                  D_8011BF0C[0]->character) <= 0) {
                    found[count++] = *cell;
                    nearest = distance;
                }
            }
            if (count != 0) {
                pos = found[NextRandom() % count];
                GET_VIEW(&view);
                view.to = D_8011BF0C[0]->object->position;
                MoveCameraTo(&view, 0);
                g_turn.action = -1;
                GetCellCentre(&pos, &D_8011BF0C[0]->object->position);
            } else {
                ReturnUnitToMap(side, 1);
                g_match.state.movedUnits |= 1 << team->current;
                g_match.state.poweredUnits |= 1 << team->current;
            }
        }
    }
    return 1;
}

void RetireUnit(s32 side, s32 index)
{
    s32 value;

    QueueBankSfx(g_strategySounds, 18);
    value = g_characters[g_match.teams[side].units[index].character].unk3E >> 1;
    g_match.teams[side].aur += value;
    g_match.teams[side].totals[TOTAL_AUR] += value;
    KillUnit(&g_match.teams[side].units[index], side, index, 0);
}
