#include "common.h"
#include "u_8002F7F4.h"
#include "u_8003A648.h"
#include "u_800539F8.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_8006CA3C.h"
#include "u_8006F3AC.h"
#include "u_80071BFC.h"
#include "ground_marks.h"
#include "u_80079138.h"
#include "message_box.h"
#include "u_80082498.h"
#include "u_8008E254.h"
#include "u_80099C40.h"

s8 D_800DDDBC;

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
    QueueBankSfx(D_800DE9B0, 12);
    g_hudFlashFrames = 7;
    D_8011C1C8.state.highlight--;
}

/* The side is not looking at the panel of a character any more. */
static __inline__ void ForgetCharacter(void)
{
    if (D_8011BE5C.unk04 != -1) {
        func_8005904C(D_8011BE5C.unk04);
    }
    D_8011BE5C.unk04 = D_8011BE5C.unk05 = -1;
}

/* Takes the marks around a piece away (func_8006C1E8) and stops their sound. */
static __inline__ void RemoveMarks(void)
{
    s32 i;

    if (D_800DE914 != 0) {
        for (i = 0; i < D_800DE914; i++) {
            if (D_8011BE5C.marks.objects[i] != NULL) {
                D_8011BE5C.marks.objects[i]->nodeFlags |= NODE_DELETE;
                D_8011BE5C.marks.objects[i] = NULL;
            }
        }
        if (D_8011BE5C.markSound != -1) {
            StopSfx(D_800DE9B0, 15, D_8011BE5C.markSound);
            D_8011BE5C.markSound = -1;
        }
    }
}

/* Waits for a button before the first turn. */
static __inline__ s8 IsMatchStarted(s32 player)
{
    if (D_8011BE5C.state == TURN_CHOOSE) {
        D_8011BE5C.state = TURN_MOVE;
    } else {
        if (g_flags & (4 << player)) {
            player = 1 - player;
        }
        if (IS_PUSHED(player, PAD_CROSS)) {
            QueueBankSfx(g_menuSounds, 2);
            D_8011BE5C.state = TURN_CHOOSE;
        }
    }
    return D_8011BE5C.state != TURN_MOVE;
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
        if (unit->health > 0 && unit->unk01 == -1) {
            if (unit == D_8011BE5C.unit) {
                func_8003DF18(unit, D_8011C1C8.state.side, i, 1);
                func_80082498(0x80000034);
            } else {
                D_8011BE5C.unit = unit;
                D_8011BE5C.goal.to = &unit->position;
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

    if (func_8006EBF4(team, info)) {
        return 1;
    }
    for (i = 0, unit = team->units; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0 && unit->unk02 == -1) {
            if (IS_BUSY()) {
                return 1;
            }
            unit->unk02 = 0;
            func_80077E70(unit, D_8011C1C8.state.side, i);
            func_80082498(0x80000036);
            break;
        }
    }
    if (i < TEAM_UNITS) {
        for (; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && unit->unk02 == -1) {
                D_8011BE5C.goal.to = &team->units[i].position;
                break;
            }
        }
    }
    return i < TEAM_UNITS;
}

