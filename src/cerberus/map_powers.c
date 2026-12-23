#include "common.h"
#include "settings.h"
#include "computer_fighter.h"
#include "camera.h"
#include "map_board.h"
#include "weapons.h"
#include "scene_load.h"
#include "question.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "map_powers.h"
#include "message_box.h"
#include "pickups.h"
#include "music_and_relocate.h"
#include "settings_changes.h"
#include "draw_2d.h"
#include "character_select.h"
#include "scene.h"
#include "lighting.h"
#include "ui_common.h"
#include "message_screens.h"
#include "u_80083BBC.h"
#include "computer_player.h"
#include "sdk.h"
#include "map_hud.h"
#include "menu_screen.h"

s8 g_promptAnswer; /* the answer to a question: -1 none yet, 0 yes, 1 no */

/* The line that asks for a target, and the cost under it. */
typedef struct {
    s32 text;
    s32 cost;
} PowerPrompt;

FILE_STATIC PowerPrompt g_powerPrompt;
TeamUnit *g_targetUnit;


/* Each part of a colour halved. */
#define HALF_COLOUR(colour)                                                   \
    ((((colour) >> 16 & 0xFF) >> 1) << 16 | (((colour) >> 8 & 0xFF) >> 1) << 8 |                \
     ((colour) & 0xFF) >> 1)

/* Changes the health of a piece. It may lose the piece or stop at its most. */
static __inline__ void ChangeHealth(s32 side, s32 index, s32 amount)
{
    TeamUnit *unit = &g_match.teams[side].units[index];

    unit->health += amount;
    if (unit->health <= 0) {
        KillUnit(unit, side, index, 1);
    } else if (unit->health > unit->maxHealth) {
        unit->health = unit->maxHealth;
    }
}

/* Whose piece stands on a cell: 1 the player's own, -1 the opponent's, 0 none. */
static __inline__ s32 GetRelation(MapPos *pos)
{
    s32 side;
    s32 unit;

    GET_CELL_OWNER(pos, &side, &unit);
    if ((u32)side < 2) {
        s32 relation = -1;

        if (g_powerUse.side == side) {
            relation = 1;
        }
        return relation;
    }
    return 0;
}

/* Fires the weapon that shows the power of the current warrior. */
static __inline__ void FirePower(void)
{
    Object *object = GetSideObject(g_match.state.side);
    Weapon *weapon = ((WarriorData *)object->data)->side->unkB0[0];

    if (weapon != NULL) {
        WeaponSlot slot;

        slot.key = 0;
        slot.weapon = weapon;
        slot.unk08 = 0;
        slot.target = NULL;
        slot.unk10 = 0;
        FireWeaponShots(object, object, &slot);
        g_powerUse.reversed = 0;
    }
}

/* Puts an object at the last frame of its animation. */
#define START_AT_END(object)                                                  \
    do {                                                                      \
        s32 *place_ = (object)->unkA4.array;                                  \
        if ((s32)place_ & 1) {                                                \
            place_ = &(object)->unkA4.value;                                  \
        } else {                                                              \
            place_++;                                                         \
        }                                                                     \
        *place_ = (*place_ & 0xFFF) | ((((Anim *)(object)->animData)->frameCount - 1) << 19); \
    } while (0)

/* The same, but the shot runs backwards from its last frame. */
static __inline__ void FirePowerBack(void)
{
    Object *object = GetSideObject(g_match.state.side);
    Weapon *weapon = ((WarriorData *)object->data)->side->unkB0[0];

    if (weapon != NULL) {
        WeaponSlot slot;

        slot.key = 0;
        slot.weapon = weapon;
        slot.unk08 = 0;
        slot.target = NULL;
        slot.unk10 = 0;
        object = FireWeaponShots(object, object, &slot);
        g_powerUse.reversed = 1;
        object->animSpeed = -object->animSpeed;
        START_AT_END(object);
    }
}

/* Takes away the cell of a side when a piece of the opponent stands on it. */
static __inline__ void LoseHome(s32 side)
{
    Base *home = &g_match.teams[side].base;

    if (home->pos.x != -1 && GetCellUnit(1 - side, &home->pos) != NO_UNIT) {
        Object *object;

        MoveCameraTo(NULL, 30);
        object = SpawnCellMarker(&home->pos, 11);
        if (object != NULL) {
            object->flags |= 0x800000;
        }
        QueueBankSfx(g_strategySounds, 21);
        home->pos.x = -1;
        ShowMessage(0x80000032);
        if (home->object != NULL) {
            home->object->nodeFlags |= NODE_DELETE;
            home->object = NULL;
        }
    }
}

void DestroyInvadedBase(s32 side)
{
    LoseHome(side);
}

