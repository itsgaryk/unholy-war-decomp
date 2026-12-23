#include "common.h"
#include "settings.h"
#include "u_8002B57C.h"
#include "u_8002F7F4.h"
#include "u_8003A648.h"
#include "u_80040340.h"
#include "u_80038560.h"
#include "u_80087CCC.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "message_box.h"
#include "u_8005944C.h"
#include "u_8009A3DC.h"
#include "u_800837B0.h"
#include "u_80098270.h"
#include "character_select.h"
#include "u_8003427C.h"
#include "u_80038CA0.h"
#include "ui_common.h"
#include "u_80082498.h"
#include "u_80083BBC.h"
#include "u_800A8698.h"
#include "sdk.h"
#include "u_8006CA3C.h"
#include "menu_screen.h"

s8 D_800DE7C4; /* the answer to a question: -1 none yet, 0 yes, 1 no */

/* The line that asks for a target, and the cost under it. */
typedef struct {
    s32 text;
    s32 cost;
} PowerPrompt;

static PowerPrompt D_800DE7C8;
TeamUnit *D_800DE98C;


/* Each part of a colour halved. */
#define HALF_COLOUR(colour)                                                   \
    ((((colour) >> 16 & 0xFF) >> 1) << 16 | (((colour) >> 8 & 0xFF) >> 1) << 8 |                \
     ((colour) & 0xFF) >> 1)

/* Changes the health of a piece. It may lose the piece or stop at its most. */
static __inline__ void ChangeHealth(s32 side, s32 index, s32 amount)
{
    TeamUnit *unit = &D_8011C1C8.teams[side].units[index];

    unit->health += amount;
    if (unit->health <= 0) {
        func_8003DF18(unit, side, index, 1);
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

        if (D_800E090C.side == side) {
            relation = 1;
        }
        return relation;
    }
    return 0;
}

