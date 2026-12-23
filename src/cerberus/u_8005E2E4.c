#include "common.h"
#include "fixed.h"
#include "gte.h"
#include "frontend_imports.h"
#include "u_8009D838.h"
#include "u_8005E2E4.h"
#include "ground_marks.h"
#include "scratch.h"
#include "ui_common.h"
#include "image_sheets.h"
#include "package_file.h"
#include "u_8005CCB0.h"
#include "message_screens.h"
#include "u_800539F8.h"
#include "game_turn.h"
#include "music_and_relocate.h"
#include "draw_2d.h"
#include "timer.h"
#include "u_8009D798.h"
#include "computer.h"
#include "settings.h"
#include "u_80083BBC.h"
#include "world.h"

/* The word that is chosen now pulses, the others are dark. */
#define SET_CHOICE_COLOUR(choice_)                                            \
    if (g_pauseMenu.choice == (choice_)) {                                     \
        g_drawColor = GREY(level);                                             \
    } else {                                                                  \
        g_drawColor = 0x80404040;                                              \
    }

/* Whether a player has pressed start, or pulled out their controller. */
static __inline__ s32 AsksForPause(s32 player)
{
    if ((g_padUnplugged[player] && !g_lastPadUnplugged[player]) || (PRESSED(player) & 0x800)) {
        g_pauseMenu.player = player;
        return 1;
    }
    return 0;
}

/* The pause menu, one frame at a time. Returns 1 while the game is paused. */
s32 UpdatePauseMenu(void)
{
    s32 pressed;
    s32 level;

    if (g_flags & 0x100) {
        ReadControllers(1);
        if (g_padUnplugged[g_pauseMenu.player]) {
            if (g_padUnplugged[1 - g_pauseMenu.player]) {
                pressed = 0;
            } else {
                pressed = PRESSED(1 - g_pauseMenu.player);
            }
        } else {
            pressed = PRESSED(g_pauseMenu.player);
        }
        if (g_flags2 & 0x180) {
            if (pressed & 0x40) {
                if (g_pauseMenu.choice == 0) {
                    pressed = 0x800;
                } else {
                    pressed = 0x100;
                }
            } else {
                if (pressed & 0x5000) {
                    QueueBankSfx(g_menuSounds, 0);
                    g_pauseMenu.choice = 1 - g_pauseMenu.choice;
                }
                pressed = 0;
            }
        } else {
            pressed &= 0x900;
        }
        if (pressed) {
            if (pressed == 0x100) {
                if (!(g_flags2 & 0x180)) {
                    QueueBankSfx(g_titleSounds, 0);
                    g_pauseMenu.choice = 0;
                    g_flags2 |= 0x80;
                    InitPingPong(&g_pauseMenu.pulse, 2, 0x30003, 0xFF007F);
                    goto paused;
                }
                if (!(g_flags2 & 0x100)) {
                    QueueBankSfx(g_titleSounds, 0);
                    g_pauseMenu.choice = 0;
                    g_flags2 &= ~0x80;
                    g_flags2 |= 0x100;
                    goto paused;
                }
            }
            ReadControllers(1);
            if (pressed & 0x800) {
                QueueBankSfx(g_titleSounds, 1);
                if (!(g_flags & 0x1000C00)) {
                    ResumeMusic();
                }
                ResumeSfx();
            } else if (pressed & 0x100) {
                QueueBankSfx(g_titleSounds, 0);
                FlushSfxQueue();
                while (!IsReadDone()) {
                }
                g_fadeColor = 0;
                g_sideCount = 2;
                g_flags = (g_flags | 0x8040) & 0xEE1AF1FF;
            }
            g_flags &= ~0x100;
            g_flags2 &= ~0x80;
            g_flags2 &= ~0x100;
                    paused: /* one return for the three cases: three of them give other registers */
            return 1;
        }
    } else if (!(g_flags & 0x8008200) && !(g_flags2 & 0x1BA180C)) {
        if (AsksForPause(0) || (!(g_flags & 0xC) && AsksForPause(1))) {
            if (!(g_flags & 0x1000C00)) {
                PauseMusic();
            }
            StopAllSfx();
            QueueBankSfx(g_titleSounds, 0);
            g_flags |= 0x100;
        }
    }
    if (g_flags & 0x100) {
        ResetOverlayList();
        DrawRect(0, XY(320, 240), 0x30666, 0xFFFFFF);
        if (g_flags2 & 0x100) {
            DrawShadowedText(XY(160, 120), (s32)"Exit game?", 9, (s32)g_fontSheets);
            level = StepPingPong(&g_pauseMenu.pulse);
            SET_CHOICE_COLOUR(1)
            DrawShadowedText(XY(160, 140), (s32)g_pauseYesText, 9, (s32)g_fontSheets);
            g_drawColor = 0;
            SET_CHOICE_COLOUR(0)
            DrawShadowedText(XY(160, 150), (s32)g_pauseNoText, 9, (s32)g_fontSheets);
            g_drawColor = 0;
            DrawAcceptPrompt(124);
        } else if (g_flags2 & 0x80) {
            level = StepPingPong(&g_pauseMenu.pulse);
            SET_CHOICE_COLOUR(0)
            DrawShadowedText(XY(160, 120), (s32)"Continue", 9, (s32)g_fontSheets);
            g_drawColor = 0;
            SET_CHOICE_COLOUR(1)
            DrawShadowedText(XY(160, 130), (s32)g_pauseQuitText, 9, (s32)g_fontSheets);
            g_drawColor = 0;
            DrawAcceptPrompt(124);
        } else {
            DrawShadowedText(XY(160, 120), (s32)g_pausedText, 9, (s32)g_fontSheets);
            DrawShadowedText(XY(160, 205), (s32)"Press START to resume", 9, (s32)g_fontSheets);
            DrawShadowedText(XY(160, 215), (s32)"Press SELECT to quit", 9, (s32)g_fontSheets);
        }
        func_8009D798();
    }
    return ((u32)g_flags >> 8) & 1;
}