/* The cell of the map where the side starts from, when it has one. */
static __inline__ s8 GetHomeCell(s32 side, MapPos *pos)
{
    MapPos *from = &g_match.teams[side].base.pos;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

s8 GetBaseCell(MapPos *pos, s32 side)
{
    MapPos *from = &g_teams[side].base.pos;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

__inline__ Vec3 *GetBasePosition(s32 side)
{
    MapPos pos;

    if (GetHomeCell(side, &pos)) {
        CellToPosition(&pos, &g_basePosition);
        return &g_basePosition;
    }
    return NULL;
}

s32 AddUnit(MapPos *pos, s32 side, s32 character)
{
    s32 owner;
    s32 holder;
    Team *team;
    TeamUnit *unit;
    s32 index;

    if (pos != NULL) {
        if (!IsCellOnMap(pos)) {
            return -1;
        }
        GET_CELL_OWNER(pos, &owner, &holder);
        if (owner != -1) {
            return -1;
        }
    }
    team = &g_match.teams[side];
    unit = team->units;
    index = 0;
    while (unit->health > 0) {
        if (unit->object != NULL) {
            index++;
        }
        unit++;
    }
    if (index >= TEAM_UNITS) {
        return -1;
    }
    unit->health = unit->maxHealth = g_characters[character].maxHealth;
    unit->energy = unit->maxEnergy = g_characters[character].maxEnergy;
    index = unit - team->units;
    unit->character = character;
    unit->heading = side << 11;
    unit->overloadTurns = 0;
    unit->insaneTurns = 0;
    unit->bias = RandomUnitBias();
    if (pos == NULL) {
        unit->object = NULL;
    } else {
        s32 numbers[20];
        s32 count;
        s32 used;
        s32 i;
        TeamUnit *other;

        SET_CELL_OWNER(pos, side, index);
        GetCellCentre(pos, &unit->position);
        g_match.state.movedUnits &= ~(1 << index);
        g_match.state.poweredUnits &= ~(1 << index);
        used = 0;
        for (i = 0, other = team->units; i < TEAM_UNITS; i++, other++) {
            if (other != unit && other->health > 0 && other->character == character) {
                used |= 1 << other->number;
            }
        }
        for (i = 0, other = g_match.teams[1 - side].units; i < TEAM_UNITS; i++, other++) {
            if (other->health > 0 && other->character == character) {
                used |= 1 << other->number;
            }
        }
        count = 0;
        for (i = 0; i < 20; i++) {
            s32 bit = 1 << i;

            if (!(used & bit)) {
                numbers[count++] = i;
            }
        }
        unit->number = numbers[(u32)NextRandom() % count];
        SpawnUnitObject(unit, side);
    }
    return index;
}

void SetBattleEntries(s32 side, MapPos *center) /* Name guessed. */
{
    s8 names[8];
    s32 values[8];
    MapPos other;
    s32 n;

    for (n = 0; n < 2; n++) {
        Team *team = &g_match.teams[side];
        PieceEntry *entry = g_sidePieces[side];
        s8 *name = names;
        s32 *value = values;
        s32 i;

        entry->unit = team->current;
        PositionToCell(&team->units[team->current].position, &entry->pos);
        *name++ = team->units[team->current].character;
        *value++ = g_unitNames[(team->units + team->current)->character]
                             [(team->units + team->current)->number];
        entry++;
        for (i = 0; i < 6; i++) {
            other.x = center->x + g_neighbourSteps[i].x;
            other.y = center->y + g_neighbourSteps[i].y;
            if (IsCellOnMap(&other) && AreCellsAdjacent(center, (CellRef *)&other)) {
                s32 unit = GetCellUnit(side, &other);

                if (unit != NO_UNIT && unit != team->current) {
                    entry->unit = unit;
                    PositionToCell(&team->units[unit].position, &entry->pos);
                    *name++ = team->units[unit].character;
                    *value++ = g_unitNames[team->units[unit].character][team->units[unit].number];
                    entry++;
                }
            }
        }
        *name = -1;
        entry->unit = -1;
        if (center == &g_battleCell) {
            SetSelectableCharacters(side, names, values);
        }
        side = 1 - side;
    }
}

s8 CheckBaseVictory(s32 side)
{
    LoseHome(1 - side);
    if (IsTeamWiped(1 - side) && g_match.teams[1 - side].base.pos.x == -1) {
        DeclareWinner(side);
        return 1;
    }
    return 0;
}

void LoadMatch(SavedMatch *slots, s32 index)
{
    SavedMatch *saved = &slots[index];
    s32 i;

    g_match.state = saved->state;
    for (i = 0; i < 2; i++) {
        *(TeamHeader *)&g_match.teams[i] = saved->teams[i].header;
        *(UnitList *)g_match.teams[i].units = *(UnitList *)saved->teams[i].units;
        FillData((u8 *)&g_match.teams[i].units[TEAM_UNITS], 0, 0x200);
    }
    g_levelId = GetScenarioId();
    ResetSceneLoad();
    g_settings.unk03 = g_match.state.mapNumber;
    if (g_match.state.side < 0) {
        if (g_levelId == 211) {
            g_flags2 |= 0x600000;
        } else {
            g_flags |= 0x210040;
            g_flags2 |= 0x60000;
        }
        if (!(g_flags & 0x8000)) {
            g_flags2 |= 0x4000000;
        }
    } else {
        g_flags = (g_flags | 0x4010040) & ~0x200000;
    }
    g_flags &= ~0xC;
    if (g_match.state.mapNumber >= 4) {
        g_settings.unk00 = g_match.state.mapNumber - 4;
        g_flags |= 4;
    } else if (g_match.state.mapNumber > 0) {
        g_settings.unk00 = g_match.state.mapNumber - 1;
        g_flags |= 8;
    }
    ReturnToMap();
}

void SaveMatch(SavedMatch *slots, s32 index)
{
    SavedMatch *slot = &slots[index];
    s32 i;

    slot->state = g_match.state;
    for (i = 0; i < 2; i++) {
        slot->teams[i].header = *(TeamHeader *)&g_match.teams[i];
        *(UnitList *)slot->teams[i].units = *(UnitList *)g_match.teams[i].units;
    }
    if (g_flags2 & 0x440000) {
        slot->state.side = -1;
    }
}

void GetSaveLabels(SaveLabel *labels, SavedMatch *slots)
{
    s32 i;

    for (i = 0; i < 4; i++, labels++, slots++) {
        if (slots->state.unk04 != 0) {
            labels->unk04 = slots->state.mapNumber;
            labels->unk00 = slots->state.unk04;
            if (slots->state.side < 0) {
                labels->round = -1;
            } else {
                labels->round = ((slots->state.turn - 1) >> 1) + 1;
            }
        } else {
            labels->unk00 = -1;
        }
    }
}

/* The results of a match in strategy mode, for the side that has won. True when they are over. */
static __inline__ s32 GetSideColour(s32 side)
{
    return side != 0 ? 0x3C3C80 : 0x803C3C;
}

/* The results of a match in strategy mode, for the side that has won. True when they are over. */
static __inline__ s32 AtLeastOne(s32 width)
{
    if (width == 0) {
        width = 1;
    }
    return width;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/map_powers", ShowMatchResults);
#else
/* What is left: allWidth and nowWidth have each other's register (29 words), because
 * nowWidth has the higher priority here. Tried: other declarations, do-while around each group of
 * statements (alone and in pairs), clamps as inline functions, sums in two steps, other widths of
 * the two, one of them sharing a variable, the bars drawn by an inline function. A loop around the
 * second division puts the loads after it in the right place, but moves more registers. */
/* The results of a matchin strategy mode, for the side that has won. True when they are over. */
s32 ShowMatchResults(s32 side)
{
    char text[40];
    s32 i;
    s32 j;
    s32 time;
    s32 value; /* y, then the brightness, then an index into ranks */
    s32 x;     /* also a count of pieces and the size of the picture */
    s32 start;
    s32 row;

    if ((g_flags & 0x6000) || GetCameraWait()) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        Base *home = &g_teams[i].base;

        if (!IsTeamWiped(i) || home->pos.x != -1) {
            break;
        }
    }
    if (i == 2) {
        DrawShadowedText(XY(160, 120), "Tie Match", 1, g_fontSheets);
        if (++g_results.time >= 90) {
            DrawContinuePrompt(120);
            g_results.time = 90;
            if ((NEWLY_HELD(0) & 0x40) || (NEWLY_HELD(1) & 0x40)) {
                g_results.time = 0;
                g_flags2 |= 0x100000;
                return 1;
            }
        }
        return 0;
    }
    if (g_results.time == 0) {
        s32 score;
        s32 points;

        OpenMusic(0, 4, side, &g_mapMusic);
        g_mapMusic.flags |= 1;
        StopMusic();
        StartMusic(&g_mapMusic);
        for (j = 0; j < 3; j++) {
            g_results.largest[j] = g_teams[0].totals[j];
            if (g_results.largest[j] < g_teams[1].totals[j]) {
                g_results.largest[j] = g_teams[1].totals[j];
            }
        }
        for (i = 0; i < 2; i++) {
            TeamUnit *unit;

            x = 0;
            unit = g_teams[i].units;
            for (j = 0; j < TEAM_UNITS; j++, unit++) {
                if (unit->health > 0) {
                    x++;
                }
            }
            g_results.totals[i][TOTAL_WARRIORS] = x;
            g_results.totals[i][TOTAL_AUR] = g_teams[i].aur;
            g_results.totals[i][TOTAL_KILLS] = g_teams[i].totals[TOTAL_KILLS];
        }
        points = g_results.totals[side][TOTAL_WARRIORS];
        if (points >= 10) {
            points = 100;
        } else {
            points *= 10;
        }
        score = points;
        points = g_results.totals[side][TOTAL_AUR];
        if (points >= 1000) {
            points = 100;
        } else {
            points /= 10;
        }
        score += points;
        points = g_teams[side].totals[TOTAL_KILLS];
        if (points >= 10) {
            points = 100;
        } else {
            points *= 10;
        }
        score += points;
        if (g_mapSetup->sides[side].home.x != -1 && g_teams[side].base.pos.x == -1) {
            score -= 50;
        }
        if (score == 300 && g_results.totals[side][TOTAL_WARRIORS] !=
                                g_teams[side].totals[TOTAL_WARRIORS]) {
            score = 299;
        }
        g_results.score = score;
        g_results.step = 1;
        InitPingPong(&g_results.pulse, 7, 0x30003, 0xFF007F);
    }
    time = g_results.time += g_results.step;
    if (time < 30) {
        x = 0x1000 - (time << 11) / 30;
        ScaleLighting(x, x);
    } else {
        ScaleLighting(0x800, 0x800);
    }
    DrawScreenHeading(side, time, -8);
    value = 68;
    for (j = 0; j < 3; j++, value += 44) {
        start = g_results.starts[j];
        if (time >= start) {
            if (time < start + 15) {
                x = (time - start) * 310 / 15 - 150;
            } else {
                x = 160;
            }
            DrawShadowedText(POSITION(x, value - 1), g_results.titles[j], 9, g_fontSheets);
            start += 15;
            if (time >= start) {
                row = value + 12;
                for (i = 0; i < 2; i++, row += 12) {
                    s32 now;
                    s32 all;
                    s32 allWidth;
                    s32 nowWidth;
                    u32 colour;

                    DrawShadowedText(XY(100, row - 1), GetSideName(i), 10, g_fontSheets);
                    all = g_teams[i].totals[j];
                    now = g_results.totals[i][j];
                    if (g_results.largest[j] != 0) {
                        allWidth = all * 100 / g_results.largest[j];
                        nowWidth = now * 100 / g_results.largest[j];
                        if (time < start + 30) {
                            nowWidth = nowWidth * (time - start) / 30;
                            allWidth = allWidth * (time - start) / 30;
                            all = all * (time - start) / 30;
                            now = now * (time - start) / 30;
                        }
                        if (nowWidth == 0) {
                            nowWidth = 1;
                        }
                        if (allWidth == 0) {
                            allWidth = 1;
                        }
                    } else {
                        nowWidth = 1;
                        allWidth = 1;
                    }
                    DrawRect(XY(109, row - 1), POSITION(allWidth, 10), 0x1000, 0);
                    colour = 0x3C3C80;
                    if (i == 0) {
                        colour = 0x803C3C;
                    }
                    DrawRect(XY(110, row - 2), POSITION(allWidth, 10), 0x1000,
                                  HALF_COLOUR(colour));
                    DrawRect(XY(110, row - 2), POSITION(nowWidth, 10), 0x1000, colour);
                    if (j != 2) {
                        sprintf(text, g_fractionFormat, now, all);
                    } else {
                        sprintf(text, g_numberFormat, all);
                    }
                    DrawShadowedText(POSITION(allWidth + 120, row - 1), text, 8, g_fontSheets);
                }
            } else {
                row = value + 16;
                for (i = 0; i < 2; i++, row += 12) {
                    /* BUG: start has been moved on already, so the names stay off the screen. */
                    x = (time - start) * 250 / 15 - 150;
                    DrawShadowedText(POSITION(x, row - 1), GetSideName(i), 10, g_fontSheets);
                }
            }
        }
    }
    if (time >= 166) {
        struct {
            s32 score; /* up to this one */
            char *name;
        } ranks[19] = {
            { 0, g_pyrrhicText },
            { 39, g_shoddyText },
            { 69, g_meagerText },
            { 99, "PASSABLE" },
            { 119, "DIGNIFIED" },
            { 139, "IMPOSING" },
            { 154, g_augustText },
            { 169, "DAZZLING" },
            { 184, "OUTSTANDING" },
            { 199, g_superbText },
            { 214, "BRILLIANT" },
            { 229, g_exaltedText },
            { 244, "EXCELLENT" },
            { 259, "SPLENDID" },
            { 274, "MOSCHOPS" },
            { 289, "MAJESTIC" },
            { 294, "MAGNIFICENT" },
            { 299, "FANTASTIC" },
            { 300, "FLAWLESS" },
        };
        x = 160;
        if (time < 180) {
            x = (time - 165) * 320 / 15 - 160;
        } else {
            value = StepPingPong(&g_results.pulse);
            g_drawColor = GREY(value);
        }
        for (value = 0; value < sizeof(ranks) / sizeof(ranks[0]); value++) {
            if (ranks[value].score >= g_results.score) {
                break;
            }
        }
        sprintf(text, "%s VICTORY", ranks[value].name);
        DrawShadowedText(POSITION(x, 196), text, 9, g_fontSheets);
        g_drawColor = 0;
    }
    if (time > 186) {
        if (IsMusicStopped()) {
            StartMusic(&g_sceneMusic);
            g_mapMusic.type = -1;
        }
        g_results.time = 187;
        DrawContinuePrompt(120);
        if ((NEWLY_HELD(0) & 0x40) || (NEWLY_HELD(1) & 0x40)) {
            if (g_mapMusic.type != -1 && !IsMusicStopped()) {
                StopMusic();
                StartMusic(&g_sceneMusic);
            }
            g_results.time = 0;
            if (g_flags & (4 << (1 - side))) {
                FreeSceneObjects();
                UnloadFighters();
                if (g_settings.levels[g_match.state.mapNumber] < g_match.state.unk04 - 200) {
                    g_settings.levels[g_match.state.mapNumber] = g_match.state.unk04 - 200;
                }
                UpdateUnlockedLevels();
                if (GetScenarioId() == 211) {
                    g_flags2 |= 0x680000;
                } else {
                    g_flags2 |= 0x40C0000;
                }
            } else {
                g_flags2 |= 0x100000;
            }
            return 1;
        }
    } else if ((g_playerButtons[0] & 0x40) || (g_playerButtons[1] & 0x40)) {
        if (g_results.step < 4) {
            g_results.step++;
        }
    }
    return 0;
}
#endif

/* Starts the turn of a side: picks its piece and where the view goes, and lights the pieces that
 * can act. When the turn before was the side's last action, its pieces count down what holds them. */
void BeginTurn(ViewGoal *goal)
{
    Team *team;
    TeamUnit *unit;
    s32 i;

    g_turn.cursorSide = 2;
    D_800DE94C = g_match.state.side;
    UnmarkCell();
    ClearGroundCellMarks();
    team = &g_match.teams[g_match.state.side];
    if (team->current == TEAM_UNITS) {
        D_8011BF0C[0] = NULL;
        if (g_match.state.actionsLeft != 0) {
            goal->to = GetBasePosition(g_match.state.side);
        }
    } else {
        D_8011BF0C[0] = &team->units[team->current];
        if (g_match.state.actionsLeft != 0) {
            goal->to = &D_8011BF0C[0]->position;
        }
    }
    if (!(g_flags & (4 << g_match.state.side)) || g_match.state.turn == 0) {
        Team *own = team;
        MapView *view;
        s32 distance;

        if (g_match.state.turn == 0 && g_flags & (4 << g_match.state.side)) {
            team = &g_match.teams[1 - g_match.state.side];
        }
        SelectLivingUnit(team);
        if (team->current == TEAM_UNITS) {
            if (goal->to == NULL) {
                goal->to = GetBasePosition(g_match.state.side);
            }
        } else {
            D_8011BF0C[0] = &team->units[team->current];
            if (goal->to == NULL) {
                goal->to = &D_8011BF0C[0]->position;
            }
        }
        view = (MapView *)func_8003C714(g_match.state.side);
        team = own;
        if (g_flags & 2) {
            distance = view->distanceStep * (20 << 12) + (40 << 12);
        } else {
            distance = view->distanceStep * (20 << 12) + (20 << 12);
        }
        goal->distance = distance;
        view->distance = distance;
        goal->pitch = D_800C5DA4[view->pitchStep] & 0xFFF;
        goal->height = view->heightStep == 2 ? 0x400 : view->heightStep == 1 ? 0x200 : 0x155;
        g_turn.unk0C = goal->to->y;
    } else {
        g_turn.unk0C = g_cameras[0].view.to.y;
    }
    g_turn.phase = -1;
    unit = g_match.teams[1 - g_match.state.side].units;
    for (i = TEAM_UNITS; i != 0; i--, unit++) {
        if (unit->health > 0 && unit->object != NULL) {
            unit->object->nodeFlags |= NODE_RELIGHT;
            unit->object->flags &= ~0x100000;
        }
    }
    if (g_match.state.actionsLeft != 0) {
        unit = team->units;
        for (i = 0; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && unit->object != NULL) {
                if (!((g_match.state.movedUnits >> i) & 1) || !((g_match.state.poweredUnits >> i) & 1)) {
                    unit->object->flags &= ~0x100000;
                    unit->object->nodeFlags |= NODE_RELIGHT;
                } else {
                    unit->object->flags |= 0x100000;
                    unit->object->red = unit->object->green =
                        unit->object->blue = 0x3F;
                }
            }
        }
        ShowSources();
        ShowEffects();
        ReturnToMap();
    } else {
        s32 index;
        s32 first;
        s32 second;

        g_turn.phase = -4;
        first = -1;
        second = -1;
        unit = team->units;
        for (i = 0; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0) {
                s32 turns;

                if (unit->object != NULL) {
                    unit->object->nodeFlags |= NODE_RELIGHT;
                    unit->object->flags &= ~0x100000;
                }
                turns = unit->overloadTurns;
                if (turns != 0) {
                    turns--;
                    if (turns == 0) {
                        turns = -1;
                        if (first == -1) {
                            first = i;
                        }
                    }
                    unit->overloadTurns = turns;
                }
                turns = unit->insaneTurns;
                if (turns != 0) {
                    turns--;
                    if (turns == 0) {
                        turns = -1;
                    } else if (second == -1) {
                        second = i;
                    }
                    unit->insaneTurns = turns;
                }
            }
            UpdateStatusMarks(unit, g_match.state.side, i);
        }
        if (first != -1) {
            index = first;
        } else if (second != -1) {
            index = second;
        } else {
            index = -1;
        }
        if (index != -1) {
            D_8011BF0C[0] = &team->units[team->current = index];
            goal->to = &D_8011BF0C[0]->position;
        }
        g_match.state.movedUnits = 0;
        g_match.state.poweredUnits = 0;
        ReturnToMap();
        g_match.state.actionsLeft = 3;
        g_match.state.turn++;
        ApplyTurnEffects();
    }
}