/* Fires the weapon that shows the power of the current warrior. */
static __inline__ void FirePower(void)
{
    Object *object = func_800572CC(D_8011C1C8.state.side);
    Weapon *weapon = ((WarriorData *)object->data)->side->unkB0[0];

    if (weapon != NULL) {
        WeaponSlot slot;

        slot.key = 0;
        slot.weapon = weapon;
        slot.unk08 = 0;
        slot.target = NULL;
        slot.unk10 = 0;
        func_800449C8(object, object, &slot);
        D_800E090C.unk04 = 0;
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
        *place_ = (*place_ & 0xFFF) | ((((Anim *)(object)->unk7C)->frameCount - 1) << 19); \
    } while (0)

/* The same, but the shot runs backwards from its last frame. */
static __inline__ void FirePowerBack(void)
{
    Object *object = func_800572CC(D_8011C1C8.state.side);
    Weapon *weapon = ((WarriorData *)object->data)->side->unkB0[0];

    if (weapon != NULL) {
        WeaponSlot slot;

        slot.key = 0;
        slot.weapon = weapon;
        slot.unk08 = 0;
        slot.target = NULL;
        slot.unk10 = 0;
        object = func_800449C8(object, object, &slot);
        D_800E090C.unk04 = 1;
        object->unk84 = -object->unk84;
        START_AT_END(object);
    }
}

/* Takes away the cell of a side when a piece of the opponent stands on it. */
static __inline__ void LoseHome(s32 side)
{
    Base *home = &D_8011C1C8.teams[side].base;

    if (home->pos.x != -1 && func_8003CBEC(1 - side, &home->pos) != NO_UNIT) {
        Object *object;

        func_80031220(NULL, 30);
        object = func_8003C678(&home->pos, 11);
        if (object != NULL) {
            object->flags |= 0x800000;
        }
        QueueBankSfx(D_800DE9B0, 21);
        home->pos.x = -1;
        func_80082498(0x80000032);
        if (home->object != NULL) {
            home->object->nodeFlags |= NODE_DELETE;
            home->object = NULL;
        }
    }
}

void func_80079138(s32 side)
{
    LoseHome(side);
}

/* The cell of the map where the side starts from, when it has one. */
static __inline__ s8 GetHomeCell(s32 side, MapPos *pos)
{
    MapPos *from = &D_8011C1C8.teams[side].base.pos;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

s8 func_80079224(MapPos *pos, s32 side)
{
    MapPos *from = &D_8011C5B4[side].base.pos;

    if (from->x != -1) {
        *pos = *from;
        return 1;
    }
    return 0;
}

__inline__ Vec3 *func_80079284(s32 side)
{
    MapPos pos;

    if (GetHomeCell(side, &pos)) {
        func_8003C4FC(&pos, &D_800E08EC);
        return &D_800E08EC;
    }
    return NULL;
}

s32 func_80079318(MapPos *pos, s32 side, s32 character)
{
    s32 owner;
    s32 holder;
    Team *team;
    TeamUnit *unit;
    s32 index;

    if (pos != NULL) {
        if (!func_8003D2F4(pos)) {
            return -1;
        }
        GET_CELL_OWNER(pos, &owner, &holder);
        if (owner != -1) {
            return -1;
        }
    }
    team = &D_8011C1C8.teams[side];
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
    unit->health = unit->maxHealth = D_800DE8EC[character].maxHealth;
    unit->energy = unit->maxEnergy = D_800DE8EC[character].maxEnergy;
    index = unit - team->units;
    unit->character = character;
    unit->heading = side << 11;
    unit->overloadTurns = 0;
    unit->insaneTurns = 0;
    unit->unk0E = func_800A8E20();
    if (pos == NULL) {
        unit->object = NULL;
    } else {
        s32 numbers[20];
        s32 count;
        s32 used;
        s32 i;
        TeamUnit *other;

        SET_CELL_OWNER(pos, side, index);
        func_8003A700(pos, &unit->position);
        D_8011C1C8.state.movedUnits &= ~(1 << index);
        D_8011C1C8.state.poweredUnits &= ~(1 << index);
        used = 0;
        for (i = 0, other = team->units; i < TEAM_UNITS; i++, other++) {
            if (other != unit && other->health > 0 && other->character == character) {
                used |= 1 << other->number;
            }
        }
        for (i = 0, other = D_8011C1C8.teams[1 - side].units; i < TEAM_UNITS; i++, other++) {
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
        func_8003ACA0(unit, side);
    }
    return index;
}

void func_800796A8(s32 side, MapPos *center)
{
    s8 names[8];
    s32 values[8];
    MapPos other;
    s32 n;

    for (n = 0; n < 2; n++) {
        Team *team = &D_8011C1C8.teams[side];
        PieceEntry *entry = D_8011DCF4[side];
        s8 *name = names;
        s32 *value = values;
        s32 i;

        entry->unit = team->current;
        func_8003C8F4(&team->units[team->current].position, &entry->pos);
        *name++ = team->units[team->current].character;
        *value++ = D_800C91F0[(team->units + team->current)->character]
                             [(team->units + team->current)->number];
        entry++;
        for (i = 0; i < 6; i++) {
            other.x = center->x + D_800C5F64[i].x;
            other.y = center->y + D_800C5F64[i].y;
            if (func_8003D2F4(&other) && func_8003BD90(center, (CellRef *)&other)) {
                s32 unit = func_8003CBEC(side, &other);

                if (unit != NO_UNIT && unit != team->current) {
                    entry->unit = unit;
                    func_8003C8F4(&team->units[unit].position, &entry->pos);
                    *name++ = team->units[unit].character;
                    *value++ = D_800C91F0[team->units[unit].character][team->units[unit].number];
                    entry++;
                }
            }
        }
        *name = -1;
        entry->unit = -1;
        if (center == &D_800DE924) {
            SetSelectableCharacters(side, names, values);
        }
        side = 1 - side;
    }
}

s8 func_8007992C(s32 side)
{
    LoseHome(1 - side);
    if (func_8003DBEC(1 - side) && D_8011C1C8.teams[1 - side].base.pos.x == -1) {
        func_8003BCD0(side);
        return 1;
    }
    return 0;
}

void func_80079A88(SavedMatch *slots, s32 index)
{
    SavedMatch *saved = &slots[index];
    s32 i;

    D_8011C1C8.state = saved->state;
    for (i = 0; i < 2; i++) {
        *(TeamHeader *)&D_8011C1C8.teams[i] = saved->teams[i].header;
        *(UnitList *)D_8011C1C8.teams[i].units = *(UnitList *)saved->teams[i].units;
        FillData((u8 *)&D_8011C1C8.teams[i].units[TEAM_UNITS], 0, 0x200);
    }
    g_levelId = func_8003C768();
    ResetSceneLoad();
    g_settings.unk03 = D_8011C1C8.state.mapNumber;
    if (D_8011C1C8.state.side < 0) {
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
    if (D_8011C1C8.state.mapNumber >= 4) {
        g_settings.unk00 = D_8011C1C8.state.mapNumber - 4;
        g_flags |= 4;
    } else if (D_8011C1C8.state.mapNumber > 0) {
        g_settings.unk00 = D_8011C1C8.state.mapNumber - 1;
        g_flags |= 8;
    }
    func_8003E0E8();
}

void func_80079D40(SavedMatch *slots, s32 index)
{
    SavedMatch *slot = &slots[index];
    s32 i;

    slot->state = D_8011C1C8.state;
    for (i = 0; i < 2; i++) {
        slot->teams[i].header = *(TeamHeader *)&D_8011C1C8.teams[i];
        *(UnitList *)slot->teams[i].units = *(UnitList *)D_8011C1C8.teams[i].units;
    }
    if (g_flags2 & 0x440000) {
        slot->state.side = -1;
    }
}

void func_80079E78(SaveLabel *labels, SavedMatch *slots)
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
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80079138", func_80079F08);
#else
/* What is left: allWidth and nowWidth have each other's register (29 words), because
 * nowWidth has the higher priority here. Tried: other declarations, do-while around each group of
 * statements (alone and in pairs), clamps as inline functions, sums in two steps, other widths of
 * the two, one of them sharing a variable, the bars drawn by an inline function. A loop around the
 * second division puts the loads after it in the right place, but moves more registers. */
/* The results of a matchin strategy mode, for the side that has won. True when they are over. */
s32 func_80079F08(s32 side)
{
    char text[40];
    s32 i;
    s32 j;
    s32 time;
    s32 value; /* y, then the brightness, then an index into ranks */
    s32 x;     /* also a count of pieces and the size of the picture */
    s32 start;
    s32 row;

    if ((g_flags & 0x6000) || func_800311E8()) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        Base *home = &D_8011C5B4[i].base;

        if (!func_8003DBEC(i) || home->pos.x != -1) {
            break;
        }
    }
    if (i == 2) {
        DrawShadowedText(XY(160, 120), "Tie Match", 1, g_fontSheets);
        if (++D_800C91B0.time >= 90) {
            DrawContinuePrompt(120);
            D_800C91B0.time = 90;
            if ((NEWLY_HELD(0) & 0x40) || (NEWLY_HELD(1) & 0x40)) {
                D_800C91B0.time = 0;
                g_flags2 |= 0x100000;
                return 1;
            }
        }
        return 0;
    }
    if (D_800C91B0.time == 0) {
        s32 score;
        s32 points;

        OpenMusic(0, 4, side, &D_800E08F8);
        D_800E08F8.flags |= 1;
        StopMusic();
        StartMusic(&D_800E08F8);
        for (j = 0; j < 3; j++) {
            D_800C91B0.largest[j] = D_8011C5B4[0].totals[j];
            if (D_800C91B0.largest[j] < D_8011C5B4[1].totals[j]) {
                D_800C91B0.largest[j] = D_8011C5B4[1].totals[j];
            }
        }
        for (i = 0; i < 2; i++) {
            TeamUnit *unit;

            x = 0;
            unit = D_8011C5B4[i].units;
            for (j = 0; j < TEAM_UNITS; j++, unit++) {
                if (unit->health > 0) {
                    x++;
                }
            }
            D_800C91B0.totals[i][TOTAL_WARRIORS] = x;
            D_800C91B0.totals[i][TOTAL_AUR] = D_8011C5B4[i].aur;
            D_800C91B0.totals[i][TOTAL_KILLS] = D_8011C5B4[i].totals[TOTAL_KILLS];
        }
        points = D_800C91B0.totals[side][TOTAL_WARRIORS];
        if (points >= 10) {
            points = 100;
        } else {
            points *= 10;
        }
        score = points;
        points = D_800C91B0.totals[side][TOTAL_AUR];
        if (points >= 1000) {
            points = 100;
        } else {
            points /= 10;
        }
        score += points;
        points = D_8011C5B4[side].totals[TOTAL_KILLS];
        if (points >= 10) {
            points = 100;
        } else {
            points *= 10;
        }
        score += points;
        if (D_800DE990->sides[side].home.x != -1 && D_8011C5B4[side].base.pos.x == -1) {
            score -= 50;
        }
        if (score == 300 && D_800C91B0.totals[side][TOTAL_WARRIORS] !=
                                D_8011C5B4[side].totals[TOTAL_WARRIORS]) {
            score = 299;
        }
        D_800C91B0.score = score;
        D_800C91B0.step = 1;
        InitPingPong(&D_800C91B0.pulse, 7, 0x30003, 0xFF007F);
    }
    time = D_800C91B0.time += D_800C91B0.step;
    if (time < 30) {
        x = 0x1000 - (time << 11) / 30;
        func_80038EB0(x, x);
    } else {
        func_80038EB0(0x800, 0x800);
    }
    DrawScreenHeading(side, time, -8);
    value = 68;
    for (j = 0; j < 3; j++, value += 44) {
        start = D_800C91B0.starts[j];
        if (time >= start) {
            if (time < start + 15) {
                x = (time - start) * 310 / 15 - 150;
            } else {
                x = 160;
            }
            DrawShadowedText(POSITION(x, value - 1), D_800C91B0.titles[j], 9, g_fontSheets);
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
                    all = D_8011C5B4[i].totals[j];
                    now = D_800C91B0.totals[i][j];
                    if (D_800C91B0.largest[j] != 0) {
                        allWidth = all * 100 / D_800C91B0.largest[j];
                        nowWidth = now * 100 / D_800C91B0.largest[j];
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
                        sprintf(text, D_800DDE58, now, all);
                    } else {
                        sprintf(text, D_800DDE60, all);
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
            { 0, D_800DDE64 },
            { 39, D_800DDE6C },
            { 69, D_800DDE74 },
            { 99, "PASSABLE" },
            { 119, "DIGNIFIED" },
            { 139, "IMPOSING" },
            { 154, D_800DDE7C },
            { 169, "DAZZLING" },
            { 184, "OUTSTANDING" },
            { 199, D_800DDE84 },
            { 214, "BRILLIANT" },
            { 229, D_800DDE8C },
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
            value = StepPingPong(&D_800C91B0.pulse);
            g_drawColor = GREY(value);
        }
        for (value = 0; value < sizeof(ranks) / sizeof(ranks[0]); value++) {
            if (ranks[value].score >= D_800C91B0.score) {
                break;
            }
        }
        sprintf(text, "%s VICTORY", ranks[value].name);
        DrawShadowedText(POSITION(x, 196), text, 9, g_fontSheets);
        g_drawColor = 0;
    }
    if (time > 186) {
        if (IsMusicStopped()) {
            StartMusic(&D_8011B7A4);
            D_800E08F8.type = -1;
        }
        D_800C91B0.time = 187;
        DrawContinuePrompt(120);
        if ((NEWLY_HELD(0) & 0x40) || (NEWLY_HELD(1) & 0x40)) {
            if (D_800E08F8.type != -1 && !IsMusicStopped()) {
                StopMusic();
                StartMusic(&D_8011B7A4);
            }
            D_800C91B0.time = 0;
            if (g_flags & (4 << (1 - side))) {
                func_800342E8();
                func_8005944C();
                if (g_settings.levels[D_8011C1C8.state.mapNumber] < D_8011C1C8.state.unk04 - 200) {
                    g_settings.levels[D_8011C1C8.state.mapNumber] = D_8011C1C8.state.unk04 - 200;
                }
                func_80083920();
                if (func_8003C768() == 211) {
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
        if (D_800C91B0.step < 4) {
            D_800C91B0.step++;
        }
    }
    return 0;
}
#endif

/* Starts the turn of a side: picks its piece and where the view goes, and lights the pieces that
 * can act. When the turn before was the side's last action, its pieces count down what holds them. */
void func_8007ACEC(ViewGoal *goal)
{
    Team *team;
    TeamUnit *unit;
    s32 i;

    D_8011BE5C.cursorSide = 2;
    D_800DE94C = D_8011C1C8.state.side;
    func_8003DE30();
    ClearGroundCellMarks();
    team = &D_8011C1C8.teams[D_8011C1C8.state.side];
    if (team->current == TEAM_UNITS) {
        D_8011BF0C[0] = NULL;
        if (D_8011C1C8.state.actionsLeft != 0) {
            goal->to = func_80079284(D_8011C1C8.state.side);
        }
    } else {
        D_8011BF0C[0] = &team->units[team->current];
        if (D_8011C1C8.state.actionsLeft != 0) {
            goal->to = &D_8011BF0C[0]->position;
        }
    }
    if (!(g_flags & (4 << D_8011C1C8.state.side)) || D_8011C1C8.state.turn == 0) {
        Team *own = team;
        MapView *view;
        s32 distance;

        if (D_8011C1C8.state.turn == 0 && g_flags & (4 << D_8011C1C8.state.side)) {
            team = &D_8011C1C8.teams[1 - D_8011C1C8.state.side];
        }
        func_8003B33C(team);
        if (team->current == TEAM_UNITS) {
            if (goal->to == NULL) {
                goal->to = func_80079284(D_8011C1C8.state.side);
            }
        } else {
            D_8011BF0C[0] = &team->units[team->current];
            if (goal->to == NULL) {
                goal->to = &D_8011BF0C[0]->position;
            }
        }
        view = (MapView *)func_8003C714(D_8011C1C8.state.side);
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
        D_8011BE5C.unk0C = goal->to->y;
    } else {
        D_8011BE5C.unk0C = g_cameras[0].view.to.y;
    }
    D_8011BE5C.phase = -1;
    unit = D_8011C1C8.teams[1 - D_8011C1C8.state.side].units;
    for (i = TEAM_UNITS; i != 0; i--, unit++) {
        if (unit->health > 0 && unit->object != NULL) {
            unit->object->nodeFlags |= NODE_RELIGHT;
            unit->object->flags &= ~0x100000;
        }
    }
    if (D_8011C1C8.state.actionsLeft != 0) {
        unit = team->units;
        for (i = 0; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0 && unit->object != NULL) {
                if (!((D_8011C1C8.state.movedUnits >> i) & 1) || !((D_8011C1C8.state.poweredUnits >> i) & 1)) {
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
        func_8003E0E8();
    } else {
        s32 index;
        s32 first;
        s32 second;

        D_8011BE5C.phase = -4;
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
            func_80077E70(unit, D_8011C1C8.state.side, i);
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
        D_8011C1C8.state.movedUnits = 0;
        D_8011C1C8.state.poweredUnits = 0;
        func_8003E0E8();
        D_8011C1C8.state.actionsLeft = 3;
        D_8011C1C8.state.turn++;
        func_800788F4();
    }
}

s8 func_8007B420(s32 side)
{
    Base *place = &D_8011C1C8.teams[side].base;

    D_800DE914 = 0;
    if (place->pos.x != -1) {
        MapPos *home = &place->pos;
        s32 i;

        if (func_8003D2F4(home) && func_8003CBEC(side, home) == NO_UNIT &&
            func_8003CBEC(1 - side, home) == NO_UNIT) {
            D_80123E3C[D_800DE914++] = *home;
        }
        for (i = 0; i < 6; i++) {
            MapPos pos;

            pos.x = home->x + D_800C5F64[i].x;
            pos.y = home->y + D_800C5F64[i].y;
            if (func_8003D2F4(&pos) && func_8003CBEC(side, &pos) == NO_UNIT &&
                func_8003CBEC(1 - side, &pos) == NO_UNIT) {
                D_80123E3C[D_800DE914++] = pos;
            }
        }
    }
    return D_800DE914 > 0;
}

void func_8007B608(MapPos *pos, s32 amount, s32 around)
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

            other.x = pos->x + D_800C5F64[i].x;
            other.y = pos->y + D_800C5F64[i].y;
            if (func_8003D2F4(&other)) {
                GET_CELL_OWNER(&other, &side, &unit);
                if (side != -1 && (around >= 0 || !func_80079224(&home, side) ||
                                   home.x != other.x || home.y != other.y)) {
                    ChangeHealth(side, unit, around);
                }
            }
        }
    }
}

__inline__ s32 func_8007B8B0(MapPos *pos)
{
    MapPos other;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (func_80079224(&other, i) != 0 && other.x == pos->x && other.y == pos->y) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007B93C(CellRef *to, PieceInfo *info, s32 a)
{
    s32 text = -1;

    if (GetRelation((MapPos *)to) != 0) {
        text = 3;
    } else if (func_8007B8B0((MapPos *)to)) {
        text = 0;
    } else if (func_80078604(to, a)) {
        text = 1;
    } else if (info->terrain[MAP_CELL(to)->terrain].effect == 7) {
        text = 22;
    }
    return text;
}

s32 func_8007BB18(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        s32 side;
        s32 unit;

        GET_CELL_OWNER(pos, &side, &unit);
        if ((D_8011C1C8.teams[side].units + unit)->insaneTurns != 0) {
            REFUSE_POWER(25);
            return 0;
        }
        return D_800E090C.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        TeamUnit *unit = &D_8011C1C8.teams[1 - D_8011C1C8.state.side].units[D_800E090C.unit];

        unit->insaneTurns = 4;
        if (D_8011BDAC[1 - D_8011C1C8.state.side][D_800E090C.unit] == NULL) {
            D_8011BDAC[1 - D_8011C1C8.state.side][D_800E090C.unit] = func_8003C678(pos, 9);
        }
        SET_POWER_TEXT(53);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007BD8C(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
            D_8011DFB0.position = D_8011BF0C[0]->position;
            FirePower();
        } else if (D_800E090C.frame == 1) {
            Object *object;

            SET_CELL_OWNER(&D_800E090C.pos, -1, -1);
            SET_CELL_OWNER(pos, D_8011C1C8.state.side,
                           D_8011C1C8.teams[D_8011C1C8.state.side].current);
            func_8003A700(pos, &D_8011BF0C[0]->position);
            D_8011BF0C[0]->object->position = D_8011BF0C[0]->position;
            D_8011BF0C[0]->object->nodeFlags |= 0x40;
            object = func_800572CC(D_8011C1C8.state.side);
            if (object != NULL) {
                object->position = D_8011BF0C[0]->position;
                object->ground = NULL;
                func_8003697C(object);
            }
            func_800781D4(D_8011BF0C[0]->object, D_8011C1C8.state.side,
                          D_8011C1C8.teams[D_8011C1C8.state.side].current);
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007C0CC(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        MapPos home;
        s32 i;

        if (!(g_flags & (4 << D_8011C1C8.state.side))) {
            SET_POWER_TEXT(-67);
        }
        D_800DE914 = 0;
        if ((pos->x == D_800E090C.pos.x && pos->y == D_800E090C.pos.y) ||
            func_8007B93C((CellRef *)pos, D_800E090C.info, -1) <= 0) {
            if (!func_80079224(&home, 1 - D_8011C1C8.state.side)) {
                home.x = D_800DE958->width + 1;
            }
            for (i = 0; i < 6; i++) {
                MapPos other;

                other.x = pos->x + D_800C5F64[i].x;
                other.y = pos->y + D_800C5F64[i].y;
                if (func_8003D2F4(&other) && (home.x != other.x || home.y != other.y) &&
                    GetRelation(&other) != 0) {
                    D_80123E3C[D_800DE914++] = other;
                }
            }
        }
        return D_800E090C.cost->range | (250 << 16);
    }
    if (event == POWER_USE) {
        func_8007B608(&D_800E090C.pos, 0, -250);
        func_8003DF18(D_8011BF0C[0], D_8011C1C8.state.side,
                      D_8011C1C8.teams[D_8011C1C8.state.side].current, 0);
        SET_POWER_TEXT(72);
        return 0;
    }
    if (event == POWER_SHOW) {
        switch (D_8011DFB0.time) {
        case 0x1000:
            return 1;
        case -1:
            func_800572CC(D_8011C1C8.state.side)->nodeFlags |= NODE_HIDDEN;
            FirePower();
            break;
        }
    }
    return 0;
}

s32 func_8007C440(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | (150 << 16);
    }
    if (event == POWER_USE) {
        s32 text;

        func_8007B608(pos, -150, 0);
        text = D_8011BF0C[0]->character == 3 ? 55 : 64;
        SET_POWER_TEXT(text);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007C54C(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        TeamUnit *unit = &D_8011C1C8.teams[D_8011C1C8.state.side].units[D_800E090C.unit];

        if (unit->overloadTurns != 0) {
            func_8003DF18(unit, D_8011C1C8.state.side, D_800E090C.unit, 1);
            SET_POWER_TEXT(61);
            return 0;
        }
        unit->overloadTurns = 3;
        unit->maxHealth = (unit->maxHealth * 3 + 1) / 2;
        unit->maxEnergy = (unit->maxEnergy * 3 + 1) / 2;
        unit->health = unit->maxHealth;
        unit->energy = unit->maxEnergy;
        D_8011B7B8[D_8011C1C8.state.side][D_800E090C.unit] = func_8003C678(pos, 10);
        SET_POWER_TEXT(56);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007C740(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        s32 text;

        func_8007867C(pos, D_8011BF0C[0]->character);
        text = D_8011BF0C[0]->character == 5 ? 57 : 65;
        SET_POWER_TEXT(text);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007C858(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | (250 << 16);
    }
    if (event == POWER_USE) {
        s32 health;
        s32 unit;

        GET_CELL_OWNER(pos, &health, &unit);
        if (health != -1) {
            health = D_8011C1C8.teams[health].units[unit].health;
            if (health > 250) {
                health = 250;
            }
            func_8007B608(&D_800E090C.pos, health, 0);
        }
        func_8007B608(pos, -250, 0);
        SET_POWER_TEXT(60);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            D_8011DFB0.position = D_8011BF0C[0]->position;
            FirePowerBack();
        } else if (D_8011DFB0.time == 0) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007CAF4(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        if (D_800E090C.pos.x == pos->x && D_800E090C.pos.y == pos->y) {
            s32 side;
            s32 count;
            s32 i;
            TeamUnit *unit;

            GET_CELL_OWNER(&D_800E090C.pos, &side, &count);
            count = 0;
            for (i = 0, unit = D_8011C1C8.teams[side].units; i < TEAM_UNITS; i++, unit++) {
                if (unit->health > 0 && unit->object != NULL) {
                    count++;
                }
            }
            if (count == TEAM_UNITS) {
                SET_POWER_TEXT(19);
                return 0;
            }
            D_800DE914 = 0;
            for (i = 0; i < 6; i++) {
                MapPos other;

                other.x = D_800E090C.pos.x + D_800C5F64[i].x;
                other.y = D_800E090C.pos.y + D_800C5F64[i].y;
                if (func_8003D2F4(&other) &&
                    func_8007B93C((CellRef *)&other, D_800E090C.info, -1) <= 0) {
                    D_80123E3C[D_800DE914++] = other;
                }
            }
            if (D_800DE914 == 0) {
                SET_POWER_TEXT(13);
                return 0;
            }
            return D_800E090C.cost->range | 0x10000;
        }
        return 0;
    }
    if (event == POWER_USE) {
        if (D_800E090C.step > 0) {
            func_80079138(1 - D_8011C1C8.state.side);
            SET_POWER_TEXT(63);
            return 0;
        }
        SET_POWER_TEXT(62);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_800E090C.step > 0) {
            if (D_800E090C.frame == 1) {
                if (func_80079318(&D_80123E3C[D_800E090C.step - 1], D_8011C1C8.state.side,
                                  D_8011BF0C[0]->character) != -1) {
                    D_8011C1C8.teams[D_8011C1C8.state.side].totals[TOTAL_WARRIORS]++;
                }
            } else if (D_8011DFB0.time == 0x1000) {
                return 1;
            }
        } else if (D_800E090C.step < 0) {
            if (++D_800E090C.frame == 15) {
                return 1;
            }
        } else {
            if (D_8011DFB0.time == -1) {
                FirePower();
            } else if (D_8011DFB0.time == 0x1000) {
                s32 chance = (u32)NextRandom() % 100;

                if (chance < 25 || (chance < 50 && MAP_CELL(&D_800E090C.pos)->terrain == 9)) {
                    chance = (u32)NextRandom() % D_800DE914;

                    D_800E090C.frame = 0;
                    D_8011DFB0.time = 0;
                    D_800E090C.step = chance + 1;
                    func_8003C4FC(&D_80123E3C[chance], &D_8011DFB0.position);
                    FirePower();
                    func_800442D8(D_8011BF0C[0]->object,
                                  ((WarriorData *)func_800572CC(D_8011C1C8.state.side)->data)
                                      ->side->unkB0[0]);
                } else {
                    D_800E090C.step = -1;
                    D_800E090C.frame = 0;
                    func_800443A4(D_8011BF0C[0]->object,
                                  ((WarriorData *)func_800572CC(D_8011C1C8.state.side)->data)
                                      ->side->unkB0[0]);
                }
            }
        }
    }
    return 0;
}

/* The power that pushes the opponent's pieces next to a cell one cell away from it. A piece on its
 * home cell, or with something behind it, stays. */
s32 func_8007D0E4(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        D_800DE914 = 0;
        if ((pos->x == D_800E090C.pos.x && pos->y == D_800E090C.pos.y) ||
            func_8007B93C((CellRef *)pos, D_800E090C.info, -1) <= 0) {
            s32 i;
            MapPos other;
            MapPos home;

            if (!func_80079224(&home, 1 - D_8011C1C8.state.side)) {
                home.x = D_800DE958->width + 1;
            }
            for (i = 0; i < 6; i++) {
                other.x = pos->x + D_800C5F64[i].x;
                other.y = pos->y + D_800C5F64[i].y;
                if (func_8003D2F4(&other) && (home.x != other.x || home.y != other.y) &&
                    GetRelation(&other) < 0) {
                    MapPos next;

                    next.x = other.x + (other.x - pos->x);
                    next.y = other.y + (other.y - pos->y);
                    if (func_8003D2F4(&next)) {
                        s32 side;
                        s32 index;
                        TeamUnit *unit;

                        GET_CELL_OWNER(&other, &side, &index);
                        unit = &D_8011C1C8.teams[side].units[index];
                        if (func_8007B93C((CellRef *)&next, &D_800DE980[unit->character],
                                          unit->character) <= 0) {
                            D_80123E3C[D_800DE914++] = other;
                        }
                    }
                }
            }
        }
        return D_800E090C.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        func_80079138(D_8011C1C8.state.side);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_800E090C.frame == 1) {
            s32 i;
            MapPos other;
            MapPos home;

            if (!func_80079224(&home, 1 - D_8011C1C8.state.side)) {
                home.x = D_800DE958->width + 1;
            }
            for (i = 0; i < 6; i++) {
                other.x = D_800E090C.pos.x + D_800C5F64[i].x;
                other.y = D_800E090C.pos.y + D_800C5F64[i].y;
                if (func_8003D2F4(&other) && (home.x != other.x || home.y != other.y)) {
                    s32 moved = func_8003CBEC(1 - D_8011C1C8.state.side, &other);

                    if (moved != NO_UNIT) {
                        CellRef next;

                        next.x = other.x + (other.x - D_800E090C.pos.x);
                        next.y = other.y + (other.y - D_800E090C.pos.y);
                        if (func_8003D2F4((MapPos *)&next)) {
                            s32 side;
                            s32 index;
                            TeamUnit *unit;

                            GET_CELL_OWNER(&other, &side, &index);
                            unit = &D_8011C1C8.teams[side].units[index];
                            if (func_8007B93C(&next, &D_800DE980[unit->character],
                                              unit->character) <= 0) {
                                SET_CELL_OWNER(&other, -1, -1);
                                SET_CELL_OWNER(&next, 1 - D_8011C1C8.state.side, moved);
                                func_8003A700((MapPos *)&next, &unit->position);
                                unit->object->position = unit->position;
                                unit->object->nodeFlags |= NODE_RELIGHT;
                                func_800781D4(unit->object, 1 - D_8011C1C8.state.side, moved);
                            }
                        }
                    }
                }
            }
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007D7DC(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | 0x10000;
    }
    if (event == POWER_USE) {
        SET_POWER_TEXT(66);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
            D_8011DFB0.position =
                D_8011C1C8.teams[D_8011C1C8.state.side].units[D_800E090C.unit].object->position;
            FirePower();
        } else if (D_800E090C.frame == 1) {
            TeamUnit *unit = &D_8011C1C8.teams[D_8011C1C8.state.side].units[D_800E090C.unit];
            MapPos from;

            func_8003C8F4(&unit->position, &from);
            SET_CELL_OWNER(&from, -1, -1);
            SET_CELL_OWNER(pos, D_8011C1C8.state.side, D_800E090C.unit);
            func_8003A700(pos, &unit->position);
            unit->object->position = unit->position;
            unit->object->nodeFlags |= 0x40;
            if (unit == D_8011BF0C[0]) {
                Object *object = func_800572CC(D_8011C1C8.state.side);

                if (object != NULL) {
                    object->position = D_8011BF0C[0]->position;
                    object->ground = NULL;
                    func_8003697C(object);
                }
            }
            func_800781D4(unit->object, D_8011C1C8.state.side, D_800E090C.unit);
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007DB6C(s32 event, MapPos *pos)
{
    if (event == POWER_CHECK) {
        return D_800E090C.cost->range | (250 << 16);
    }
    if (event == POWER_USE) {
        TeamUnit *unit;

        func_8007B608(pos, 250, 0);
        unit = &D_8011C1C8.teams[D_8011C1C8.state.side].units[D_800E090C.unit];
        if (unit->insaneTurns > 0) {
            s32 mask = ~(1 << D_800E090C.unit);

            D_8011C1C8.state.movedUnits &= mask;
            D_8011C1C8.state.poweredUnits &= mask;
            unit->object->nodeFlags |= 0x40;
            unit->insaneTurns = 0;
            func_80077E70(unit, D_8011C1C8.state.side, D_800E090C.unit);
        }
        SET_POWER_TEXT(59);
        return 0;
    }
    if (event == POWER_SHOW) {
        if (D_8011DFB0.time == -1) {
            FirePower();
        } else if (D_8011DFB0.time == 0x1000) {
            return 1;
        }
    }
    return 0;
}

s32 func_8007DD14(MapPos *from, MapPos *to, s32 range)
{
    if (to == NULL) {
        return 0;
    }
    if (from == to || func_8003D9F4(to, &D_800E090C.pos) <= range) {
        if (MAP_CELL(to)->distance == NO_DISTANCE) {
            D_8011CFEC[D_800DE9C4++] = *to;
        }
        return 0x1000;
    }
    return NO_DISTANCE;
}

__inline__ PowerCost *func_8007DE2C(s32 side, TeamUnit *unit)
{
    D_800E090C.index = 0;
    D_800E090C.side = side;
    D_800E090C.info = &D_800DE980[unit->character];
    D_800E090C.cost = &D_800E090C.info->special;
    func_8003C8F4(&unit->position, &D_800E090C.pos);
    D_800E090C.unit = NO_UNIT;
    D_800E090C.power = &D_800C96F0[unit->character][D_800E090C.index];
    return D_800E090C.cost;
}

s8 func_8007DEF4(MapPos *pos)
{
    s32 text;

    D_800E090C.text = NO_TEXT;
    switch (D_800E090C.power->target) {
    case 2:
        if (GetRelation(pos) <= 0) {
            D_800E090C.text = 4;
        }
        break;
    case 1:
        if (GetRelation(pos) >= 0) {
            D_800E090C.text = 5;
        } else if (func_8007B8B0(pos)) {
            D_800E090C.text = 0;
        }
        break;
    case 3:
        text = func_8007B93C((CellRef *)pos, D_800E090C.info, -1);
        if (text >= 0) {
            D_800E090C.text = text;
        }
        break;
    }
    return D_800E090C.text == NO_TEXT;
}

__inline__ s32 func_8007E144(MapPos *pos, s32 *cost)
{
    if (func_8007DEF4(pos)) {
        s32 result;

        D_800DE914 = -1;
        result = D_800E090C.power->handler(POWER_CHECK, pos);
        if (D_800DE914 != 0) {
            if (cost != NULL) {
                *cost = D_800E090C.cost->cost;
                if (pos != NULL && D_800E090C.cost->costPerStep != 0) {
                    *cost += D_800E090C.cost->costPerStep *
                             func_8003D9F4(pos, (CellRef *)&D_800E090C.pos);
                }
                if (*cost > D_8011C1C8.teams[D_800E090C.side].aur) {
                    return 0;
                }
            }
            return result;
        }
    }
    return 0;
}

#ifndef NON_MATCHING
INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FC4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FD0);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FDC);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FE8);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80018FF4);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019000);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_8001900C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019018);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019024);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019030);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_8001903C);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019048);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019054);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_80019060);

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80079138", D_800190F8);
#endif