/* Names of the players, which the tables of texts in the data point to. */
const char g_normalAiName[] = "Normal AI";
const char g_player2Name[] = "Player 2";
const char g_player1Name[] = "Player 1";

void InitPingPong(PingPong *p, s32 speed, u32 delays, u32 limits)
{
    p->min = limits;
    p->max = limits >> 16;
    p->minDelay = delays;
    p->delay = 0;
    p->speed = speed;
    p->maxDelay = delays >> 16;
    p->value = p->min;
    p->step = (p->max - p->min + speed - 1) / speed;
}

s32 StepPingPong(PingPong *p)
{
    s32 next;

    if (p->delay != 0) {
        p->delay--;
        return p->value;
    }
    next = p->value + p->step;
    if (next >= p->max) {
        next = p->max;
        p->delay = p->maxDelay;
        p->step = -p->step;
    } else if (next <= p->min) {
        next = p->min;
        p->delay = p->minDelay;
        p->step = -p->step;
    }
    return p->value = next;
}

/* Makes a vector one unit (0x1000) long. */
#define NORMALIZE(v)                                                    \
    do {                                                                \
        SVECTOR *normal;                                                \
                                                                        \
        NormalizeToScratch((v)->x, (v)->y, (v)->z);                          \
        normal = &g_scratch.normal;                                     \
        do {                                                            \
            (v)->x = normal->vx;                                        \
            (v)->y = normal->vy;                                        \
            (v)->z = normal->vz;                                        \
        } while (0);                                                    \
    } while (0)

/* The direction at right angles to a plane through three points. */
#define GET_NORMAL(to, a, b, c)                                         \
    do {                                                                \
        s32 x1 = (b)->x - (a)->x;                                       \
        s32 y1 = (b)->y - (a)->y;                                       \
        s32 z1 = (b)->z - (a)->z;                                       \
        s32 x2 = (c)->x - (b)->x;                                       \
        s32 y2 = (c)->y - (b)->y;                                       \
        s32 z2 = (c)->z - (b)->z;                                       \
                                                                        \
        cross.x = FixedMul(y1, z2, 12) - FixedMul(y2, z1, 12);          \
        cross.y = FixedMul(z1, x2, 12) - FixedMul(z2, x1, 12);          \
        cross.z = FixedMul(x1, y2, 12) - FixedMul(x2, y1, 12);          \
        NORMALIZE(&cross);                                              \
        (to)->vx = cross.x;                                             \
        (to)->vy = cross.y;                                             \
        (to)->vz = cross.z;                                             \
    } while (0)

#define SET_CORNER(corner, x_, y_)                                      \
    do {                                                                \
        (corner)->x = (x_);                                             \
        (corner)->y = (y_);                                             \
    } while (0)