s8 FindSummonCells(s32 side)
{
    Base *place = &g_match.teams[side].base;

    g_targetCellCount = 0;
    if (place->pos.x != -1) {
        MapPos *home = &place->pos;
        s32 i;

        if (IsCellOnMap(home) && GetCellUnit(side, home) == NO_UNIT &&
            GetCellUnit(1 - side, home) == NO_UNIT) {
            g_targetCells[g_targetCellCount++] = *home;
        }
        for (i = 0; i < 6; i++) {
            MapPos pos;

            pos.x = home->x + g_neighbourSteps[i].x;
            pos.y = home->y + g_neighbourSteps[i].y;
            if (IsCellOnMap(&pos) && GetCellUnit(side, &pos) == NO_UNIT &&
                GetCellUnit(1 - side, &pos) == NO_UNIT) {
                g_targetCells[g_targetCellCount++] = pos;
            }
        }
    }
    return g_targetCellCount > 0;
}

void ChangeCellHealth(MapPos *pos, s32 amount, s32 around)
{
    s32 side;
    s32 unit;

    if (amount != 0) {
        GET_CELL_OWNER(pos, &side, &unit);
        if (side != -1) {
            ChangeHealth(side, unit, amount);
        }
    }
    if (around != 0) {
        s32 i;

        for (i = 0; i < 6; i++) {
            MapPos other;
            MapPos home;

            other.x = pos->x + g_neighbourSteps[i].x;
            other.y = pos->y + g_neighbourSteps[i].y;
            if (IsCellOnMap(&other)) {
                GET_CELL_OWNER(&other, &side, &unit);
                if (side != -1 && (around >= 0 || !GetBaseCell(&home, side) ||
                                   home.x != other.x || home.y != other.y)) {
                    ChangeHealth(side, unit, around);
                }
            }
        }
    }
}