/* Steps through the use of a special power: 3 asks whether the side can pay for it, 1 starts it,
 * and any other step goes on with it. Returns 1 while it goes on, 2 when the player said no and 3
 * when the power has all its targets. */
s32 func_8007E290(s32 step)
{
    Team *team = &D_8011C1C8.teams[D_8011C1C8.state.side];
    MapPos *pos;
    s32 target;
    s32 cost;
    s32 cell;
    s32 answer; /* first the distance from the piece, then whether the cell will do */

    if (step == 3) {
        PieceInfo *info = &D_800DE980[D_8011BF0C[0]->character];
        s32 price;
        s32 aur;

        D_800E090C.info = info;
        D_800E090C.cost = &info->special;
        D_800E090C.power = D_800C96F0[D_8011BF0C[0]->character];
        price = info->special.cost;
        aur = team->aur;
        if (D_800E090C.power->target != 2 ? aur < price + info->special.costPerStep : aur < price) {
            return 0;
        }
        return 1;
    }
    if (step == 1) {
        D_800DE7C4 = -1;
        func_8007DE2C(D_8011C1C8.state.side, D_8011BF0C[0]);
        D_800E090C.unk02 = D_800E090C.power->target;
        func_8003F778(&D_800E090C.pos, (u32 (*)())func_8007DD14,
                      D_8011BF0C[0]->character != 12 ? (s16)D_800E090C.cost->range : 1);
        D_800DE7C8.text = D_800C983C[D_800E090C.unk02];
        D_800DE7C8.cost = 0;
        return 1;
    }
    if (D_800E090C.power->target == 0) {
        return 3;
    }
    if (D_800E090C.unk02 == 1) {
        target = 1 - D_8011C1C8.state.side;
    } else if (D_800E090C.unk02 == 2) {
        target = D_8011C1C8.state.side;
    } else {
        target = -1;
    }
    pos = &g_cursorCell;
    if (target != -1) {
        cell = func_8003CC64(1 << target, target == D_8011C1C8.state.side);
        if ((cell >> 8 & 7) == 1) {
            D_800DE98C = &D_8011C1C8.teams[cell & 3].units[cell >> 2 & 0x3F];
            if ((cell & 3) == target) {
                D_800E090C.unit = cell >> 2 & 0x3F;
            }
        }
    } else if (D_800E090C.unk02 == 3) {
        func_8003CE9C();
    } else {
        pos = NULL;
    }
    cost = D_800E090C.cost->cost;
    if (pos != NULL && func_8003D2F4(pos) && D_800E090C.cost->costPerStep != 0) {
        cost += D_800E090C.cost->costPerStep * func_8003D9F4(pos, &D_800E090C.pos);
    }
    if (D_800DE7C4 != 0) {
        if (D_800DE7C4 == 1) {
            return 2;
        }
        if (D_800DE7C4 != -1 || !(g_playerButtons[D_8011C1C8.state.side] & 0x40) ||
            (g_lastPlayerButtons[D_8011C1C8.state.side] & 0x40) || (pos != NULL && !func_8003D2F4(pos))) {
            goto show;
        }
        answer = func_8003D9F4(&g_cursorCell, &D_800E090C.pos);
        if (D_800E090C.power[1].target == 0 ? (s16)D_800E090C.cost->range < answer : answer >= 2) {
            D_800E090C.text = 12;
            answer = 0;
        } else {
            answer = func_8007E144(&g_cursorCell, NULL);
        }
        if (D_800E090C.text < 0) {
            func_80082510(-D_800E090C.text, 0, &D_800DE7C4);
            goto show;
        }
        if (answer == 0 && D_800E090C.text != NO_TEXT) {
            func_80082498(D_800E090C.text | 0x80000000);
            goto show;
        }
        if (team->aur < cost) {
            func_80082498(0x80000006);
            goto show;
        }
        QueueBankSfx(D_800DE9B0, 8);
    }
    D_800E090C.index++;
    D_800E090C.power++;
    if (D_800E090C.power->target == 0) {
        team->aur -= cost;
        D_800DE7C8.cost = 0;
        D_800DE7C8.text = 0;
        QueueBankSfx(D_800DE9B0, 8);
        if (pos == NULL) {
            pos = &D_800E090C.pos;
        }
        func_8003A700(pos, &D_8011DFB0.position);
        ClearGroundCellMarks();
        func_8003DE30();
        func_8003CCF0();
        D_8011DFB0.time = -1;
        D_800E090C.frame = 0;
        D_800E090C.step = 0;
        D_800E090C.power[-1].handler(POWER_SHOW, &g_cursorCell);
        return 1;
    }
    ClearGroundCellMarks();
    func_8003F778(&D_800E090C.pos, (u32 (*)())func_8007DD14, (s16)D_800E090C.cost->range);
    MarkGroundCells();
    D_800E090C.unk02 = D_800E090C.power->target;
show:
    D_800DE7C8.text = D_800C983C[D_800E090C.unk02];
    sprintf(D_800E0930, D_800DE62C, cost);
    D_800DE7C8.cost = (s32)D_800E0930;
    return 1;
}