/* Works out which way the five planes face that enclose what a view of this size shows. */
void BuildViewPlanes(SVECTOR *normals, ScreenSize *size, s32 distance)
{
    Vec3 p[3]; /* the eye and two corners */
    Vec3 cross; /* the normal, for GET_NORMAL */
    s32 x;
    s32 y;

    normals[0].vx = 0;
    normals[0].vy = 0;
    normals[0].vz = 0x1000;
    p[0].x = p[0].y = p[0].z = 0;
    p[1].z = p[2].z = distance >> 5;
    x = (size->width >> 1) << 7;
    y = (size->height >> 1) << 7;
    p[1].x = -x;
    p[1].y = y;
    p[2].x = -x;
    p[2].y = -y;
    GET_NORMAL(&normals[1], &p[0], &p[1], &p[2]);
    SET_CORNER(&p[1], x, -y);
    GET_NORMAL(&normals[2], &p[0], &p[2], &p[1]);
    SET_CORNER(&p[2], x, y);
    GET_NORMAL(&normals[3], &p[0], &p[1], &p[2]);
    SET_CORNER(&p[1], -x, y);
    GET_NORMAL(&normals[4], &p[0], &p[2], &p[1]);
    do {
        gte_SetGeomScreen(distance >> 12);
    } while (0);
}

__inline__ void SetCameraScreenDistance(Camera *camera, s32 screen)
{
    if (camera->view.screen != screen) {
        camera->view.screen = screen;
        BuildViewPlanes(camera->normals, (ScreenSize *)&camera->width, screen);
    }
}

s32 GetScreenDistanceForAngle(Camera *camera, s16 angle)
{
    s16 half = angle >> 1;
    s32 scale;
    s32 width;

    if (half == 0) {
        return 0;
    }
    scale = 0x40000000 / (Sine(half) >> 2);
    width = FixedMul(Sine(0x400 - half) >> 2, (s16)camera->width << 11, 12);
    return FixedMul(width, scale, 18);
}

__inline__ s32 GetDefaultScreenDistance(Camera *camera)
{
    s32 scale;
    s32 width;

    scale = 0x40000000 / (Sine(0x187) >> 2);
    width = FixedMul(Sine(0x279) >> 2, (s16)camera->width << 11, 12);
    return FixedMul(width, scale, 18);
}

/* Sets the part of the screen that the camera covers, and what follows from it. */
void SetViewRect(s32 x, s32 y, s32 width, s32 height)
{
    ScreenSize size;

    g_cameras[0].x = x;
    g_cameras[0].y = y;
    g_cameras[0].width = width;
    g_cameras[0].height = height;
    SetCameraScreenDistance(g_cameras, GetDefaultScreenDistance(g_cameras));
    size.width = width;
    size.height = height - 52;
    BuildViewPlanes(g_lowerViewNormals, &size, g_cameras[0].view.screen);
    gte_SetGeomScreen(g_cameras[0].view.screen >> 12);
}

/* The buttons that the computer holds down for the character of HandleTransporterEvent (see
 * computer.h).
 * State 4 waits near the opponent until it moves. */