__inline__ s32 IsBaseCell(MapPos *pos)
{
    MapPos other;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (GetBaseCell(&other, i) != 0 && other.x == pos->x && other.y == pos->y) {
            return 1;
        }
    }
    return 0;
}

s32 GetCellRefusal(CellRef *to, PieceInfo *info, s32 a)
{
    s32 text = -1;

    if (GetRelation((MapPos *)to) != 0) {
        text = 3;
    } else if (IsBaseCell((MapPos *)to)) {
        text = 0;
    } else if (GetBarrierTurns(to, a)) {
        text = 1;
    } else if (info->terrain[MAP_CELL(to)->terrain].effect == 7) {
        text = 22;
    }
    return text;
}

s32 MadnessPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        s32 side;
        s32 unit;

        GET_CELL_OWNER(pos, &side, &unit);
        if ((g_match.teams[side].units + unit)->insaneTurns != 0) {
            REFUSE_POWER(25);
            return 0;
        }
        return g_powerUse.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        TeamUnit *unit = &g_match.teams[1 - g_match.state.side].units[g_powerUse.unit];

        unit->insaneTurns = 4;
        if (g_madnessMarks[1 - g_match.state.side][g_powerUse.unit] == NULL) {
            g_madnessMarks[1 - g_match.state.side][g_powerUse.unit] = SpawnCellMarker(pos, 9);
        }
        SET_POWER_TEXT(53);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 TeleportPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
            g_powerAnim.position = D_8011BF0C[0]->position;
            FirePower();
        } else if (g_powerUse.frame == 1) {
            Object *object;

            SET_CELL_OWNER(&g_powerUse.pos, -1, -1);
            SET_CELL_OWNER(pos, g_match.state.side,
                           g_match.teams[g_match.state.side].current);
            GetCellCentre(pos, &D_8011BF0C[0]->position);
            D_8011BF0C[0]->object->position = D_8011BF0C[0]->position;
            D_8011BF0C[0]->object->nodeFlags |= 0x40;
            object = GetSideObject(g_match.state.side);
            if (object != NULL) {
                object->position = D_8011BF0C[0]->position;
                object->ground = NULL;
                SnapToGround(object);
            }
            MoveStatusMarks(D_8011BF0C[0]->object, g_match.state.side,
                          g_match.teams[g_match.state.side].current);
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 DestructPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        MapPos home;
        s32 i;

        if (!(g_flags & (4 << g_match.state.side))) {
            SET_POWER_TEXT(-67);
        }
        g_targetCellCount = 0;
        if ((pos->x == g_powerUse.pos.x && pos->y == g_powerUse.pos.y) ||
            GetCellRefusal((CellRef *)pos, g_powerUse.info, -1) <= 0) {
            if (!GetBaseCell(&home, 1 - g_match.state.side)) {
                home.x = g_map->width + 1;
            }
            for (i = 0; i < 6; i++) {
                MapPos other;

                other.x = pos->x + g_neighbourSteps[i].x;
                other.y = pos->y + g_neighbourSteps[i].y;
                if (IsCellOnMap(&other) && (home.x != other.x || home.y != other.y) &&
                    GetRelation(&other) != 0) {
                    g_targetCells[g_targetCellCount++] = other;
                }
            }
        }
        return g_powerUse.cost->range | (250 << 16);
    }
    if (event == POWER_USE) {
        ChangeCellHealth(&g_powerUse.pos, 0, -250);
        KillUnit(D_8011BF0C[0], g_match.state.side,
                      g_match.teams[g_match.state.side].current, 0);
        SET_POWER_TEXT(72);
        return 0;
    }
    if (event == POWER_SHOW) {
        switch (g_powerAnim.time) {
        case 0x1000:
            return 1;
        case -1:
            GetSideObject(g_match.state.side)->nodeFlags |= NODE_HIDDEN;
            FirePower();
            break;
        }
    }
    return 0;
}