s32 func_8007E9B0(s32 *out)
{
    out[0] = D_800DE7C8.text;
    out[1] = D_800DE7C8.cost;
    return D_800E090C.unk02;
}

s32 func_8007E9D8(s32 arg)
{
    s32 result;

    D_800DE98C = NULL;
    result = func_8007E290(arg);
    if (result == 3) {
        if (D_8011DFB0.time != 0x2000) {
            result = 1;
            if (D_800E090C.unk04 == 0) {
                if (D_8011DFB0.time >= 0x1000) {
                    D_8011DFB0.time = 0x1000;
                } else if (D_8011DFB0.time >= 0x800) {
                    D_800E090C.frame++;
                } else if (D_8011DFB0.time == 0) {
                    D_8011DFB0.time = 1;
                }
            } else {
                if (D_8011DFB0.time <= 0) {
                    D_8011DFB0.time = 0;
                } else if (D_8011DFB0.time == 0x1000) {
                    D_8011DFB0.time = 0xFFF;
                }
            }
            if (D_800E090C.power[-1].handler(POWER_SHOW, &g_cursorCell) != 0) {
                D_8011DFB0.time = 0x2000;
            }
        }
    } else if (result == 2 || (arg != 0 && (g_playerButtons[D_8011C1C8.state.side] & 0x10) &&
                               !(g_lastPlayerButtons[D_8011C1C8.state.side] & 0x10))) {
        result = 2;
    }
    if (result == 3) {
        D_800E090C.text = -1;
        D_800E090C.power[-1].handler(POWER_USE, &g_cursorCell);
        if (D_800E090C.text != -1) {
            func_80082498(D_800E090C.text | 0x80000000);
            func_80031220(NULL, 0x1E);
        }
    }
    return result;
}

s32 func_8007EBAC(s32 player)
{
    s32 buttons = 0;

    if (player == 0) {
        buttons = D_800E090C.cost->range | 0x10000;
    }
    return buttons;
}

void func_8007EBD4(s32 index)
{
    Object *model = g_shownModels[index];

    if (model != NULL) {
        model->nodeFlags &= ~1;
    }
}

void func_8007EC0C(s32 index)
{
    Object *model = g_shownModels[index];

    if (model != NULL) {
        model->nodeFlags |= 1;
    }
}
