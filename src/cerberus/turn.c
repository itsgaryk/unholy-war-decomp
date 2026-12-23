#include "common.h"
#include "u_8002F7F4.h"
#include "u_8003A648.h"
#include "u_800539F8.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "map_hud.h"
#include "turn.h"
#include "u_80071BFC.h"
#include "ground_marks.h"
#include "map_powers.h"
#include "message_box.h"
#include "message_screens.h"
#include "picture_choice.h"
#include "pad.h"

s8 g_retireAnswer;

/* Whether a side has just pushed a button. */
#define IS_PUSHED(side, button) ((g_playerButtons[side] & (button)) && !(g_lastPlayerButtons[side] & (button)))

/* Whether the view or a fight still has to finish something. */
#define IS_BUSY() ((g_flags & 0x6000) || func_800311E8())

#define VIEW_DISTANCE(view)                                                   \
    ((g_flags & 2) ? (view)->distanceStep * (20 << 12) + (40 << 12)           \
                   : (view)->distanceStep * (20 << 12) + (20 << 12))

#define VIEW_HEIGHT(view)                                                     \
    ((view)->heightStep == 2 ? 0x400 : (view)->heightStep == 1 ? 0x200 : 0x155)

/* Uses up one of the actions of a turn. */
static __inline__ void UseAction(void)
{
    QueueBankSfx(g_strategySounds, 12);
    g_hudFlashFrames = 7;
    g_match.state.actionsLeft--;
}

/* The side is not looking at the panel of a character any more. */
static __inline__ void ForgetCharacter(void)
{
    if (g_turn.shownSide != -1) {
        UnloadSide(g_turn.shownSide);
    }
    g_turn.shownSide = g_turn.shownCharacter = -1;
}

/* Takes the marks around a piece away (ShowAttackMarks) and stops their sound. */
static __inline__ void RemoveMarks(void)
{
    s32 i;

    if (g_targetCellCount != 0) {
        for (i = 0; i < g_targetCellCount; i++) {
            if (g_turn.marks.objects[i] != NULL) {
                g_turn.marks.objects[i]->nodeFlags |= NODE_DELETE;
                g_turn.marks.objects[i] = NULL;
            }
        }
        if (g_turn.markSound != -1) {
            StopSfx(g_strategySounds, 15, g_turn.markSound);
            g_turn.markSound = -1;
        }
    }
}

/* Waits for a button before the first turn. */
static __inline__ s8 IsMatchStarted(s32 player)
{
    if (g_turn.state == TURN_CHOOSE) {
        g_turn.state = TURN_MOVE;
    } else {
        if (g_flags & (4 << player)) {
            player = 1 - player;
        }
        if (IS_PUSHED(player, PAD_CROSS)) {
            QueueBankSfx(g_menuSounds, 2);
            g_turn.state = TURN_CHOOSE;
        }
    }
    return g_turn.state != TURN_MOVE;
}

/* Goes to the next piece whose power has run out. Returns 0 when there is none left. */
static __inline__ s8 EndPowers(Team *team)
{
    s32 i;
    TeamUnit *unit;

    if (IS_BUSY()) {
        return 1;
    }
    for (i = 0, unit = team->units; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0 && unit->overloadTurns == -1) {
            if (unit == g_turn.unit) {
                KillUnit(unit, g_match.state.side, i, 1);
                ShowMessage(0x80000034);
            } else {
                g_turn.unit = unit;
                g_turn.goal.to = &unit->position;
            }
            break;
        }
    }
    return i < TEAM_UNITS;
}

/* The same for the pieces that lose their turns. */
static __inline__ s8 EndLostTurns(Team *team, PieceInfo **info)
{
    s32 i;
    TeamUnit *unit;

    if (MoveInsaneUnit(team, info)) {
        return 1;
    }
    for (i = 0, unit = team->units; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0 && unit->insaneTurns == -1) {
            if (IS_BUSY()) {
                return 1;
            }
            unit->insaneTurns = 0;
            UpdateStatusMarks(unit, g_match.state.side, i);
            ShowMessage(0x80000036);
            break;
        }
    }
    if (i < TEAM_UNITS) {
        for (; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && unit->insaneTurns == -1) {
                g_turn.goal.to = &team->units[i].position;
                break;
            }
        }
    }
    return i < TEAM_UNITS;
}