s32 BlastPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | (150 << 16);
    }
    if (event == POWER_USE) {
        s32 text;

        ChangeCellHealth(pos, -150, 0);
        text = D_8011BF0C[0]->character == 3 ? 55 : 64;
        SET_POWER_TEXT(text);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 OverloadPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        TeamUnit *unit = &g_match.teams[g_match.state.side].units[g_powerUse.unit];

        if (unit->overloadTurns != 0) {
            KillUnit(unit, g_match.state.side, g_powerUse.unit, 1);
            SET_POWER_TEXT(61);
            return 0;
        }
        unit->overloadTurns = 3;
        unit->maxHealth = (unit->maxHealth * 3 + 1) / 2;
        unit->maxEnergy = (unit->maxEnergy * 3 + 1) / 2;
        unit->health = unit->maxHealth;
        unit->energy = unit->maxEnergy;
        g_overloadMarks[g_match.state.side][g_powerUse.unit] = SpawnCellMarker(pos, 10);
        SET_POWER_TEXT(56);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 BarrierPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        s32 text;

        AddBarrier(pos, D_8011BF0C[0]->character);
        text = D_8011BF0C[0]->character == 5 ? 57 : 65;
        SET_POWER_TEXT(text);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 DrainPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | (250 << 16);
    }
    if (event == POWER_USE) {
        s32 health;
        s32 unit;

        GET_CELL_OWNER(pos, &health, &unit);
        if (health != -1) {
            health = g_match.teams[health].units[unit].health;
            if (health > 250) {
                health = 250;
            }
            ChangeCellHealth(&g_powerUse.pos, health, 0);
        }
        ChangeCellHealth(pos, -250, 0);
        SET_POWER_TEXT(60);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerAnim.time == 0x1000) {
            g_powerAnim.position = D_8011BF0C[0]->position;
            FirePowerBack();
        } else if (g_powerAnim.time == 0) {
            return 1;
        }
    }
    return 0;
}