s32 ThinkTransporter(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Chase *chase = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 busy;
    s32 ready;
    s32 way;
    s32 height;
    s8 jump;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (chase->unk01 != 3 && chase->unk01 != 4 && chase->unk01 != 5 &&
        data->energy < GetWeaponCost(data->weapons[0].weapon)) {
        SET_CHASE_STATE(chase, 3, 150 + NextRandom() % 90);
        chase->until = 0;
    }
    ready = IsWeaponReady(data, 0);
    if (ready && IsShotClear(object, data->weapons[0].target)) {
        buttons |= g_actionButtons[0];
    }
    if (!(object->flags & 0x20) && HAS_SURE_AIM(data, 1) &&
        data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
        (u32)data->weapons[1].unk10 <= 0x1DFFF &&
        (u32)(data->weapons[1].target->position.y - object->position.y + 0x5000) <= 0xA000) {
        buttons = g_actionButtons[1];
    }
    if (chase->unk01 == 2) {
        target = PickChaseTarget(object, data, chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (IS_CREATURE_NEAR(object, data, 0xC00) && (buttons |= g_actionButtons[3]) != 0)) {
        if (chase->unk01 != 3) {
            SET_CHASE_STATE(chase, 0, 0);
        }
        target = data->opponent;
    } else {
        switch (chase->unk01) {
        case 0:
            SET_CHASE_STATE(chase, 1, 90 + NextRandom() % 210);
            /* fall through */
        case 1:
            target = ChooseChaseTarget(object, data, chase, GetWeaponRange(data->weapons[0].weapon));
            if (chase->unk08 <= g_time) {
                SET_CHASE_STATE(chase, 0, 0);
            }
            break;
        case 4:
            target = data->opponent;
            if (target == NULL || chase->unk08 < g_time) {
                SET_CHASE_STATE(chase, 0, 0);
            } else if (data->opponentDistance < 0x5000 && target->velocity.x == 0 &&
                       target->velocity.z == 0) {
                target = NULL;
            }
            break;
        case 3:
            if (!(object->flags & 0x20)) {
                if (g_settings.unk00 != 0 && data->health < data->maxHealth && buttons == 0 &&
                    (s8)CanFireWeapon(object, data->weapons[2].weapon) &&
                    data->energy >= GetWeaponCost(data->weapons[2].weapon) &&
                    data->opponent != NULL && data->opponentDistance > 0x4B000 &&
                    (g_settings.unk00 == 1 || !IsShotClear(object, data->opponent))) {
                    buttons |= g_actionButtons[2];
                } else if ((data->energy == data->side->maxEnergy &&
                            (busy >= 0 || enemy->mover.unk10 == 0)) ||
                           (IS_OPPONENT_MARKED(data, enemy) &&
                            data->energy >= GetWeaponCost(data->weapons[0].weapon))) {
                    SET_CHASE_STATE(chase, 0, 0);
                    break;
                }
                chase->unk08 = g_time;
            }
            if (ChooseDefence(object, data, 30, 1) >= 2 &&
                (target = FindRetreatPlace(object, data->threat, chase, 0x4B000)) != NULL) {
                if (object->position.y - object->unkC8->position.y <= 0x13FFF &&
                    chase->unk08 >= g_time) {
                    buttons |= g_actionButtons[3];
                    if (data->energy >= GetWeaponCost(data->weapons[0].weapon) * 2) {
                        SET_CHASE_STATE(chase, 0, 0);
                    } else {
                        SET_CHASE_STATE(chase, 3, 75 + NextRandom() % 45);
                    }
                }
                chase->target = target;
                chase->until = g_time + 15;
                break;
            }
            jump = 0;
            if (chase->unk08 >= g_time ||
                data->energy >= GetWeaponCost(data->weapons[0].weapon) * 2) {
                if (data->opponent != NULL &&
                    (data->opponentDistance <= 0x1DFFF ||
                     (data->opponentDistance <= 0x3BFFF && IsShotClear(object, data->opponent)))) {
                    jump = 1;
                    if (data->energy >= GetWeaponCost(data->weapons[0].weapon)) {
                        SET_CHASE_STATE(chase, 0, 0);
                    } else if (chase->unk08 < g_time) {
                        SET_CHASE_STATE(chase, 3, 75 + NextRandom() % 45);
                    }
                } else {
                    target = data->other;
                    if (target != NULL) {
                        Vec3 other;

                        if (data->opponent == NULL || data->otherDistance <= 0x1DFFF) {
                            break;
                        }
                        delta.x = data->other->position.x - object->position.x;
                        delta.y = data->other->position.y - object->position.y;
                        delta.z = data->other->position.z - object->position.z;
                        other.x = data->other->position.x - data->opponent->position.x;
                        other.y = data->other->position.y - data->opponent->position.y;
                        other.z = data->other->position.z - data->opponent->position.z;
                        if ((FixedMul(delta.x, other.x, 12) + FixedMul(delta.z, other.z, 12) > 0 &&
                             FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <
                                 FixedMul(other.x, other.x, 12) + FixedMul(other.z, other.z, 12)) ||
                            !IsShotClear(data->opponent, data->other)) {
                            break;
                        }
                    }
                }
            }
            target = PickChaseTarget(object, data, chase);
            if (target != NULL && jump) {
                buttons |= g_actionButtons[3];
            }
            break;
        }
    }
    if (target != NULL) {
        goto follow;
    }
search:
    if (data->opponent != NULL) {
        delta.x = data->opponent->position.x - object->position.x;
        delta.y = data->opponent->position.y - object->position.y;
        delta.z = data->opponent->position.z - object->position.z;
        heading = DirectionToButtons(&delta, &buttons);
        if (IS_HEADING_FOR(object, heading)) {
            buttons &= 0xFFFF0FFF;
            if (target == NULL && chase->unk01 < 2 && object->heading == object->targetHeading &&
                !(HELD_BUTTONS(data) & 0xF000) &&
                (!(NextRandom() & 3) ||
                 (!(object->flags & 0x20) && !(buttons & g_actionButtons[0]) &&
                  (ready || !IsShotClear(object, data->opponent) || IS_WEAPON_LOADED(data, 0))))) {
                TAKE_OPPONENT(chase, data, target, 15);
                goto follow;
            }
        }
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    height = target->position.y - object->position.y;
    if (target == data->opponent && chase->unk01 != 4) {
        height += 0x14000;
    }
    if (((way & 0xA0) == 0x20 && delta.y + 0x14000 > 0) || (height > 0 && chase->unk01 != 3)) {
        if ((object->flags & 0x20) || !(HELD_BUTTONS(data) & g_actionButtons[3])) {
            buttons |= g_actionButtons[3];
        }
    }
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= GetPathStepButtons(&object->position);
end:
    return buttons;
}

/* Guess: what it costs a piece to go from one cell to another, or 0 if it cannot. */
s32 GetPieceMoveCost(CellRef *from, CellRef *to, Mover *mover)
{
    u32 steps;
    s32 cost;
    s32 count;

    if (to == NULL || to == from) {
        return 0;
    }
    steps = CountCellSteps(mover->from, to);
    if (steps <= mover->leader->distance) {
        cost = 1;
        if (GetCellRefusal(to, mover->info, -1) >= 0) {
            if (steps != mover->leader->distance) {
                goto done;
            }
            if (mover->info->terrain[MAP_CELL(to)->terrain].effect == 7) {
                return 0x32000;
            }
            count = GetBarrierTurns(to, -1);
            if (count != 0) {
                cost = (mover->info->movement << 12) * ((count + 1) >> 1) + 1;
            }
            cost += 0x1000;
        }
        if (steps == mover->leader->distance) {
            cost += mover->info->movement << 12;
        }
done:
        return cost;
    }
    return ComputerMoveCost(from, to, mover);
}

/* What the character of ThinkTransporter does at the events of its life. */
s32 HandleTransporterEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    NodeLists *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            FillData((u8 *)own, 0, sizeof(Chase));
            FillData((u8 *)&own->others, 0, sizeof(own->others));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            } else {
                AddNode(&own->others, node);
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            s32 sector;

            *(s32 *)arg = !(object->flags & 0x20) && object->ground != NULL &&
                                  (sector = OBJECT_SECTOR(object)) >= 0 &&
                                  (g_world->level->sectors + sector)->flags << 24 < 0
                              ? 0
                              : 6;
        } else {
            return ThinkTransporter(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0 && mover->leader == mover) {
            PowerCost *power = BeginPowerUse(mover->side, mover->unit);
            Mover other;
            s32 i;
            MapPos pos;

            mover->cost = power->cost + power->costPerStep * (s16)power->range;
            mover->distance = (s16)power->range;
            other.side = mover->side;
            other.leader = mover;
            other.from = mover->from;
            for (i = -1; i < 6; i++) {
                if (i < 0) {
                    pos = *other.from;
                    other.index = mover->index;
                } else {
                    pos.x = other.from->x + g_neighbourSteps[i].x;
                    pos.y = other.from->y + g_neighbourSteps[i].y;
                    if (!IsCellOnMap(&pos)) {
                        continue;
                    }
                    other.index = GetCellUnit(other.side, &pos);
                    if (other.index == NO_UNIT) {
                        continue;
                    }
                }
                other.unit = &g_teams[other.side].units[other.index];
                other.info = &g_pieceInfo[other.unit->character];
                SpreadCellDistances(other.from, (u32 (*)())GetPieceMoveCost, (s32)&other);
                mover->from = &pos;
                FindPlans(&other);
            }
            mover->from = other.from;
            SpreadCellDistances(mover->from, (u32 (*)())ComputerMoveCost, (s32)mover);
        }
        break;
    }
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

s32 HasNoneLeft(s32 index)
{
    return g_selectStates[index].flags == 0;
}

s32 IsCharacterOut(s32 index, s32 bit)
{
    return ((g_selectStates[index].flags >> bit) ^ 1) & 1;
}

void RemoveChosenCharacter(s32 index)
{
    s32 current = g_selectStates[index].current;
    u16 flags = g_selectStates[index].flags;

    g_selectStates[index].flags = flags & ~(1 << current);
}