/* Finds what is under the cursor. Returns 1 for a piece of the side, 2 for its home. */
static __inline__ s32 LookUnderCursor(s32 side, Team *team)
{
    s32 result = StoreCursorTarget(-1, 0);
    s32 owner = result & 3;
    s32 index = (result >> 2) & 0x3F;
    s32 kind = (result >> 8) & 7;
    s32 home = (result >> 11) & 3;

    g_turn.cursorSide = owner;
    g_turn.cursorUnit = index;
    g_turn.cursorKind = kind;
    g_turn.cursorBase = home;
    result = 0;
    if (g_turn.cursorSide == side) {
        team->current = g_turn.cursorUnit;
        result = g_turn.cursorKind == 1;
    } else {
        team->current = NO_UNIT;
    }
    if (g_turn.cursorBase == side) {
        result |= 2;
    }
    return result;
}

/* The same as FindNextUnit from the current piece. The match needs the function in between. */
static __inline__ s32 NextUnit(Team *team, s32 done, s8 canPlace)
{
    return FindNextUnit(team, team->current, done, canPlace);
}

/* One frame of a turn in strategy mode: what the buttons do in each state, and where the view
 * goes. */
void UpdateTurn(void)
{
    MapPos pos;
    Vec3 delta;
    PieceInfo *info;
    s32 owner;
    s32 unit; /* on the cell, then what func_8003A648 says about it, then the new one */
    s32 lastButtons;
    s32 buttons;
    s32 side;
    Team *team;
    MapView *mapView;
    /* One variable for the main value of each state, which the match needs: an answer, a unit, a
     * choice, a count or a message. */
    s32 value;

    /* Nobody gets to see the buttons while a message is shown (ShowMessage). */
    if (g_flags & 0x20000000) {
        buttons = g_playerButtons[g_match.state.side];
        lastButtons = g_lastPlayerButtons[g_match.state.side];
        g_playerButtons[g_match.state.side] = g_lastPlayerButtons[g_match.state.side] = 0;
    } else {
        buttons = -1;
    }
    UpdateUnitMoves();
    side = g_match.state.side;
    team = &g_match.teams[side];
    info = NULL;
    mapView = (MapView *)func_8003C714(side);
    g_turn.goal.to = NULL;
    g_turn.goal.height = VIEW_HEIGHT(mapView);
    g_turn.goal.distance = VIEW_DISTANCE(mapView);
    g_turn.goal.pitch = D_800C5DA4[mapView->pitchStep] & 0xFFF;
    g_turn.viewTime = -3;
    if (g_turn.phase < 0) {
        if (!IS_BUSY() && g_turn.phase == -1) {
            g_turn.phase = 0;
            if (CheckBaseVictory(0) || CheckBaseVictory(1)) {
                goto done;
            }
        }
        if (g_turn.phase == -4) {
            QueueBankSfx(g_strategySounds, 2);
            if (g_match.state.turn == 1) {
                g_turn.phase = -5;
            } else {
                g_turn.phase = -3;
            }
            goto done;
        } else if (g_turn.phase == -5) {
            if (!IS_BUSY() && IsMatchStarted(side)) {
                g_turn.phase = -3;
                if (g_flags & (4 << g_match.state.side)) {
                    g_turn.goal.to =
                        &g_match.teams[g_match.state.side].units[0].position;
                    g_turn.viewTime = 30;
                }
            }
            goto done;
        } else if (g_turn.phase == -3) {
            if (!EndPowers(team)) {
                g_turn.phase = -2;
            }
            goto done;
        } else if (g_turn.phase == -2) {
            if (!EndLostTurns(team, &info)) {
                g_turn.phase = -1;
            }
            goto done;
        }
    }
    PulseGroundCellMarks();
    if (g_turn.loading != 0) {
        StartWarriorAction();
        if (g_turn.loading != 0) {
            goto done;
        }
    }
    if (g_turn.state == TURN_START || g_match.state.actionsLeft == 0) {
        D_8011BDFE[0][3] = D_8011BE12[0][3] = 0;
        D_8011BDFE[1][3] = D_8011BE12[1][3] = 0;
        if (!IS_BUSY()) {
            if (g_match.state.actionsLeft == 0) {
                g_hudFlashFrames = 0;
                g_match.state.side = 1 - g_match.state.side;
            }
            BeginTurn(&g_turn.goal);
            ClearCursorTargets();
        }
    } else if (IS_PUSHED(side, PAD_CIRCLE) && g_turn.state != TURN_ASK_END) {
        if (!IS_BUSY()) {
            s32 character;

            if (g_turn.state == TURN_CHOOSE) {
                ForgetCharacter();
            }
            character = -1;
            if (g_turn.state == TURN_PICK_NEW || g_turn.state == TURN_PLACE) {
                character = g_summonPick[side + 1];
            } else if (g_turn.state == TURN_POWER) {
                if (g_targetUnit != NULL) {
                    character = g_targetUnit->character;
                }
            } else if (g_turn.cursorKind & 1) {
                character = g_match.teams[g_turn.cursorSide].units[g_turn.cursorUnit].character;
            }
            /* The match needs this copy of the end of RemoveMarks written out. */
            if (g_turn.markSound != -1) {
                StopSfx(g_strategySounds, 15, g_turn.markSound);
                g_turn.markSound = -1;
            }
            StartPictureChoice(side, character | 0x80000000);
        }
    } else if (g_turn.state == TURN_POWER) {
        func_8003BF1C();
        value = g_turn.action != -1 ? g_turn.action : RunPower(2);
        if (value == 2 || value == 3) {
            ClearUnitHighlight();
            ClearGroundCellMarks();
            if (value == 3) {
                if (IS_BUSY()) {
                    if (g_turn.action == -1) {
                        g_turn.action = value;
                    }
                } else {
                    UseAction();
                    g_match.state.poweredUnits |= 1 << team->current;
                    ReturnUnitToMap(side, 1);
                    CheckBaseVictory(g_match.state.side);
                    CheckBaseVictory(1 - g_match.state.side);
                }
            } else {
                QueueBankSfx(g_menuSounds, 1);
                ReturnUnitToMap(side, 0);
            }
            ClearCursorTargets();
            if (!IS_BUSY() && g_turn.unit != NULL) {
                g_turn.goal.to = &g_turn.unit->position;
                g_turn.viewTime = 7;
            }
        }
    } else if (g_turn.state == TURN_ATTACK) {
        func_8003BF1C();
        ShowAttackMarks();
        if ((g_flags & (4 << side)) || !IS_BUSY()) {
            if (IS_PUSHED(side, PAD_TRIANGLE)) {
                QueueBankSfx(g_menuSounds, 1);
                if (!SAME_CELL(g_movePath, &g_movePath[g_movePathLength])) {
                    g_match.state.movedUnits |= 1 << team->current;
                    UseAction();
                }
                ReturnUnitToMap(g_match.state.side, 1);
                ClearUnitHighlight();
                RemoveMarks();
                if (g_turn.unit != NULL) {
                    g_turn.goal.to = &g_turn.unit->position;
                    g_turn.viewTime = 7;
                }
            } else {
                s32 i;

                g_turn.action = -1;
                value = StoreCursorTarget(1 << (1 - side), 0);
                if ((value & 3) == 1 - side && ((value >> 8) & 7) == 1) {
                    value = (value >> 2) & 0x3F;
                    if (value != NO_UNIT) {
                        for (i = 0; i < g_targetCellCount; i++) {
                            if (SAME_CELL(&g_cursorCell, &g_targetCells[i])) {
                                g_turn.action = i;
                                GetCellCentre(&g_targetCells[i], &delta);
                                delta.x = g_turn.marks.from.x - delta.x;
                                delta.y = g_turn.marks.from.y - delta.y;
                                delta.z = g_turn.marks.from.z - delta.z;
                                GetSideObject(side)->targetHeading =
                                    VectorAngle(delta.z, delta.x);
                                break;
                            }
                        }
                        if (g_turn.action != -1 && IS_PUSHED(side, PAD_CROSS)) {
                            g_turn.unit->position = g_turn.unit->object->position;
                            g_match.state.movedUnits |= 1 << team->current;
                            UseAction();
                            ClearUnitHighlight();
                            RemoveMarks();
                            ClearCursorTargets();
                            StartBattleAt(&g_targetCells[g_turn.action], side, value);
                            UnmarkCell();
                            QueueBankSfx(g_strategySounds, 10);
                            g_flags |= 0x400000;
                            return;
                        }
                    }
                }
                if (g_turn.action != -1) {
                    HighlightUnit(1 - side, value);
                } else {
                    ClearUnitHighlight();
                }
            }
        }
    } else if (g_turn.state == TURN_ASK_END) {
        if (IS_PUSHED(side, PAD_CROSS)) {
            QueueBankSfx(g_menuSounds, 2);
            g_match.state.actionsLeft = 0;
            UpdateTeamDisplay();
        } else if (IS_PUSHED(side, PAD_SQUARE)) {
            if (g_turn.choices & 2) {
                QueueBankSfx(g_menuSounds, 2);
                OpenSaveMatchScreen(side);
                ReturnToMap();
            }
        } else if (IS_PUSHED(side, PAD_CIRCLE)) {
            if (g_turn.choices & 1) {
                QueueBankSfx(g_menuSounds, 2);
                OpenLoadMatchScreen(side);
                ReturnToMap();
            }
        } else if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ReturnToMap();
        }
    } else if (g_turn.state == TURN_WAIT) {
        StepFighterLoad(side, 1);
        func_8003BF1C();
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ReturnToMap();
        } else if (IS_PUSHED(side, PAD_CROSS) && ((g_turn.choices >> g_turn.action) & 1)) {
            if (!func_800311E8()) {
                g_turn.goal.to = &g_turn.unit->object->position;
                g_turn.goal.pitch = g_cameras[0].view.heading;
            }
            StartWarriorAction();
        }
        info = &g_pieceInfo[g_turn.unit->character];
    } else if (g_turn.state == TURN_CHOOSE) {
        if (!IS_BUSY()) {
            if (IS_PUSHED(side, PAD_TRIANGLE)) {
                if (g_turn.baseAction != 0) {
                    QueueBankSfx(g_menuSounds, 1);
                    g_turn.action = 0;
                    g_turn.baseAction = 0;
                } else {
                    s32 next = NextUnit(team, g_match.state.movedUnits & g_match.state.poweredUnits,
                                        GetBaseCell(&pos, side)
                                            && GetCellUnit(side, &pos) == NO_UNIT);

                    if (next != NO_UNIT && next != team->current) {
                        QueueBankSfx(g_strategySounds, 6);
                        if (next == -1) {
                            g_turn.goal.to = GetBasePosition(side);
                        } else {
                            g_turn.goal.to = &team->units[next].position;
                        }
                        g_turn.action = 0;
                        g_turn.viewTime = 7;
                        ClearGroundCellMarks();
                        ResetCursor();
                        ClearCursorTargets();
                    }
                }
            } else if (IS_PUSHED(side, 0x100)) {
                QueueBankSfx(g_strategySounds, 9);
                ClearUnitHighlight();
                ForgetCharacter();
                g_turn.state = TURN_ASK_END;
                g_turn.choices = 3;
            } else {
                if (g_turn.baseAction != 0) {
                    g_turn.action &= ~g_turn.baseAction;
                    if (g_turn.baseAction == 1) {
                        ClearCursorTargets();
                    }
                } else {
                    g_turn.action = LookUnderCursor(side, team);
                }
                g_turn.choices = 0;
                if (g_turn.action & 1) {
                    g_turn.unit = &team->units[team->current];
                    PositionToCell(&g_turn.unit->position, &pos);
                    if (!((g_match.state.movedUnits >> team->current) & 1)) {
                        if (!SAME_CELL(&pos, g_movePath)) {
                            func_8003F760();
                            g_movePath[0] = pos;
                        }
                        info = &g_pieceInfo[g_turn.unit->character];
                        if (info->movement != 0) {
                            g_turn.choices |= 1;
                        }
                    }
                }
                if (g_turn.action == 1) {

                    if (!((g_match.state.poweredUnits >> team->current) & 1) && RunPower(3)) {
                        g_turn.choices |= 4;
                    }
                    if (g_turn.choices != 0) {
                        HighlightUnit(side, team->current);
                        if (g_turn.shownSide != side
                            || g_turn.shownCharacter != g_turn.unit->character) {
                            g_turn.shownSide = side;
                            g_turn.shownCharacter = g_turn.unit->character;
                            RequestCharacter(side, g_turn.unit->character);
                            StepFighterLoad(side, 0);
                        } else {
                            StepFighterLoad(side, 1);
                        }
                    } else {
                        ClearUnitHighlight();
                    }
                    value = -1;
                    if (IS_PUSHED(side, PAD_CROSS)) {
                        if (g_turn.choices & 1) {
                            value = 0;
                        } else if (g_turn.unit->insaneTurns > 0) {
                            ShowMessage(0x80000018);
                        } else {
                            ShowMessage(0x8000000E);
                        }
                    } else if (IS_PUSHED(side, PAD_SQUARE)) {
                        if (g_turn.choices & 4) {
                            value = 2;
                        } else if (!((g_match.state.poweredUnits >> team->current) & 1)) {
                            ShowMessage(0x80000006);
                        } else if (g_turn.unit->insaneTurns > 0) {
                            ShowMessage(0x80000018);
                        } else {
                            ShowMessage(0x8000000F);
                        }
                    }
                    if (value != -1) {
                        ClearUnitHighlight();
                        g_turn.action = value;
                        StartWarriorAction();
                    }
                } else {
                    ClearUnitHighlight();
                    if (g_turn.action == 2) {
                        if (IS_PUSHED(side, PAD_CROSS)) {
                            QueueBankSfx(g_strategySounds, 16);
                            ClearCursorTargets();
                            g_turn.state = TURN_PICK_NEW;
                        } else if (IS_PUSHED(side, PAD_SQUARE)) {
                            TeamUnit *unit;

                            QueueBankSfx(g_menuSounds, 2);
                            ClearGroundCellMarks();
                            unit = g_match.teams[side].units;
                            for (value = TEAM_UNITS; value != 0; value--, unit++) {
                                if (unit->health > 0) {
                                    PositionToCell(&unit->position, &g_reachedCells[g_reachedCount++]);
                                }
                            }
                            if (g_reachedCount != 0) {
                                g_turn.state = TURN_RECALL;
                                MarkGroundCells();
                            } else {
                                ShowMessage(0x80000010);
                            }
                        }
                    } else if (g_turn.action == 3) {
                        if (IS_PUSHED(side, PAD_CROSS)) {
                            QueueBankSfx(g_menuSounds, 2);
                            g_turn.baseAction = 1;
                        } else if (IS_PUSHED(side, PAD_SQUARE)) {
                            QueueBankSfx(g_menuSounds, 2);
                            g_turn.baseAction = 2;
                        }
                    } else if (g_turn.cursorKind == 1) {
                        if (IS_PUSHED(side, PAD_CROSS) || IS_PUSHED(side, PAD_SQUARE)) {
                            ShowMessage(0x80000011);
                        }
                    }
                }
            }
        }
    } else if (g_turn.state == TURN_MOVE) {
        TrimMovePath(&GetSideObject(side)->position);
        UnmarkCell();
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ClearGroundCellMarks();
            ResetCursor();
            ReturnUnitToMap(side, 0);
            g_turn.viewTime = 7;
            g_turn.goal.to = &g_turn.unit->position;
        } else {
            Object *object = GetSideObject(side);

            PositionToCell(&object->position, &pos);
            if (IS_PUSHED(side, PAD_CROSS)) {
                s32 other = GetCellUnit(1 - side, &pos);

                if (other != NO_UNIT
                    || ((value = GetCellUnit(side, &pos)) != NO_UNIT
                        && value != team->current)) {
                    ShowMessage(0x80000009);
                } else {
                    value = func_8003A648(side, g_turn.unit->character, (CellRef *)&pos);
                    if (value < 0) {
                        ShowMessage(0x80000008);
                    } else if (value > 0) {
                        ShowMessage(0x80000009);
                    } else {
                        ClearGroundCellMarks();
                        object->flags |= 0x400;
                        SendUnitTo(team->current, &object->position);
                        SET_CELL_OWNER(&pos, g_match.state.side, team->current);
                        if (FindAttackCells(&pos)) {
                            CellToPosition(g_targetCells, &g_turn.marks.unk0C);
                            g_turn.goal.to = &g_turn.marks.unk0C;
                            g_turn.viewTime = 7;
                            DestroyInvadedBase(1 - g_match.state.side);
                            g_turn.state = TURN_ATTACK;
                        } else {
                            QueueBankSfx(g_strategySounds, 14);
                            if (!SAME_CELL(g_movePath, &pos)) {
                                UseAction();
                                g_match.state.movedUnits |= 1 << team->current;
                                ReturnUnitToMap(g_match.state.side, 1);
                            } else {
                                ReturnUnitToMap(g_match.state.side, 0);
                            }
                        }
                    }
                }
            } else if ((u32)GetCellDistance((CellRef *)&pos) < NO_DISTANCE) {
                MarkCell(&pos);
            }
        }
    } else if (g_turn.state == TURN_PICK_NEW) {
        UpdateSummonPick(side, team);
    } else if (g_turn.state == TURN_PLACE) {
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ResetCursor();
            ClearUnitHighlight();
            ClearCursorTargets();
            ClearGroundCellMarks();
            g_turn.state = TURN_PICK_NEW;
        } else {
            g_turn.action = -1;
            if (LookUnderCursor(side, team) & 1) {
                g_turn.action = 0;
                HighlightUnit(side, team->current);
                if (IS_PUSHED(side, PAD_CROSS)) {
                    ShowMessage(0x80000012);
                }
            } else {
                ClearUnitHighlight();
                if (IS_PUSHED(side, PAD_CROSS)) {
                    s32 i;

                    value = 0x12;
                    for (i = 0; i < g_reachedCount; i++) {
                        if (SAME_CELL(&g_cursorCell, &g_reachedCells[i])) {
                            GET_CELL_OWNER(&g_cursorCell, &owner, &unit);
                            unit = func_8003A648(side, g_summonPick[side + 1],
                                                 (CellRef *)&g_cursorCell);
                            if (unit < 0) {
                                value = 0x16;
                            } else if (owner == -1 && unit <= 0) {
                                unit = AddUnit(&g_reachedCells[i], side,
                                                     g_summonPick[side + 1]);
                                if (unit < 0) {
                                    value = 0x13;
                                } else {
                                    QueueBankSfx(g_strategySounds, 14);
                                    team->aur -=
                                        g_characters[g_summonPick[side + 1]].unk3E;
                                    g_match.teams[g_match.state.side]
                                        .totals[TOTAL_WARRIORS]++;
                                    ClearGroundCellMarks();
                                    ReturnToMap();
                                    value = -1;
                                    func_8003F760();
                                    g_movePath[0] = g_cursorCell;
                                    info = &g_pieceInfo[g_summonPick[side + 1]];
                                    team->current = unit;
                                    g_turn.unit = &team->units[team->current];
                                    g_turn.goal.to = &g_turn.unit->position;
                                    g_turn.viewTime = 7;
                                }
                            }
                            break;
                        }
                    }
                    if (value != -1) {
                        ShowMessage(value | 0x80000000);
                    }
                }
            }
        }
    } else if (g_turn.state == TURN_RECALL) {
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ClearGroundCellMarks();
            ReturnToMap();
        } else if (LookUnderCursor(side, team) & 1) {
            HighlightUnit(side, team->current);
            if (IS_PUSHED(side, PAD_CROSS)) {
                /* The compiler makes one test of the two only when they are written this way. */
                if ((team->units + team->current)->overloadTurns != 0
                    || (team->units + team->current)->insaneTurns != 0) {
                    ShowMessage(0x80000014);
                } else {
                    g_retireAnswer = -1;
                    AskQuestion(100, 0, &g_retireAnswer);
                    g_turn.state = TURN_ASK_RECALL;
                }
            }
        } else {
            ClearUnitHighlight();
            if (IS_PUSHED(side, PAD_CROSS)) {
                ShowMessage(0x80000015);
            }
        }
    } else if (g_turn.state == TURN_ASK_RECALL) {
        if (g_retireAnswer == 0) {
            g_turn.unit = &team->units[team->current];
            RetireUnit(side, team->current);
            ClearGroundCellMarks();
            ReturnToMap();
            g_turn.goal.to = GetBasePosition(side);
            g_turn.viewTime = 7;
        } else if (g_retireAnswer == 1) {
            g_turn.state = TURN_RECALL;
        } else {
            HighlightUnit(side, team->current);
        }
    }
done:
    if (g_turn.goal.to != NULL) {
        View view;

        mapView->pitch = D_800C5DA4[mapView->pitchStep];
        mapView->distance = VIEW_DISTANCE(mapView);
        mapView->height = VIEW_HEIGHT(mapView);
        view.to = *g_turn.goal.to;
        view.unk00 = g_turn.goal.height;
        view.heading = g_turn.goal.pitch;
        view.unk04 = 0;
        view.screen = 0;
        view.from.x = g_turn.goal.distance;
        func_80031220(&view, g_turn.viewTime);
    }
    if (buttons != -1) {
        g_playerButtons[g_match.state.side] = buttons;
        g_lastPlayerButtons[g_match.state.side] = lastButtons;
    }
    FindReachableCells((s32)info);
}