s32 SpawnPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        if (g_powerUse.pos.x == pos->x && g_powerUse.pos.y == pos->y) {
            s32 side;
            s32 count;
            s32 i;
            TeamUnit *unit;

            GET_CELL_OWNER(&g_powerUse.pos, &side, &count);
            count = 0;
            for (i = 0, unit = g_match.teams[side].units; i < TEAM_UNITS; i++, unit++) {
                if (unit->health > 0 && unit->object != NULL) {
                    count++;
                }
            }
            if (count == TEAM_UNITS) {
                SET_POWER_TEXT(19);
                return 0;
            }
            g_targetCellCount = 0;
            for (i = 0; i < 6; i++) {
                MapPos other;

                other.x = g_powerUse.pos.x + g_neighbourSteps[i].x;
                other.y = g_powerUse.pos.y + g_neighbourSteps[i].y;
                if (IsCellOnMap(&other) &&
                    GetCellRefusal((CellRef *)&other, g_powerUse.info, -1) <= 0) {
                    g_targetCells[g_targetCellCount++] = other;
                }
            }
            if (g_targetCellCount == 0) {
                SET_POWER_TEXT(13);
                return 0;
            }
            return g_powerUse.cost->range | 0x10000;
        }
        return 0;
    }
    if (event == POWER_USE) {
        if (g_powerUse.step > 0) {
            DestroyInvadedBase(1 - g_match.state.side);
            SET_POWER_TEXT(63);
            return 0;
        }
        SET_POWER_TEXT(62);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerUse.step > 0) {
            if (g_powerUse.frame == 1) {
                if (AddUnit(&g_targetCells[g_powerUse.step - 1], g_match.state.side,
                                  D_8011BF0C[0]->character) != -1) {
                    g_match.teams[g_match.state.side].totals[TOTAL_WARRIORS]++;
                }
            } else if (g_powerAnim.time == 0x1000) {
                return 1;
            }
        } else if (g_powerUse.step < 0) {
            if (++g_powerUse.frame == 15) {
                return 1;
            }
        } else {
            if (g_powerAnim.time == -1) {
                FirePower();
            } else if (g_powerAnim.time == 0x1000) {
                s32 chance = (u32)NextRandom() % 100;

                if (chance < 25 || (chance < 50 && MAP_CELL(&g_powerUse.pos)->terrain == 9)) {
                    chance = (u32)NextRandom() % g_targetCellCount;

                    g_powerUse.frame = 0;
                    g_powerAnim.time = 0;
                    g_powerUse.step = chance + 1;
                    CellToPosition(&g_targetCells[chance], &g_powerAnim.position);
                    FirePower();
                    func_800442D8(D_8011BF0C[0]->object,
                                  ((WarriorData *)GetSideObject(g_match.state.side)->data)
                                      ->side->unkB0[0]);
                } else {
                    g_powerUse.step = -1;
                    g_powerUse.frame = 0;
                    func_800443A4(D_8011BF0C[0]->object,
                                  ((WarriorData *)GetSideObject(g_match.state.side)->data)
                                      ->side->unkB0[0]);
                }
            }
        }
    }
    return 0;
}

/* The power that pushes the opponent's pieces next to a cell one cell away from it. A piece on its
 * home cell, or with something behind it, stays. */