/* Finds what is under the cursor. Returns 1 for a piece of the side, 2 for its home. */
static __inline__ s32 LookUnderCursor(s32 side, Team *team)
{
    s32 result = func_8003CC64(-1, 0);
    s32 owner = result & 3;
    s32 index = (result >> 2) & 0x3F;
    s32 kind = (result >> 8) & 7;
    s32 home = (result >> 11) & 3;

    D_8011BE5C.unk08 = owner;
    D_8011BE5C.unk09 = index;
    D_8011BE5C.unk0A = kind;
    D_8011BE5C.unk0B = home;
    result = 0;
    if (D_8011BE5C.unk08 == side) {
        team->current = D_8011BE5C.unk09;
        result = D_8011BE5C.unk0A == 1;
    } else {
        team->current = NO_UNIT;
    }
    if (D_8011BE5C.unk0B == side) {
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
void func_8006F3AC(void)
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

    /* Nobody gets to see the buttons while a message is shown (func_80082498). */
    if (g_flags & 0x20000000) {
        buttons = g_playerButtons[D_8011C1C8.state.side];
        lastButtons = g_lastPlayerButtons[D_8011C1C8.state.side];
        g_playerButtons[D_8011C1C8.state.side] = g_lastPlayerButtons[D_8011C1C8.state.side] = 0;
    } else {
        buttons = -1;
    }
    func_8003DA60();
    side = D_8011C1C8.state.side;
    team = &D_8011C1C8.teams[side];
    info = NULL;
    mapView = (MapView *)func_8003C714(side);
    D_8011BE5C.goal.to = NULL;
    D_8011BE5C.goal.height = VIEW_HEIGHT(mapView);
    D_8011BE5C.goal.distance = VIEW_DISTANCE(mapView);
    D_8011BE5C.goal.pitch = D_800C5DA4[mapView->pitchStep] & 0xFFF;
    D_8011BE5C.viewTime = -3;
    if (D_8011BE5C.unk03 < 0) {
        if (!IS_BUSY() && D_8011BE5C.unk03 == -1) {
            D_8011BE5C.unk03 = 0;
            if (func_8007992C(0) || func_8007992C(1)) {
                goto done;
            }
        }
        if (D_8011BE5C.unk03 == -4) {
            QueueBankSfx(D_800DE9B0, 2);
            if (D_8011C1C8.state.unk02 == 1) {
                D_8011BE5C.unk03 = -5;
            } else {
                D_8011BE5C.unk03 = -3;
            }
            goto done;
        } else if (D_8011BE5C.unk03 == -5) {
            if (!IS_BUSY() && IsMatchStarted(side)) {
                D_8011BE5C.unk03 = -3;
                if (g_flags & (4 << D_8011C1C8.state.side)) {
                    D_8011BE5C.goal.to =
                        &D_8011C1C8.teams[D_8011C1C8.state.side].units[0].position;
                    D_8011BE5C.viewTime = 30;
                }
            }
            goto done;
        } else if (D_8011BE5C.unk03 == -3) {
            if (!EndPowers(team)) {
                D_8011BE5C.unk03 = -2;
            }
            goto done;
        } else if (D_8011BE5C.unk03 == -2) {
            if (!EndLostTurns(team, &info)) {
                D_8011BE5C.unk03 = -1;
            }
            goto done;
        }
    }
    PulseGroundCellMarks();
    if (D_8011BE5C.unk07 != 0) {
        func_8006E454();
        if (D_8011BE5C.unk07 != 0) {
            goto done;
        }
    }
    if (D_8011BE5C.state == TURN_START || D_8011C1C8.state.highlight == 0) {
        D_8011BDFE[0][3] = D_8011BE12[0][3] = 0;
        D_8011BDFE[1][3] = D_8011BE12[1][3] = 0;
        if (!IS_BUSY()) {
            if (D_8011C1C8.state.highlight == 0) {
                g_hudFlashFrames = 0;
                D_8011C1C8.state.side = 1 - D_8011C1C8.state.side;
            }
            func_8007ACEC(&D_8011BE5C.goal);
            func_8003CCF0();
        }
    } else if (IS_PUSHED(side, PAD_CIRCLE) && D_8011BE5C.state != TURN_ASK_END) {
        if (!IS_BUSY()) {
            s32 character;

            if (D_8011BE5C.state == TURN_CHOOSE) {
                ForgetCharacter();
            }
            character = -1;
            if (D_8011BE5C.state == TURN_PICK_NEW || D_8011BE5C.state == TURN_PLACE) {
                character = D_8011BEE4[side + 1];
            } else if (D_8011BE5C.state == TURN_POWER) {
                if (D_800DE98C != NULL) {
                    character = D_800DE98C->character;
                }
            } else if (D_8011BE5C.unk0A & 1) {
                character = D_8011C1C8.teams[D_8011BE5C.unk08].units[D_8011BE5C.unk09].character;
            }
            /* The match needs this copy of the end of RemoveMarks written out. */
            if (D_8011BE5C.markSound != -1) {
                StopSfx(D_800DE9B0, 15, D_8011BE5C.markSound);
                D_8011BE5C.markSound = -1;
            }
            StartPictureChoice(side, character | 0x80000000);
        }
    } else if (D_8011BE5C.state == TURN_POWER) {
        func_8003BF1C();
        value = D_8011BE5C.unk01 != -1 ? D_8011BE5C.unk01 : func_8007E9D8(2);
        if (value == 2 || value == 3) {
            func_8003E158();
            ClearGroundCellMarks();
            if (value == 3) {
                if (IS_BUSY()) {
                    if (D_8011BE5C.unk01 == -1) {
                        D_8011BE5C.unk01 = value;
                    }
                } else {
                    UseAction();
                    D_8011C1C8.state.second |= 1 << team->current;
                    func_8003F524(side, 1);
                    func_8007992C(D_8011C1C8.state.side);
                    func_8007992C(1 - D_8011C1C8.state.side);
                }
            } else {
                QueueBankSfx(g_menuSounds, 1);
                func_8003F524(side, 0);
            }
            func_8003CCF0();
            if (!IS_BUSY() && D_8011BE5C.unit != NULL) {
                D_8011BE5C.goal.to = &D_8011BE5C.unit->position;
                D_8011BE5C.viewTime = 7;
            }
        }
    } else if (D_8011BE5C.state == TURN_ATTACK) {
        func_8003BF1C();
        func_8006C1E8();
        if ((g_flags & (4 << side)) || !IS_BUSY()) {
            if (IS_PUSHED(side, PAD_TRIANGLE)) {
                QueueBankSfx(g_menuSounds, 1);
                if (!SAME_CELL(D_8011D670, &D_8011D670[D_800DE90C])) {
                    D_8011C1C8.state.first |= 1 << team->current;
                    UseAction();
                }
                func_8003F524(D_8011C1C8.state.side, 1);
                func_8003E158();
                RemoveMarks();
                if (D_8011BE5C.unit != NULL) {
                    D_8011BE5C.goal.to = &D_8011BE5C.unit->position;
                    D_8011BE5C.viewTime = 7;
                }
            } else {
                s32 i;

                D_8011BE5C.unk01 = -1;
                value = func_8003CC64(1 << (1 - side), 0);
                if ((value & 3) == 1 - side && ((value >> 8) & 7) == 1) {
                    value = (value >> 2) & 0x3F;
                    if (value != NO_UNIT) {
                        for (i = 0; i < D_800DE914; i++) {
                            if (SAME_CELL(&D_800DE8CC, &D_80123E3C[i])) {
                                D_8011BE5C.unk01 = i;
                                func_8003A700(&D_80123E3C[i], &delta);
                                delta.x = D_8011BE5C.marks.from.x - delta.x;
                                delta.y = D_8011BE5C.marks.from.y - delta.y;
                                delta.z = D_8011BE5C.marks.from.z - delta.z;
                                func_800572CC(side)->targetHeading =
                                    VectorAngle(delta.z, delta.x);
                                break;
                            }
                        }
                        if (D_8011BE5C.unk01 != -1 && IS_PUSHED(side, PAD_CROSS)) {
                            D_8011BE5C.unit->position = D_8011BE5C.unit->object->position;
                            D_8011C1C8.state.first |= 1 << team->current;
                            UseAction();
                            func_8003E158();
                            RemoveMarks();
                            func_8003CCF0();
                            func_8003EAFC(&D_80123E3C[D_8011BE5C.unk01], side, value);
                            func_8003DE30();
                            QueueBankSfx(D_800DE9B0, 10);
                            g_flags |= 0x400000;
                            return;
                        }
                    }
                }
                if (D_8011BE5C.unk01 != -1) {
                    func_8003E210(1 - side, value);
                } else {
                    func_8003E158();
                }
            }
        }
    } else if (D_8011BE5C.state == TURN_ASK_END) {
        if (IS_PUSHED(side, PAD_CROSS)) {
            QueueBankSfx(g_menuSounds, 2);
            D_8011C1C8.state.highlight = 0;
            func_8003F3FC();
        } else if (IS_PUSHED(side, PAD_SQUARE)) {
            if (D_8011BE5C.unk02 & 2) {
                QueueBankSfx(g_menuSounds, 2);
                func_80095CDC(side);
                func_8003E0E8();
            }
        } else if (IS_PUSHED(side, PAD_CIRCLE)) {
            if (D_8011BE5C.unk02 & 1) {
                QueueBankSfx(g_menuSounds, 2);
                func_80095C98(side);
                func_8003E0E8();
            }
        } else if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            func_8003E0E8();
        }
    } else if (D_8011BE5C.state == TURN_WAIT) {
        func_80058DD8(side, 1);
        func_8003BF1C();
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            func_8003E0E8();
        } else if (IS_PUSHED(side, PAD_CROSS) && ((D_8011BE5C.unk02 >> D_8011BE5C.unk01) & 1)) {
            if (!func_800311E8()) {
                D_8011BE5C.goal.to = &D_8011BE5C.unit->object->position;
                D_8011BE5C.goal.pitch = g_cameras[0].view.heading;
            }
            func_8006E454();
        }
        info = &D_800DE980[D_8011BE5C.unit->character];
    } else if (D_8011BE5C.state == TURN_CHOOSE) {
        if (!IS_BUSY()) {
            if (IS_PUSHED(side, PAD_TRIANGLE)) {
                if (D_8011BE5C.unk06 != 0) {
                    QueueBankSfx(g_menuSounds, 1);
                    D_8011BE5C.unk01 = 0;
                    D_8011BE5C.unk06 = 0;
                } else {
                    s32 next = NextUnit(team, D_8011C1C8.state.first & D_8011C1C8.state.second,
                                        func_80079224(&pos, side)
                                            && func_8003CBEC(side, &pos) == NO_UNIT);

                    if (next != NO_UNIT && next != team->current) {
                        QueueBankSfx(D_800DE9B0, 6);
                        if (next == -1) {
                            D_8011BE5C.goal.to = func_80079284(side);
                        } else {
                            D_8011BE5C.goal.to = &team->units[next].position;
                        }
                        D_8011BE5C.unk01 = 0;
                        D_8011BE5C.viewTime = 7;
                        ClearGroundCellMarks();
                        func_8003CD1C();
                        func_8003CCF0();
                    }
                }
            } else if (IS_PUSHED(side, 0x100)) {
                QueueBankSfx(D_800DE9B0, 9);
                func_8003E158();
                ForgetCharacter();
                D_8011BE5C.state = TURN_ASK_END;
                D_8011BE5C.unk02 = 3;
            } else {
                if (D_8011BE5C.unk06 != 0) {
                    D_8011BE5C.unk01 &= ~D_8011BE5C.unk06;
                    if (D_8011BE5C.unk06 == 1) {
                        func_8003CCF0();
                    }
                } else {
                    D_8011BE5C.unk01 = LookUnderCursor(side, team);
                }
                D_8011BE5C.unk02 = 0;
                if (D_8011BE5C.unk01 & 1) {
                    D_8011BE5C.unit = &team->units[team->current];
                    func_8003C8F4(&D_8011BE5C.unit->position, &pos);
                    if (!((D_8011C1C8.state.first >> team->current) & 1)) {
                        if (!SAME_CELL(&pos, D_8011D670)) {
                            func_8003F760();
                            D_8011D670[0] = pos;
                        }
                        info = &D_800DE980[D_8011BE5C.unit->character];
                        if (info->power != 0) {
                            D_8011BE5C.unk02 |= 1;
                        }
                    }
                }
                if (D_8011BE5C.unk01 == 1) {

                    if (!((D_8011C1C8.state.second >> team->current) & 1) && func_8007E9D8(3)) {
                        D_8011BE5C.unk02 |= 4;
                    }
                    if (D_8011BE5C.unk02 != 0) {
                        func_8003E210(side, team->current);
                        if (D_8011BE5C.unk04 != side
                            || D_8011BE5C.unk05 != D_8011BE5C.unit->character) {
                            D_8011BE5C.unk04 = side;
                            D_8011BE5C.unk05 = D_8011BE5C.unit->character;
                            func_800572F0(side, D_8011BE5C.unit->character);
                            func_80058DD8(side, 0);
                        } else {
                            func_80058DD8(side, 1);
                        }
                    } else {
                        func_8003E158();
                    }
                    value = -1;
                    if (IS_PUSHED(side, PAD_CROSS)) {
                        if (D_8011BE5C.unk02 & 1) {
                            value = 0;
                        } else if (D_8011BE5C.unit->unk02 > 0) {
                            func_80082498(0x80000018);
                        } else {
                            func_80082498(0x8000000E);
                        }
                    } else if (IS_PUSHED(side, PAD_SQUARE)) {
                        if (D_8011BE5C.unk02 & 4) {
                            value = 2;
                        } else if (!((D_8011C1C8.state.second >> team->current) & 1)) {
                            func_80082498(0x80000006);
                        } else if (D_8011BE5C.unit->unk02 > 0) {
                            func_80082498(0x80000018);
                        } else {
                            func_80082498(0x8000000F);
                        }
                    }
                    if (value != -1) {
                        func_8003E158();
                        D_8011BE5C.unk01 = value;
                        func_8006E454();
                    }
                } else {
                    func_8003E158();
                    if (D_8011BE5C.unk01 == 2) {
                        if (IS_PUSHED(side, PAD_CROSS)) {
                            QueueBankSfx(D_800DE9B0, 16);
                            func_8003CCF0();
                            D_8011BE5C.state = TURN_PICK_NEW;
                        } else if (IS_PUSHED(side, PAD_SQUARE)) {
                            TeamUnit *unit;

                            QueueBankSfx(g_menuSounds, 2);
                            ClearGroundCellMarks();
                            unit = D_8011C1C8.teams[side].units;
                            for (value = TEAM_UNITS; value != 0; value--, unit++) {
                                if (unit->health > 0) {
                                    func_8003C8F4(&unit->position, &D_8011CFEC[D_800DE9C4++]);
                                }
                            }
                            if (D_800DE9C4 != 0) {
                                D_8011BE5C.state = TURN_RECALL;
                                MarkGroundCells();
                            } else {
                                func_80082498(0x80000010);
                            }
                        }
                    } else if (D_8011BE5C.unk01 == 3) {
                        if (IS_PUSHED(side, PAD_CROSS)) {
                            QueueBankSfx(g_menuSounds, 2);
                            D_8011BE5C.unk06 = 1;
                        } else if (IS_PUSHED(side, PAD_SQUARE)) {
                            QueueBankSfx(g_menuSounds, 2);
                            D_8011BE5C.unk06 = 2;
                        }
                    } else if (D_8011BE5C.unk0A == 1) {
                        if (IS_PUSHED(side, PAD_CROSS) || IS_PUSHED(side, PAD_SQUARE)) {
                            func_80082498(0x80000011);
                        }
                    }
                }
            }
        }
    } else if (D_8011BE5C.state == TURN_MOVE) {
        func_8003C1AC(&func_800572CC(side)->position);
        func_8003DE30();
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ClearGroundCellMarks();
            func_8003CD1C();
            func_8003F524(side, 0);
            D_8011BE5C.viewTime = 7;
            D_8011BE5C.goal.to = &D_8011BE5C.unit->position;
        } else {
            Object *object = func_800572CC(side);

            func_8003C8F4(&object->position, &pos);
            if (IS_PUSHED(side, PAD_CROSS)) {
                s32 other = func_8003CBEC(1 - side, &pos);

                if (other != NO_UNIT
                    || ((value = func_8003CBEC(side, &pos)) != NO_UNIT
                        && value != team->current)) {
                    func_80082498(0x80000009);
                } else {
                    value = func_8003A648(side, D_8011BE5C.unit->character, (CellRef *)&pos);
                    if (value < 0) {
                        func_80082498(0x80000008);
                    } else if (value > 0) {
                        func_80082498(0x80000009);
                    } else {
                        ClearGroundCellMarks();
                        object->flags |= 0x400;
                        func_8003D438(team->current, &object->position);
                        SET_CELL_OWNER(&pos, D_8011C1C8.state.side, team->current);
                        if (func_8006C3CC(&pos)) {
                            func_8003C4FC(D_80123E3C, &D_8011BE5C.marks.unk0C);
                            D_8011BE5C.goal.to = &D_8011BE5C.marks.unk0C;
                            D_8011BE5C.viewTime = 7;
                            func_80079138(1 - D_8011C1C8.state.side);
                            D_8011BE5C.state = TURN_ATTACK;
                        } else {
                            QueueBankSfx(D_800DE9B0, 14);
                            if (!SAME_CELL(D_8011D670, &pos)) {
                                UseAction();
                                D_8011C1C8.state.first |= 1 << team->current;
                                func_8003F524(D_8011C1C8.state.side, 1);
                            } else {
                                func_8003F524(D_8011C1C8.state.side, 0);
                            }
                        }
                    }
                }
            } else if ((u32)func_8003BF58((CellRef *)&pos) < NO_DISTANCE) {
                func_8003DC94(&pos);
            }
        }
    } else if (D_8011BE5C.state == TURN_PICK_NEW) {
        func_8006CC2C(side, team);
    } else if (D_8011BE5C.state == TURN_PLACE) {
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            func_8003CD1C();
            func_8003E158();
            func_8003CCF0();
            ClearGroundCellMarks();
            D_8011BE5C.state = TURN_PICK_NEW;
        } else {
            D_8011BE5C.unk01 = -1;
            if (LookUnderCursor(side, team) & 1) {
                D_8011BE5C.unk01 = 0;
                func_8003E210(side, team->current);
                if (IS_PUSHED(side, PAD_CROSS)) {
                    func_80082498(0x80000012);
                }
            } else {
                func_8003E158();
                if (IS_PUSHED(side, PAD_CROSS)) {
                    s32 i;

                    value = 0x12;
                    for (i = 0; i < D_800DE9C4; i++) {
                        if (SAME_CELL(&D_800DE8CC, &D_8011CFEC[i])) {
                            GET_CELL_OWNER(&D_800DE8CC, &owner, &unit);
                            unit = func_8003A648(side, D_8011BEE4[side + 1],
                                                 (CellRef *)&D_800DE8CC);
                            if (unit < 0) {
                                value = 0x16;
                            } else if (owner == -1 && unit <= 0) {
                                unit = func_80079318(&D_8011CFEC[i], side,
                                                     D_8011BEE4[side + 1]);
                                if (unit < 0) {
                                    value = 0x13;
                                } else {
                                    QueueBankSfx(D_800DE9B0, 14);
                                    team->unk04 -=
                                        D_800DE8EC[D_8011BEE4[side + 1]].unk3E;
                                    D_8011C1C8.teams[D_8011C1C8.state.side]
                                        .totals[TOTAL_WARRIORS]++;
                                    ClearGroundCellMarks();
                                    func_8003E0E8();
                                    value = -1;
                                    func_8003F760();
                                    D_8011D670[0] = D_800DE8CC;
                                    info = &D_800DE980[D_8011BEE4[side + 1]];
                                    team->current = unit;
                                    D_8011BE5C.unit = &team->units[team->current];
                                    D_8011BE5C.goal.to = &D_8011BE5C.unit->position;
                                    D_8011BE5C.viewTime = 7;
                                }
                            }
                            break;
                        }
                    }
                    if (value != -1) {
                        func_80082498(value | 0x80000000);
                    }
                }
            }
        }
    } else if (D_8011BE5C.state == TURN_RECALL) {
        if (IS_PUSHED(side, PAD_TRIANGLE)) {
            QueueBankSfx(g_menuSounds, 1);
            ClearGroundCellMarks();
            func_8003E0E8();
        } else if (LookUnderCursor(side, team) & 1) {
            func_8003E210(side, team->current);
            if (IS_PUSHED(side, PAD_CROSS)) {
                /* The compiler makes one test of the two only when they are written this way. */
                if ((team->units + team->current)->unk01 != 0
                    || (team->units + team->current)->unk02 != 0) {
                    func_80082498(0x80000014);
                } else {
                    D_800DDDBC = -1;
                    func_80082510(100, 0, &D_800DDDBC);
                    D_8011BE5C.state = TURN_ASK_RECALL;
                }
            }
        } else {
            func_8003E158();
            if (IS_PUSHED(side, PAD_CROSS)) {
                func_80082498(0x80000015);
            }
        }
    } else if (D_8011BE5C.state == TURN_ASK_RECALL) {
        if (D_800DDDBC == 0) {
            D_8011BE5C.unit = &team->units[team->current];
            func_8006F2AC(side, team->current);
            ClearGroundCellMarks();
            func_8003E0E8();
            D_8011BE5C.goal.to = func_80079284(side);
            D_8011BE5C.viewTime = 7;
        } else if (D_800DDDBC == 1) {
            D_8011BE5C.state = TURN_RECALL;
        } else {
            func_8003E210(side, team->current);
        }
    }
done:
    if (D_8011BE5C.goal.to != NULL) {
        View view;

        mapView->pitch = D_800C5DA4[mapView->pitchStep];
        mapView->distance = VIEW_DISTANCE(mapView);
        mapView->height = VIEW_HEIGHT(mapView);
        view.to = *D_8011BE5C.goal.to;
        view.unk00 = D_8011BE5C.goal.height;
        view.heading = D_8011BE5C.goal.pitch;
        view.unk04 = 0;
        view.screen = 0;
        view.from.x = D_8011BE5C.goal.distance;
        func_80031220(&view, D_8011BE5C.viewTime);
    }
    if (buttons != -1) {
        g_playerButtons[D_8011C1C8.state.side] = buttons;
        g_lastPlayerButtons[D_8011C1C8.state.side] = lastButtons;
    }
    func_8003FF34((s32)info);
}