s32 PushPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        g_targetCellCount = 0;
        if ((pos->x == g_powerUse.pos.x && pos->y == g_powerUse.pos.y) ||
            GetCellRefusal((CellRef *)pos, g_powerUse.info, -1) <= 0) {
            s32 i;
            MapPos other;
            MapPos home;

            if (!GetBaseCell(&home, 1 - g_match.state.side)) {
                home.x = g_map->width + 1;
            }
            for (i = 0; i < 6; i++) {
                other.x = pos->x + g_neighbourSteps[i].x;
                other.y = pos->y + g_neighbourSteps[i].y;
                if (IsCellOnMap(&other) && (home.x != other.x || home.y != other.y) &&
                    GetRelation(&other) < 0) {
                    MapPos next;

                    next.x = other.x + (other.x - pos->x);
                    next.y = other.y + (other.y - pos->y);
                    if (IsCellOnMap(&next)) {
                        s32 side;
                        s32 index;
                        TeamUnit *unit;

                        GET_CELL_OWNER(&other, &side, &index);
                        unit = &g_match.teams[side].units[index];
                        if (GetCellRefusal((CellRef *)&next, &g_pieceInfo[unit->character],
                                          unit->character) <= 0) {
                            g_targetCells[g_targetCellCount++] = other;
                        }
                    }
                }
            }
        }
        return g_powerUse.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        DestroyInvadedBase(g_match.state.side);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerUse.frame == 1) {
            s32 i;
            MapPos other;
            MapPos home;

            if (!GetBaseCell(&home, 1 - g_match.state.side)) {
                home.x = g_map->width + 1;
            }
            for (i = 0; i < 6; i++) {
                other.x = g_powerUse.pos.x + g_neighbourSteps[i].x;
                other.y = g_powerUse.pos.y + g_neighbourSteps[i].y;
                if (IsCellOnMap(&other) && (home.x != other.x || home.y != other.y)) {
                    s32 moved = GetCellUnit(1 - g_match.state.side, &other);

                    if (moved != NO_UNIT) {
                        CellRef next;

                        next.x = other.x + (other.x - g_powerUse.pos.x);
                        next.y = other.y + (other.y - g_powerUse.pos.y);
                        if (IsCellOnMap((MapPos *)&next)) {
                            s32 side;
                            s32 index;
                            TeamUnit *unit;

                            GET_CELL_OWNER(&other, &side, &index);
                            unit = &g_match.teams[side].units[index];
                            if (GetCellRefusal(&next, &g_pieceInfo[unit->character],
                                              unit->character) <= 0) {
                                SET_CELL_OWNER(&other, -1, -1);
                                SET_CELL_OWNER(&next, 1 - g_match.state.side, moved);
                                GetCellCentre((MapPos *)&next, &unit->position);
                                unit->object->position = unit->position;
                                unit->object->nodeFlags |= NODE_RELIGHT;
                                MoveStatusMarks(unit->object, 1 - g_match.state.side, moved);
                            }
                        }
                    }
                }
            }
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 TransportDropPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        SET_POWER_TEXT(66);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
            g_powerAnim.position =
                g_match.teams[g_match.state.side].units[g_powerUse.unit].object->position;
            FirePower();
        } else if (g_powerUse.frame == 1) {
            TeamUnit *unit = &g_match.teams[g_match.state.side].units[g_powerUse.unit];
            MapPos from;

            PositionToCell(&unit->position, &from);
            SET_CELL_OWNER(&from, -1, -1);
            SET_CELL_OWNER(pos, g_match.state.side, g_powerUse.unit);
            GetCellCentre(pos, &unit->position);
            unit->object->position = unit->position;
            unit->object->nodeFlags |= 0x40;
            if (unit == D_8011BF0C[0]) {
                Object *object = GetSideObject(g_match.state.side);

                if (object != NULL) {
                    object->position = D_8011BF0C[0]->position;
                    object->ground = NULL;
                    SnapToGround(object);
                }
            }
            MoveStatusMarks(unit->object, g_match.state.side, g_powerUse.unit);
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 HealPower(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return g_powerUse.cost->range | (250 << 16);
    }
    if (event == POWER_USE) {
        TeamUnit *unit;

        ChangeCellHealth(pos, 250, 0);
        unit = &g_match.teams[g_match.state.side].units[g_powerUse.unit];
        if (unit->insaneTurns > 0) {
            s32 mask = ~(1 << g_powerUse.unit);

            g_match.state.movedUnits &= mask;
            g_match.state.poweredUnits &= mask;
            unit->object->nodeFlags |= 0x40;
            unit->insaneTurns = 0;
            UpdateStatusMarks(unit, g_match.state.side, g_powerUse.unit);
        }
        SET_POWER_TEXT(59);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (g_powerAnim.time == -1) {
            FirePower();
        } else if (g_powerAnim.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 PowerRangeStep(MapPos *from, MapPos *to, s32 range)
{
    if (to == NULL) {
        return 0;
    }
    if (from == to || CountCellSteps(to, &g_powerUse.pos) <= range) {
        if (MAP_CELL(to)->distance == NO_DISTANCE) {
            g_reachedCells[g_reachedCount++] = *to;
        }
        return 0x1000;
    }
    return NO_DISTANCE;
}

__inline__ PowerCost *BeginPowerUse(s32 side, TeamUnit *unit)
{
    g_powerUse.index = 0;
    g_powerUse.side = side;
    g_powerUse.info = &g_pieceInfo[unit->character];
    g_powerUse.cost = &g_powerUse.info->special;
    PositionToCell(&unit->position, &g_powerUse.pos);
    g_powerUse.unit = NO_UNIT;
    g_powerUse.power = &g_powers[unit->character][g_powerUse.index];
    return g_powerUse.cost;
}

s8 CheckPowerTarget(MapPos *pos)
{
    s32 text;

    g_powerUse.text = NO_TEXT;
    switch (g_powerUse.power->target) {
    case 2:
        if (GetRelation(pos) <= 0) {
            g_powerUse.text = 4;
        }
        break;
    case 1:
        if (GetRelation(pos) >= 0) {
            g_powerUse.text = 5;
        } else if (IsBaseCell(pos)) {
            g_powerUse.text = 0;
        }
        break;
    case 3:
        text = GetCellRefusal((CellRef *)pos, g_powerUse.info, -1);
        if (text >= 0) {
            g_powerUse.text = text;
        }
        break;
    }
    return g_powerUse.text == NO_TEXT;
}

__inline__ s32 TryPowerOnCell(MapPos *pos, s32 *cost)
{
    if (CheckPowerTarget(pos)) {
        s32 result;

        g_targetCellCount = -1;
        result = g_powerUse.power->handler(POWER_CHECK, pos);
        if (g_targetCellCount != 0) {
            if (cost != NULL) {
                *cost = g_powerUse.cost->cost;
                if (pos != NULL && g_powerUse.cost->costPerStep != 0) {
                    *cost += g_powerUse.cost->costPerStep *
                             CountCellSteps(pos, (CellRef *)&g_powerUse.pos);
                }
                if (*cost > g_match.teams[g_powerUse.side].aur) {
                    return 0;
                }
            }
            return result;
        }
    }
    return 0;
}

#ifndef NON_MATCHING
INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80018FC4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80018FD0);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80018FDC);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80018FE8);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80018FF4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019000);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_8001900C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019018);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019024);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019030);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_8001903C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019048);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019054);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_80019060);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/map_powers", D_800190F8);
#endif

/* Steps through the use of a special power: 3 asks whether the side can pay for it, 1 starts it,
 * and any other step goes on with it. Returns 1 while it goes on, 2 when the player said no and 3
 * when the power has all its targets. */
s32 StepPowerUse(s32 step)
{
    Team *team = &g_match.teams[g_match.state.side];
    MapPos *pos;
    s32 target;
    s32 cost;
    s32 cell;
    s32 answer; /* first the distance from the piece, then whether the cell will do */

    if (step == 3) {
        PieceInfo *info = &g_pieceInfo[D_8011BF0C[0]->character];
        s32 price;
        s32 aur;

        g_powerUse.info = info;
        g_powerUse.cost = &info->special;
        g_powerUse.power = g_powers[D_8011BF0C[0]->character];
        price = info->special.cost;
        aur = team->aur;
        if (g_powerUse.power->target != 2 ? aur < price + info->special.costPerStep : aur < price) {
            return 0;
        }
        return 1;
    }
    if (step == 1) {
        g_promptAnswer = -1;
        BeginPowerUse(g_match.state.side, D_8011BF0C[0]);
        g_powerUse.target = g_powerUse.power->target;
        SpreadCellDistances(&g_powerUse.pos, (u32 (*)())PowerRangeStep,
                      D_8011BF0C[0]->character != 12 ? (s16)g_powerUse.cost->range : 1);
        g_powerPrompt.text = g_powerPromptTexts[g_powerUse.target];
        g_powerPrompt.cost = 0;
        return 1;
    }
    if (g_powerUse.power->target == 0) {
        return 3;
    }
    if (g_powerUse.target == 1) {
        target = 1 - g_match.state.side;
    } else if (g_powerUse.target == 2) {
        target = g_match.state.side;
    } else {
        target = -1;
    }
    pos = &g_cursorCell;
    if (target != -1) {
        cell = StoreCursorTarget(1 << target, target == g_match.state.side);
        if ((cell >> 8 & 7) == 1) {
            g_targetUnit = &g_match.teams[cell & 3].units[cell >> 2 & 0x3F];
            if ((cell & 3) == target) {
                g_powerUse.unit = cell >> 2 & 0x3F;
            }
        }
    } else if (g_powerUse.target == 3) {
        MoveCursor();
    } else {
        pos = NULL;
    }
    cost = g_powerUse.cost->cost;
    if (pos != NULL && IsCellOnMap(pos) && g_powerUse.cost->costPerStep != 0) {
        cost += g_powerUse.cost->costPerStep * CountCellSteps(pos, &g_powerUse.pos);
    }
    if (g_promptAnswer != 0) {
        if (g_promptAnswer == 1) {
            return 2;
        }
        if (g_promptAnswer != -1 || !(g_playerButtons[g_match.state.side] & 0x40) ||
            (g_lastPlayerButtons[g_match.state.side] & 0x40) || (pos != NULL && !IsCellOnMap(pos))) {
            goto show;
        }
        answer = CountCellSteps(&g_cursorCell, &g_powerUse.pos);
        if (g_powerUse.power[1].target == 0 ? (s16)g_powerUse.cost->range < answer : answer >= 2) {
            g_powerUse.text = 12;
            answer = 0;
        } else {
            answer = TryPowerOnCell(&g_cursorCell, NULL);
        }
        if (g_powerUse.text < 0) {
            AskQuestion(-g_powerUse.text, 0, &g_promptAnswer);
            goto show;
        }
        if (answer == 0 && g_powerUse.text != NO_TEXT) {
            ShowMessage(g_powerUse.text | 0x80000000);
            goto show;
        }
        if (team->aur < cost) {
            ShowMessage(0x80000006);
            goto show;
        }
        QueueBankSfx(g_strategySounds, 8);
    }
    g_powerUse.index++;
    g_powerUse.power++;
    if (g_powerUse.power->target == 0) {
        team->aur -= cost;
        g_powerPrompt.cost = 0;
        g_powerPrompt.text = 0;
        QueueBankSfx(g_strategySounds, 8);
        if (pos == NULL) {
            pos = &g_powerUse.pos;
        }
        GetCellCentre(pos, &g_powerAnim.position);
        ClearGroundCellMarks();
        UnmarkCell();
        ClearCursorTargets();
        g_powerAnim.time = -1;
        g_powerUse.frame = 0;
        g_powerUse.step = 0;
        g_powerUse.power[-1].handler(POWER_SHOW, &g_cursorCell);
        return 1;
    }
    ClearGroundCellMarks();
    SpreadCellDistances(&g_powerUse.pos, (u32 (*)())PowerRangeStep, (s16)g_powerUse.cost->range);
    MarkGroundCells();
    g_powerUse.target = g_powerUse.power->target;
show:
    g_powerPrompt.text = g_powerPromptTexts[g_powerUse.target];
    sprintf(g_costText, g_costFormat, cost);
    g_powerPrompt.cost = (s32)g_costText;
    return 1;
}

s32 GetPowerPrompt(s32 *out)
{
    out[0] = g_powerPrompt.text;
    out[1] = g_powerPrompt.cost;
    return g_powerUse.target;
}

s32 RunPower(s32 arg)
{
    s32 result;

    g_targetUnit = NULL;
    result = StepPowerUse(arg);
    if (result == 3) {
        if (g_powerAnim.time != 0x2000) {
            result = 1;
            if (g_powerUse.reversed == 0) {
                if (g_powerAnim.time >= 0x1000) {
                    g_powerAnim.time = 0x1000;
                } else if (g_powerAnim.time >= 0x800) {
                    g_powerUse.frame++;
                } else if (g_powerAnim.time == 0) {
                    g_powerAnim.time = 1;
                }
            } else {
                if (g_powerAnim.time <= 0) {
                    g_powerAnim.time = 0;
                } else if (g_powerAnim.time == 0x1000) {
                    g_powerAnim.time = 0xFFF;
                }
            }
            if (g_powerUse.power[-1].handler(POWER_SHOW, &g_cursorCell) != 0) {
                g_powerAnim.time = 0x2000;
            }
        }
    } else if (result == 2 || (arg != 0 && (g_playerButtons[g_match.state.side] & 0x10) &&
                               !(g_lastPlayerButtons[g_match.state.side] & 0x10))) {
        result = 2;
    }
    if (result == 3) {
        g_powerUse.text = -1;
        g_powerUse.power[-1].handler(POWER_USE, &g_cursorCell);
        if (g_powerUse.text != -1) {
            ShowMessage(g_powerUse.text | 0x80000000);
            MoveCameraTo(NULL, 0x1E);
        }
    }
    return result;
}

s32 TransportPickPower(s32 player)
{
    s32 buttons = 0;

    if (player == 0) {
        buttons = g_powerUse.cost->range | 0x10000;
    }
    return buttons;
}

void ShowPowerModel(s32 index)
{
    Object *model = g_shownModels[index];

    if (model != NULL) {
        model->nodeFlags &= ~1;
    }
}

void HidePowerModel(s32 index)
{
    Object *model = g_shownModels[index];

    if (model != NULL) {
        model->nodeFlags |= 1;
    }
}
