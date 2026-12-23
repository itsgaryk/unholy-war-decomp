#include "common.h"
#include "u_80034748.h"
#include "lighting.h"
#include "map_board.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "u_80083BBC.h"
#include "draw_2d.h"
#include "message_box.h"
#include "package_file.h"
#include "u_800539F8.h"
#include "camera.h"
#include "swapper_burrower.h"
#include "map_powers.h"
#include "sfx_queue.h"
#include "ui_common.h"
#include "u_80071BFC.h"
#include "weapons.h"
#include "object_update.h"
#include "u_800634F0.h"

/* Tells the player of one side which button picks a piece? */
static __inline__ void DrawHint(s32 side, s32 picture)
{
    if (side == 0) {
        DrawImage(XY(16, 16), 0, picture, 0);
    } else {
        DrawImage(XY(264, 16), 0, picture, 0);
    }
}

/* How to draw something that fades in from the start'th step on: -1 not yet, 2 half transparent.
 * The original's arms lie far from their tests, so this and DRAW_VALUE were loops that run once. */
#define FADE_IN(mode, step, start, length)                                    \
    do {                                                                      \
        s32 time_;                                                            \
                                                                              \
        if ((step) < 20 && (time_ = (step) - (start)) < (length)) {           \
            if (time_ < 0) {                                                  \
                (mode) = -1;                                                  \
            } else {                                                          \
                time_ = (time_ + 1) * 127 / ((length) + 1);                   \
                g_drawColor = GREY(time_);                                     \
                (mode) = 2;                                                   \
            }                                                                 \
        } else {                                                              \
            (mode) = 0;                                                       \
            g_drawColor = 0;                                                   \
        }                                                                     \
    } while (0)

/* The most that fits in a bar: less where the panel has no picture. */
#define BAR_LIMIT(panel) ((panel)->picture != 0 ? 1600 : 1400)

/* Draws a part of a panel, fading in from the start'th step on, and mirrored for the second side. A
 * colour other than 0 goes before that of FADE_IN, and a size of 0 is the picture's own. */
#define DRAW_PART(panel, step, start, colour, x, y, size, picture)            \
    do {                                                                      \
        s32 mode_;                                                            \
                                                                              \
        FADE_IN(mode_, step, start, 4);                                       \
        if (mode_ != -1) {                                                    \
            if (colour) {                                                     \
                g_drawColor = (colour);                                        \
            }                                                                 \
            if ((panel)->side == 0) {                                         \
                DrawImage(POSITION(x, y), size, (s32)(picture), mode_);   \
            } else {                                                          \
                s32 mirrored_ = 320 - (x) - ((size) ? (size) : PICTURE_WIDTH(picture)); \
                                                                              \
                DrawImage(POSITION(mirrored_, y), size, (s32)(picture), mode_); \
            }                                                                 \
        }                                                                     \
    } while (0)

/* Draws a number and the bar for it: kind 1 for the strength, 6 for the second bar below it. */
void DrawPanelBar(SelectPanel *panel, s32 step, s32 x, s32 y, s32 kind)
{
    u8 digits[16];
    Picture *picture;
    SheetRef *numbers;
    s32 start = 1;
    s32 colour;
    s32 amount;
    s32 most;
    s8 bright;
    s32 left;
    s32 mode;

    GetSheetImage((u8 *)&panel->sheets[kind], 0, &picture);
    colour = 0;
    DRAW_PART(panel, step, start, colour, x, y, 0, picture);
    x += 18;
    left = x;
    if (kind == 1) {
        amount = panel->health;
        most = panel->maxHealth;
        bright = !(panel->flags & 2) || (g_time & 3) >= 2;
        colour = 0;
    } else {
        amount = panel->energy;
        most = panel->maxEnergy;
        bright = 1;
        colour = 0;
        if ((panel->flags & 4) && step >= 20) {
            colour = (g_time & 3) >= 2 ? 0x803F3F3F : 0;
        }
    }
    if (amount < 0) {
        amount = 0;
    }
    if (kind == 1) {
        sprintf((char *)digits, g_threeDigitFormat, (amount + 9) / 10);
    } else {
        sprintf((char *)digits, g_threeDigitFormat, amount / 10);
    }
    if (most > BAR_LIMIT(panel)) {
        most = BAR_LIMIT(panel);
        if (amount > most) {
            amount = most;
        }
    }
    if (bright) {
        GetSheetImage((u8 *)&panel->sheets[kind + 1], 0, &picture);
    } else {
        GetSheetImage((u8 *)&panel->sheets[kind + 2], 0, &picture);
    }
    for (; amount > 0; amount -= 100) {
        start++;
        DRAW_PART(panel, step, start, colour, x, y, 0, picture);
        g_drawColor = colour;
        x += 5;
        most -= 100;
    }
    if (most > 0) {
        start++;
        GetSheetImage((u8 *)&panel->sheets[kind + 2], 0, &picture);
        for (; most > 0; most -= 100) {
            start++;
            DRAW_PART(panel, step, start, colour, x, y, 0, picture);
            x += 5;
        }
    }
    FADE_IN(mode, step, 6, 4);
    if (mode != -1) {
        s32 at;
        s32 top;

        numbers = panel->sheets + (kind == 1 ? 14 : 15);
        at = left - 16;
        top = y + 2;
        if (colour) {
            g_drawColor = colour;
        }
        if (panel->side == 0) {
            GetSheetImage((u8 *)numbers, digits[0] - '0', &picture);
            DrawImage(POSITION(at, top), 0, (s32)picture, 2);
            at += PICTURE_WIDTH(picture) + 1;
            GetSheetImage((u8 *)numbers, digits[1] - '0', &picture);
            DrawImage(POSITION(at, top), 0, (s32)picture, 2);
            at += PICTURE_WIDTH(picture) + 1;
            GetSheetImage((u8 *)numbers, digits[2] - '0', &picture);
        } else {
            at = 320 - at;
            GetSheetImage((u8 *)numbers, digits[2] - '0', &picture);
            at -= PICTURE_WIDTH(picture);
            DrawImage(POSITION(at, top), 0, (s32)picture, 2);
            GetSheetImage((u8 *)numbers, digits[1] - '0', &picture);
            at -= PICTURE_WIDTH(picture) + 1;
            DrawImage(POSITION(at, top), 0, (s32)picture, 2);
            GetSheetImage((u8 *)numbers, digits[0] - '0', &picture);
            at -= PICTURE_WIDTH(picture) + 1;
        }
        DrawImage(POSITION(at, top), 0, (s32)picture, 2);
    }
    colour = 0;
    start++;
    GetSheetImage((u8 *)&panel->sheets[kind + 3], 0, &picture);
    DRAW_PART(panel, step, start, colour, x - 1, y, 0, picture);
    start++;
    GetSheetImage((u8 *)&panel->sheets[kind + 4], 0, &picture);
    DRAW_PART(panel, step, start, colour, left, y + 8, x - left, picture);
    g_drawColor = 0;
}

#define DRAW_VALUE(panel, x, y)                                               \
    do {                                                                      \
        if ((panel)->side == 0) {                                             \
            DrawString(POSITION((x) + 82, (y) + 16), (panel)->name, 9, (s32)g_fontSheets); \
        } else {                                                              \
            DrawString(POSITION(238 - (x), (y) + 16), (panel)->name, 9, (s32)g_fontSheets); \
        }                                                                     \
    } while (0)

void DrawSelectPanel(SelectPanel *panel, s32 step, s32 x, s32 y)
{
    Picture *picture;
    s32 mode;
    s32 position;
    s32 second;
    s32 flip;
    s32 i;

    if (panel->side == 0) {
        position = POSITION(x + 16, y + 16);
        flip = 0;
        second = POSITION(x + 48, y + 16);
        panel->sheets = g_leftPanelSheets;
        GetSheetImage((u8 *)panel->sheets, 0, &picture);
    } else {
        position = POSITION(272 - x, y + 16);
        panel->sheets = g_rightPanelSheets;
        GetSheetImage((u8 *)panel->sheets, 0, &picture);
        flip = 8;
        second = position - PICTURE_WIDTH(picture);
    }
    if (panel->picture != 0) {
        FADE_IN(mode, step, 0, 4);
        DrawImage(position, 0, panel->picture, mode | flip);
    }
    if (panel->flags & 1) {
        FADE_IN(mode, step, 4, 6);
        if (mode != -1) {
            DrawImage(second, 0, (s32)picture, 3);
        }
    }
    DrawPanelBar(panel, step, x + 47, y + 26, 1);
    if (panel->maxEnergy != 0) {
        DrawPanelBar(panel, step, x + 38, y + 37, 6);
    }
    FADE_IN(mode, step, 10, 4);
    if (mode != -1 && (!(panel->flags & 2) || (g_time & 3) >= 2)) {
        DRAW_VALUE(panel, x, y);
    }
    g_drawColor = 0;
    if (step >= 20) {
        for (i = 0; i < 3; i++) {
            s32 value = panel->shotCosts[i];

            if (value != -1) {
                GetSheetImage((u8 *)&panel->sheets[i + 11], 0, &picture);
                position = value / 20 + x + 53;
                if (panel->side == 1) {
                    position = 320 - position - PICTURE_WIDTH(picture);
                }
                mode = panel->energy < value ? 4 : 0;
                DrawImage(POSITION(position, y + 37), 0, (s32)picture, mode);
            }
        }
        y += 60;
        if ((g_time & 3) >= 2) {
            for (i = 0; i < 4; i++) {
                if (panel->flags & (8 << i)) {
                    GetSheetImage((u8 *)&g_portraitSheets[3], i, &picture);
                    if (panel->side == 0) {
                        position = POSITION(x + 16, y);
                    } else {
                        position = POSITION(304 - x - PICTURE_WIDTH(picture), y);
                    }
                    DrawImage(position, 0, (s32)picture, 2);
                    y += PICTURE_HEIGHT(picture) + 4;
                }
            }
        }
    }
}

void UpdateSelectPanel(SelectPanel *panel)
{
    SelectState *state = &g_selectStates[panel->side];
    /* Needed for a match: the original leaves room on its stack for it. Its purpose is unknown. */
    s32 unused[2];

    if (state->unk02 == 0) {
        if (g_flags & 0xC00) {
            if (state->unk05 != 0) {
                DrawHint(panel->side, g_portraitSheets[0].id);
                return;
            }
        } else {
            state->unk05 = 0;
        }
        if (panel->health > 0 || state->unk07 != 0) {
            /* One step in the original, probably a macro: nothing is moved across it. */
            do {
                panel->picture = g_portraitSheets[panel->portrait + 4].id;
#ifdef PORT
                /* BUG: values is NULL without a list of its own. The console can read address 0,
                 * Windows can't. Nothing uses the name then. */
                panel->name = state->values != NULL ? state->values[state->current] : 0;
#else
                panel->name = state->values[state->current];
#endif
            } while (0);
            DrawSelectPanel(panel, state->unk07, 0, 0);
            if (panel->health <= 0) {
                state->unk07--;
            } else if (state->unk07 < 20) {
                state->unk07++;
            }
        }
    }
}

__inline__ void FreePanelSheets(void)
{
    func_800401DC(g_leftPanelSheets, 16);
    func_800401DC(g_rightPanelSheets, 16);
}

void BuildPanelSheets(void)
{
    BuildSheets(g_leftPanelSheets, 16, (s32)g_sceneData->unkAC);
    BuildSheets(g_rightPanelSheets, 16, (s32)g_sceneData->unkB0);
}

void UnloadSelectAssets(void)
{
    func_800401DC(g_portraitSheets, 20);
    func_800401DC(g_selectSheets, 8);
    func_800351FC(g_selectModels, 7);
    FREE_SOUNDS(g_selectSounds);
    FreePanelSheets();
}

void LoadSelectAssets(void)
{
    BuildSheets(g_portraitSheets, 20, (s32)g_sceneData->unkA4);
    if (g_portraitSheets[2].id != 0) {
        ((Picture *)g_portraitSheets[2].id)->flags |= 0x400;
    }
    BuildSheets(g_selectSheets, 8, (s32)g_sceneData->unkA8);
    BuildSheets(g_leftPanelSheets, 16, (s32)g_sceneData->unkAC);
    BuildSheets(g_rightPanelSheets, 16, (s32)g_sceneData->unkB0);
    LoadObjects(g_selectModels, 7, 0);
    g_selectSounds = RelocateSfxBank((SfxBank *)(g_fileData + GetFileOffset(g_nextFile++)));
}

Object *CreateSelectModel(s32 index)
{
    return CloneDisplayObject(g_selectModels[index]);
}

s32 GetPortraitSheetId(void)
{
    return g_portraitSheets[2].id;
}

/* Stops a warrior and makes it move sixteen times as fast, until StopRush. */
static __inline__ void StartRush(Object *object, WarriorData *data)
{
    object->velocity.x = object->velocity.y = object->velocity.z = 0;
    data->mover.unk04 = -1;
    data->mover.unk10 = ~data->mover.unk10;
    if (data->mover.unk48 >= 0) {
        data->mover.unk48 = 0;
    }
    data->mover.move = data->side->move;
    SET_MOVER_STEP(&data->mover);
    data->flags |= 0x100;
    data->mover.move.unk08 <<= 4;
    data->mover.move.unk10 <<= 4;
}

void UpdateDasher(Object *object)
{
    WarriorData *data = object->data;
    Dasher *own = data->unk4C0;

    UpdateWarriorState(object, data);
    if (data->unk3F8 == 0) {
        if (own->state == 0) {
            UpdateWarriorWeapons(object, data);
            if (data->unk474[2] != NULL) {
                own->object = data->unk474[2];
                own->state = 1;
                StartRush(object, data);
            }
        } else if (own->state == 1) {
            data->unk3D6 = 2;
            if ((object->flags & 0x40) || (data->flags & 0x20000) ||
                data->mover.effects[5].unk00 != NULL || data->mover.effects[2].unk00 != NULL) {
                own->object->timer = 1;
                own->object = NULL;
                own->state = 2;
                data->mover.unk10 = ~data->mover.unk10;
                data->mover.move.unk08 >>= 4;
                data->mover.move.unk10 >>= 4;
                data->flags &= ~0x100;
            }
        } else if (own->state == 2 && data->unk3D6 == 0) {
            own->state = 0;
        }
    }
    UpdateWarriorEnergy(object, data);
}

s32 ThinkDasher(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Chase *chase = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 busy;
    s32 ready LEFTOVER(0);
    s32 way;
    s32 height;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (chase->unk01 != 3) {
        if (g_settings.unk00 != 0 && (data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy))) {
            SET_CHASE_STATE(chase, 3, 150 + NextRandom() % 150);
        } else {
            ready = IsWeaponReady(data, 0);
            if (ready && IsShotClear(object, data->weapons[0].target)) {
                buttons |= g_actionButtons[0];
            }
        }
    }
    if (HAS_AIM(data, 1) && data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
        (u32)data->weapons[1].unk10 <= 0x7FFF) {
        buttons = g_actionButtons[1];
    }
    if (chase->unk01 == 2) {
        target = PickChaseTarget(object, data, chase);
    } else if (IS_CREATURE_NEAR(object, data, 0xC00) && (buttons |= g_actionButtons[3]) != 0) {
        SET_CHASE_STATE(chase, 0, 0);
        target = data->opponent;
    } else {
        switch (chase->unk01) {
        case 0:
            if (data->opponent != NULL && busy == 0 && enemy->mover.unk10 == 0 &&
                g_settings.unk00 != 0 && !(NextRandom() & 1)) {
                buttons &= ~g_actionButtons[0];
                SET_CHASE_STATE(chase, 3, 150 + NextRandom() % 150);
                break;
            }
            SET_CHASE_STATE(chase, 1, 60 + NextRandom() % 90);
            /* fall through */
        case 1:
            target = ChooseChaseTarget(object, data, chase, GetWeaponRange(data->weapons[0].weapon));
            if (chase->unk08 <= g_time) {
                SET_CHASE_STATE(chase, 0, 0);
            }
            break;
        case 3:
            target = data->opponent;
            if (target == NULL || busy != 0 || enemy->mover.unk10 != 0 || chase->unk08 < g_time) {
                SET_CHASE_STATE(chase, 0, 0);
            } else if (data->opponentDistance <= 0x9FFF &&
                       target->position.y - target->unkC8->position.y <= 0x9FFF &&
                       (s8)CanFireWeapon(object, data->weapons[2].weapon) &&
                       data->energy >= GetWeaponCost(data->weapons[2].weapon)) {
                buttons = g_actionButtons[2];
                SET_CHASE_STATE(chase, 0, 0);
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
                 (!(buttons & g_actionButtons[0]) &&
                  (ready || !IsShotClear(object, data->opponent) || IS_WEAPON_LOADED(data, 0))))) {
                TAKE_OPPONENT(chase, data, target, 15);
                goto follow;
            }
        }
        if (chase->unk01 < 3 && ((object->flags & 0x20) || !(HELD_BUTTONS(data) & g_actionButtons[3])) &&
            object->position.y - object->unkC8->position.y <= 0x31FFF) {
            buttons |= g_actionButtons[3];
        }
    }
    if (target != NULL && target == data->other) {
        buttons &= ~g_actionButtons[3];
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    height = target->position.y - object->position.y;
    if (target == data->opponent) {
        height += 0x14000;
    }
    if (chase->unk01 == 3 || ((way & 0xA0) == 0x20 && delta.y + 0x14000 > 0) || height > 0) {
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

s32 HandleDasherEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Dasher *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            D_801246DC[data->side->side] = UpdateDasher;
            FillData((u8 *)own, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            }
        }
        break;
    case 3:
    case 5:
        HandleDefaultEvent(object, event, arg);
        if (own->state == 1) {
            data->unk3D6 = 0;
            data->flags &= ~0x100;
            data->mover.move.unk08 >>= 4;
            data->mover.move.unk10 >>= 4;
            data->mover.unk10 = ~data->mover.unk10;
            own->object->timer = 1;
            own->object = NULL;
        }
        own->state = 0;
        break;
    case 6:
        if (own->state == 1) {
            return 0xFFFF0007;
        }
        if (own->state == 2) {
            return 0xFFFF000E;
        }
        return HandleDefaultEvent(object, event, arg);
    case 18:
        if (arg != NULL) {
            s32 sector;

            *(s32 *)arg = !(object->flags & 0x20) && object->ground != NULL &&
                                  (sector = OBJECT_SECTOR(object)) >= 0 &&
                                  (g_world->level->sectors + sector)->flags << 24 < 0
                              ? 0
                              : 6;
        } else {
            return ThinkDasher(object, data);
        }
        break;
    case 19:
        break;
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

/* A random distance along one axis, up to four units to each side. */
static __inline__ s32 RandomOffset(void)
{
    return ((NextRandom() & 7) << 12) - 0x4000;
}

/* Ends the charge. With ready set the next one can start at once. */
static __inline__ void StopCharge(Object *object, WarriorData *data, Charger *own, s8 ready)
{
    object->animSpeed = 0x80;
    if (own->flags & CHARGE_STARTED) {
        StopSfx(data->side->sounds, 5, own->sound);
    } else if (own->flags & CHARGE_FULL) {
        StopSfx(data->side->sounds, 6, own->sound);
    }
    own->sound = -1;
    data->flags &= ~0x40000;
    own->time = 0;
    own->used = 0;
    if (ready) {
        own->flags = CHARGE_READY;
    } else {
        own->flags = 0;
    }
}

void UpdateCharger(Object *object)
{
    if (object->unkC2 != 0) {
        /* one of the sparks */
        if (--object->timer == 0) {
            object->updateIndex = 0;
            object->nodeFlags &= 0xFA;
            object->flags |= 4;
        }
    } else {
        WarriorData *data = object->data;
        Charger *own;

        UpdateWarriorState(object, data);
        UpdateWarriorWeapons(object, data);
        own = data->unk4C0;
        if (object->updateIndex == 3 || data->unk3F8 != 0) {
            if (!(data->flags & 0x40000)) {
                StopCharge(object, data, own, 1);
            }
            UpdateWarriorEnergy(object, data);
        } else if (own->flags & CHARGE_FULL) {
            data->mover.input |= 0xF000;
            UpdateWarriorEnergy(object, data);
            if (!(g_time & 3)) {
                Object *trail = CloneDisplayObject(own->models[1]);

                if (trail != NULL) {
                    *(MATRIX *)&trail->rotation = *(MATRIX *)&object->rotation;
                    trail->lastPosition = trail->position;
                    trail->unk74 = trail->unk76 = trail->unk78 = trail->unk7A = 0x180;
                }
            }
        } else {
            UpdateWarriorEnergy(object, data);
            if (own->flags & CHARGE_STARTED) {
                s32 i = 1 << ((object->animSpeed >> 7) - 1);

                while (i--) {
                    if (!((own->used >> i) & 1)) {
                        Object *spark = CloneDisplayObject(own->models[0]);

                        if (spark != NULL) {
                            spark->timer = NextRandom() % 15 + 1;
                            spark->nodeFlags |= NODE_HIDDEN;
                            spark->updateIndex = data->side->side + 1;
                            spark->unkC2 = 1;
                            spark->position.x = object->position.x - RandomOffset();
                            spark->position.y = object->position.y + ((NextRandom() & 3) << 12);
                            spark->position.z = object->position.z - RandomOffset();
                            spark->lastPosition = spark->position;
                            spark->unk74 = spark->unk76 = spark->unk78 = spark->unk7A = 0x180;
                            own->used |= 1 << i;
                        }
                    }
                }
            }
        }
    }
}

void ChargeUp(Object *object)
{
    WarriorData *data = object->data;

    UpdateWarriorInput(object, data);
    if (data->unk3F8 == 0) {
        Charger *own = data->unk4C0;

        ReadAttackButtons(object, data);
        if ((data->flags & 4) && (own->flags & CHARGE_READY)) {
            if (!(own->flags & CHARGE_FULL)) {
                s32 level;

                if (!(own->flags & CHARGE_STARTED)) {
                    own->sound = StartBankSfx(data->side->sounds, 5, -1, -1);
                    own->flags |= CHARGE_STARTED;
                }
                own->time++;
                if (own->time > 10) {
                    level = 3;
                } else if (own->time > 6) {
                    level = 2;
                } else {
                    level = own->time > 2;
                }
                if ((object->animSpeed >> 7) - 1 != level) {
                    SetSfxPitch(data->side->sounds, 5, level * 0x553 + 0x1000, own->sound);
                    object->animSpeed = (level + 1) << 7;
                }
                if (data->mover.input & 0xF000) {
                    Vec3 direction;

                    ButtonsToDirection(&direction, data->mover.input);
                    FaceVelocity(object, &direction, data->mover.unk12);
                }
                data->mover.input &= ~(g_actionButtons[3] | 0xF000);
                if (own->time >= 15) {
                    StopSfx(data->side->sounds, 5, own->sound);
                    own->sound = StartBankSfx(data->side->sounds, 6, -1, -1);
                    object->animSpeed = 0x80;
                    own->used = 0;
                    own->flags = (own->flags | CHARGE_FULL) & ~CHARGE_STARTED;
                }
            }
            if (own->flags & CHARGE_FULL) {
                if (data->energy >= 15) {
                    data->energy -= 15;
                    if (data->mover.input & 0xF000) {
                        ButtonsToDirection(&object->velocity, data->mover.input);
                    }
                    FaceVelocity(object, &object->velocity, data->mover.unk12);
                    object->velocity.x = -FixedMul(data->mover.move.unk14 * 3,
                                                   Sine(object->heading) >> 2, 12);
                    object->velocity.z = -FixedMul(data->mover.move.unk14 * 3,
                                                   Sine(0x400 - object->heading) >> 2, 12);
                    data->mover.input |= 0xF000;
                    data->mover.input &= ~g_actionButtons[3];
                    ApplyInput(object, data);
                    data->flags |= 0x40000;
                } else {
                    StopCharge(object, data, own, 0);
                    data->mover.input = 0;
                    ApplyInput(object, data);
                    data->flags |= 0x80;
                }
            } else {
                data->mover.input = ~g_actionButtons[3];
                ApplyInput(object, data);
            }
            data->flags &= ~0xE;
            return;
        }
        StopCharge(object, data, own, !(data->flags & 4));
    }
    ApplyInput(object, data);
}

/* Whether a charge would get to a target: sets the flag that makes CanReachObject only ask. */
#define TEST_CHARGE(result, own, object, target)                                                   \
    {                                                                                              \
        (own)->flags |= CHARGE_TEST;                                                               \
        (result) = CanReachObject(object, target, -1);                                             \
        (own)->flags &= ~CHARGE_TEST;                                                              \
    }

s32 ThinkCharger(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Charger *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 busy;
    s8 rush = 0;
    s32 way;
    s32 charge;
    s32 range LEFTOVER(0);
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (own->chase.unk01 == 6 && busy == 0 && data->opponent != NULL &&
                IS_WEAPON_LOADED(data, 0) &&
                GetWeaponRange(data->weapons[0].weapon) >= data->opponentDistance &&
                IS_LEAVING(object, data->opponent, &delta)) ||
               IS_CREATURE_NEAR(object, data, 0x400)) {
        if (g_settings.unk00 != 0) {
            rush = 1;
        }
        SET_CHASE_STATE(&own->chase, 0, 0);
        target = data->opponent;
    } else {
        switch (own->chase.unk01) {
        case 4:
            if (own->chase.target == data->other) {
                target = own->chase.target;
                if (target != NULL && g_settings.unk00 == 2) {
                    rush = 1;
                }
            } else {
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            /* fall through */
        case 0:
            if (target == NULL) {
                if (data->other != NULL && GetPickupSlot(data->other) != 5) {
                    SET_CHASE(&own->chase, 4, 0, target = data->other, 0);
                } else if (busy != 0 || (data->energy < data->side->maxEnergy >> 2 &&
                                         own->chase.nodes.count != 0)) {
                    SET_CHASE_STATE(&own->chase, 6, 0);
                    target = PickChaseTarget(object, data, &own->chase);
                }
            }
            if (data->opponent == NULL || busy != 0 || enemy->mover.unk10 != 0 ||
                (data->mover.unk10 == 0 && data->energy < data->side->maxEnergy >> 2)) {
                break;
            }
            TEST_CHARGE(charge, own, object, data->opponent);
            if (target == NULL && charge != 0) {
                range = GetWeaponRange(data->weapons[0].weapon);
                if (range < data->opponentDistance) {
                    target = data->opponent;
                }
            }
            if (data->opponentDistance <= 0x3C000 && charge > 0 && !(data->flags & 0x20)) {
                buttons |= g_actionButtons[1];
                SET_CHASE(&own->chase, 3, 0, target = data->opponent, 0);
            }
            if (target != NULL) {
                break;
            }
            if (charge <= 0) {
                if (!(HAS_AIM(data, 0) && data->energy >= GetWeaponCost(data->weapons[0].weapon) &&
                      (u32)data->weapons[0].unk10 < GetWeaponRange(data->weapons[0].weapon))) {
                    target = data->opponent;
                    if (target != NULL && g_settings.unk00 == 2) {
                        rush = 1;
                    }
                }
                break;
            }
            if (data->opponentDistance >= range >> 1 || own->chase.nodes.count == 0) {
                break;
            }
            SET_CHASE_STATE(&own->chase, 6, 0);
            /* fall through */
        case 6:
            target = PickChaseTarget(object, data, &own->chase);
            if (busy == 0 && data->opponent != NULL && enemy->mover.unk10 == 0 &&
                (data->mover.unk10 != 0 || data->energy >= data->side->maxEnergy >> 2)) {
                TEST_CHARGE(charge, own, object, data->opponent);
                if (charge > 0 || GetWeaponRange(data->weapons[0].weapon) < data->opponentDistance) {
                    SET_CHASE_STATE(&own->chase, 0, 0);
                }
            } else if (!(data->flags & 0x20) &&
                       ((busy < 0 && data->opponentDistance <= 0x27FFF) ||
                        (busy == 0 && data->opponent != NULL && data->opponentDistance <= 0x63FFF &&
                         IsShotClear(data->opponent, object)))) {
                target = (Object *)FindRetreatPlace(object, data->opponent, &own->chase, 0x4B000);
                if (target != NULL) {
                    own->chase.target = target;
                    own->chase.until = g_time + 15;
                    if (g_settings.unk00 != 0) {
                        buttons |= g_actionButtons[1];
                    }
                    if (busy == 0 && g_settings.unk00 == 2) {
                        delta.x = target->position.x - object->position.x;
                        delta.y = target->position.y - object->position.y;
                        delta.z = target->position.z - object->position.z;
                        if (FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) >
                            0xE1000) {
                            buttons |= g_actionButtons[2];
                        }
                    }
                }
            }
            break;
        case 3:
            target = own->chase.target;
            if (target == data->opponent && (own->flags & (CHARGE_STARTED | CHARGE_FULL))) {
                charge = 0;
                if (busy == 0 && enemy->mover.unk10 == 0) {
                    TEST_CHARGE(charge, own, object, target);
                }
                if (charge > 0) {
                    own->chase.unk08 = g_time + 30;
                } else if (own->chase.unk08 < g_time) {
                    goto stop;
                }
                buttons |= g_actionButtons[1];
                break;
            }
        stop:
            target = NULL;
            SET_CHASE_STATE(&own->chase, 0, 0);
            break;
        }
    }
    if ((object->flags & 0x20) && !(own->flags & (CHARGE_STARTED | CHARGE_FULL)) &&
        data->mover.unk04 >= 0) {
        buttons |= g_actionButtons[3];
    }
    way = 0;
    if (target != NULL) {
        goto follow;
    }
search:
    if (data->opponent != NULL && !(buttons & g_actionButtons[3])) {
        delta.x = data->opponent->position.x - object->position.x;
        delta.y = data->opponent->position.y - object->position.y;
        delta.z = data->opponent->position.z - object->position.z;
        heading = DirectionToButtons(&delta, &buttons);
        if (IS_HEADING_FOR(object, heading)) {
            buttons &= 0xFFFF0FFF;
        }
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    if ((way & 0x1400) && g_settings.unk00 != 0) {
        way &= ~0x20;
        if (!(data->flags & 0x20) || (own->flags & (CHARGE_STARTED | CHARGE_FULL))) {
            buttons |= g_actionButtons[1];
        }
    }
    if (!(own->flags & (CHARGE_STARTED | CHARGE_FULL))) {
        if (object->flags & 0x20) {
            if (way & 8) {
                buttons |= g_actionButtons[3];
            }
        } else {
            if ((own->chase.unk00 & 2) && g_settings.unk00 == 2 && buttons == 0) {
                buttons = g_actionButtons[2];
            }
            STEER_CLIMB(data, way, &delta, buttons, 0x238)
        }
        if ((way & 0x80) &&
            FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x18FFF) {
            goto search;
        }
    }
    buttons |= GetPathStepButtons(&object->position);
end:
    if (own->chase.unk01 != 3) {
        if (rush && ((own->flags & (CHARGE_STARTED | CHARGE_FULL)) || !(data->flags & 0x20)) &&
            !(way & 8) && !(buttons & g_actionButtons[3]) &&
            FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) > 0x64000 &&
            (!(way & 0x80) ||
             (delta.x == target->position.x - object->position.x &&
              delta.z == target->position.z - object->position.z) ||
             FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) > 0xE1000) &&
            (!(buttons & 0xF000) || IS_SAME_WAY(object->heading, ButtonsToDirection(&delta, buttons)))) {
            buttons |= g_actionButtons[1];
        }
        if (HAS_AIM(data, 0) && data->energy >= GetWeaponCost(data->weapons[0].weapon) &&
            (u32)data->weapons[0].unk10 < GetWeaponRange(data->weapons[0].weapon)) {
            buttons |= g_actionButtons[0];
            buttons &= ~g_actionButtons[1];
        }
        if (g_settings.unk00 != 0 && HAS_SURE_AIM(data, 2) &&
            data->energy >= GetWeaponCost(data->weapons[2].weapon) &&
            (u32)data->weapons[2].unk10 <= 0x13FFF) {
            buttons |= g_actionButtons[2];
            buttons &= ~g_actionButtons[1];
        }
    }
    own->chase.unk00 &= ~2;
    return buttons;
}

s32 HandleChargerEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Charger *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            D_8011DCB4[data->side->side] = ChargeUp;
            D_801246DC[data->side->side] = UpdateCharger;
            own->flags = CHARGE_READY;
            own->time = 0;
            own->used = 0;
            object->unkC2 = 0;
            FillData((u8 *)own, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            }
        }
        break;
    case 1:
        data->side->shotCosts[1] = 15;
        LoadObjects(own->models, 2, object->flags & 0x8000);
        if (own->models[1] != NULL) {
            own->models[1]->flags |= 0x02000000;
        }
        break;
    case 2:
        if (own->models[0] != NULL) {
            func_800351FC(own->models, 2);
        }
        break;
    case 3:
    case 4:
    case 5:
    case 9:
        HandleDefaultEvent(object, event, arg);
        StopCharge(object, data, own, 1);
        break;
    case 8: {
        s32 *values = arg;

        QueueBankSfx(data->side->sounds, 7);
        ShakeCamera(0x5000);
        values[0] = 250;
        values[1] = 0x3000;
        values[2] = 0x1000;
        break;
    }
    case 6:
        if (own->flags & CHARGE_STARTED) {
            return 0xFFFF0006;
        }
        if (own->flags & CHARGE_FULL) {
            return 0xFFFF000C;
        }
        break;
    case 11: {
        s32 buttons = HandleDefaultEvent(object, event, arg);

        if (own->flags & CHARGE_FULL) {
            buttons &= ~g_actionButtons[3];
        }
        return buttons;
    }
    case 16:
        if (((s16 *)arg)[2] == 0 && !(object->flags & 0x20)) {
            own->chase.unk00 |= 2;
        }
        break;
    case 18: {
        s32 value;

        if (arg == NULL) {
            return ThinkCharger(object, data);
        }
        value = 0;
        if (!(own->flags & CHARGE_TEST)) {
            value = (own->chase.unk01 != 3) * 2;
        }
        *(s32 *)arg = value;
        break;
    }
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0 &&
            (mover->powerResult = TryPowerOnCell((MapPos *)mover->to, &mover->cost)) != 0) {
            MapPos pos;
            MapPos *home;

            if ((mover->flags & 0x88) ||
                (home = &pos, GetBaseCell(home, 1 - mover->side) &&
                                  CountCellSteps(home, (MapPos *)mover->to) == 1) ||
                (home = NULL, g_targetCellCount != 0)) {
                s32 score;

                if ((mover->flags & 0x88) || home != NULL) {
                    if (!(mover->flags & 0x88) && mover->side == g_match.state.side &&
                        g_match.state.actionsLeft == 1) {
                        break;
                    }
                    score = 0x32000;
                } else {
                    score = -mover->unk18;
                }
                AddPlan(mover, (MapPos *)mover->to, mover->distance, 2, score);
            }
        }
        break;
    }
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

void UpdateShrinks(WarriorData *data)
{
    Shrinker *own = data->unk4C0;
    Shrink *shrink = own->shrinks;
    s32 i;

    for (i = 0; i < 3; i++, shrink++) {
        s32 scale;

        switch (shrink->state) {
        case 0:
            if (data->unk474[1] != NULL) {
                shrink->total = data->unk474[1]->timer;
                data->unk474[1] = NULL;
                shrink->state = 1;
                shrink->time = shrink->total;
            }
            break;
        case 1:
            shrink->time--;
            scale = (shrink->time << 12) / shrink->total;
            scale = FixedMul(scale, scale, 12);
            scale = FixedMul(0xAAB, scale, 12) + 0x555;
            ScaleLighting(scale, scale);
            if (shrink->time == 0) {
                shrink->state = 2;
                shrink->time = shrink->total;
            }
            break;
        case 2:
            shrink->time--;
            scale = (shrink->time << 12) / shrink->total;
            scale = FixedMul(scale, scale, 12);
            scale = 0x1000 - scale;
            scale = FixedMul(0xAAB, scale, 12) + 0x555;
            ScaleLighting(scale, scale);
            if (shrink->time == 0) {
                shrink->state = 0;
            }
            break;
        }
    }
}

s32 ThinkShrinker(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Shrinker *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 busy;
    s32 ready;
    s32 way;
    s32 distance;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (data->opponent != NULL) {
        enemy = data->opponent->data;
        if (enemy->mover.totals[7] != 0) {
            if (own->chase.unk01 != 3) {
                SET_CHASE_STATE(&own->chase, 3, 0);
            }
        } else if (own->chase.unk01 == 3 && busy != 0) {
            SET_CHASE_STATE(&own->chase, 0, 0);
        }
    }
    if (own->chase.unk01 < 3) {
        if (busy == 0 && IS_OPPONENT_OPEN(data, enemy) &&
            (data->mover.unk0A != 0 || (data->opponentDistance <= 0x14000 && (NextRandom() & 0x3F) < 4))) {
            SET_CHASE_STATE(&own->chase, 3, 90 + NextRandom() % 150);
        }
        ready = IsWeaponReady(data, 0);
        if (ready && IsShotClear(object, data->weapons[0].target)) {
            buttons |= g_actionButtons[0];
        }
    }
    if (HAS_SURE_AIM(data, 1) && data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
        (u32)data->weapons[1].unk10 <= 0x13FFF) {
        buttons = g_actionButtons[1];
        ready = 0;
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               IS_CREATURE_NEAR(object, data, 0xC00)) {
        SET_CHASE_STATE(&own->chase, 0, 0);
        target = data->opponent;
    } else {
        switch (own->chase.unk01) {
        case 0:
            SET_CHASE_STATE(&own->chase, 1, 90 + NextRandom() % 210);
            /* fall through */
        case 1:
            target =
                ChooseChaseTarget(object, data, &own->chase, GetWeaponRange(data->weapons[0].weapon));
            if (g_settings.unk00 == 2 && buttons == 0 && target != NULL && data->opponent != NULL &&
                target != data->opponent && !(object->flags & 0x20) && busy == 0 &&
                data->opponentDistance <= 0x1E000 && IS_LEAVING(object, data->opponent, &delta)) {
                buttons = g_actionButtons[2];
            }
            if (own->chase.unk08 >= g_time) {
                break;
            }
            if (g_settings.unk00 == 0 || own->others.count == 0 || (NextRandom() & 1)) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            } else {
                target = PickNode(&own->others);
                SET_CHASE(&own->chase, 4, 0, target, 0);
            }
            break;
        case 4:
            target = own->chase.target;
            delta.x = target->position.x - object->position.x;
            delta.y = target->position.y - object->position.y;
            delta.z = target->position.z - object->position.z;
            distance = FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12);
            if (busy == 0 && IS_OPPONENT_OPEN(data, enemy) &&
                (data->mover.unk0A != 0 ||
                 (data->opponentDistance <= 0x13FFF && (NextRandom() & 0x3F) < 4))) {
                target = data->opponent;
                SET_CHASE_STATE(&own->chase, 3, 90 + NextRandom() % 150);
            } else if (data->other != NULL && data->otherDistance <= 0x13FFF &&
                       FixedMul(data->otherDistance, data->otherDistance, 12) < distance) {
                target = data->other;
            } else if (distance <= 0x18FFF) {
                target = NULL;
                if (!(object->flags & 0x20) &&
                    data->energy >= GetWeaponCost(data->weapons[2].weapon)) {
                    buttons |= g_actionButtons[2];
                    SET_CHASE_STATE(&own->chase, 0, 0);
                }
            }
            break;
        case 3:
            target = data->opponent;
            if (target == NULL || (enemy->flags & 0x40000) ||
                (own->chase.unk08 < g_time && data->mover.unk0A == 0 &&
                 !(buttons & g_actionButtons[1]))) {
                SET_CHASE_STATE(&own->chase, 0, 0);
                ready = 0;
            } else if (data->opponentDistance <= 0x9FFF) {
                target = NULL;
            }
            break;
        }
    }
    if ((object->flags & 0x20) && data->mover.unk04 >= 0) {
        buttons |= g_actionButtons[3];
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
            if (target == NULL && own->chase.unk01 < 2) {
                if (g_settings.unk00 != 0 && !(object->flags & 0x20) &&
                    !(HELD_BUTTONS(data) & g_actionButtons[3])) {
                    buttons |= g_actionButtons[3];
                }
                if (object->heading == object->targetHeading &&
                    IS_TURN_DUE(object, data, buttons, ready, 0)) {
                    TAKE_OPPONENT(&own->chase, data, target, 15);
                    goto follow;
                }
            }
        }
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    if (object->flags & 0x20) {
        if (way & 8) {
            buttons |= g_actionButtons[3];
        }
    } else if ((own->chase.unk00 & 2) && g_settings.unk00 == 2 && buttons == 0 &&
               !(NextRandom() & 1)) {
        buttons |= g_actionButtons[2];
    } else {
        STEER_CLIMB(data, way, &delta, buttons, 0x238)
    }
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= GetPathStepButtons(&object->position);
end:
    own->chase.unk00 &= ~2;
    return buttons;
}

s32 HandleShrinkerEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Shrinker *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 1:
        BuildSheets(own->log.sheets, 5, data->side->unkB8);
        break;
    case 2:
        func_800401DC(own->log.sheets, 5);
        if (own->model != NULL) {
            func_800351FC(&own->model, 1);
        }
        break;
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            D_801246DC[data->side->side] = UpdateShrinker;
            own->log.place = data->side->side != 1 ? 2 : 0;
            own->log.yOffset = 2;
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
    case 16:
        UpdateShrinks(data);
        if (((s16 *)arg)[2] == 0 && !(object->flags & 0x20)) {
            own->chase.unk00 |= 2;
        }
        break;
    case 17:
        if (arg == NULL) {
            return 1;
        }
        own->target = arg;
        if (CheckMashPress(own->timers, 1 - data->side->side)) {
            s32 amount = NextRandom() % 3 * 8 + 8;

            AddHitMark(&own->log, 0, (own->target->timer + 7) / 8);
            if ((own->target->timer -= amount) <= 0) {
                own->target->timer = 0;
                return 1;
            }
        }
        return 0;
    case 15:
        if (own->target != NULL) {
            DrawHealthBar(&own->log, own->target->timer, 8);
            own->target = NULL;
        } else {
            own->log.next = 0;
            own->log.used = 0;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return ThinkShrinker(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if (mover->flags & 2) {
            mover->powerResult = TryPowerOnCell((MapPos *)mover->to, &mover->cost);
            if (mover->powerResult != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;
                TeamUnit *self;
                s32 taken;
                s32 value;

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &g_match.teams[side].units[unit];
                taken = (u32)mover->powerResult >> 16;
                if (taken > piece->health) {
                    taken = piece->health;
                }
                value = ((piece->maxHealth - (piece->health - taken)) << 12) / piece->maxHealth *
                            g_characters[piece->character].unk3E * 3 >>
                        1;
                self = mover->unit;
                taken += self->health;
                if (taken > self->maxHealth) {
                    taken = self->maxHealth;
                }
                taken -= self->health;
                if (taken != 0) {
                    value += (taken << 12) / self->maxHealth *
                             g_characters[self->character].unk3E;
                }
                RateAttackMove(mover, value);
            }
        }
        break;
    }
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

void UpdateShrinker(Object *object)
{
    WarriorData *data = object->data;

    UpdateWarriorState(object, data);
    UpdateWarriorWeapons(object, data);
    UpdateShrinks(data);
    UpdateWarriorEnergy(object, data);
}

s32 CheckSameGround(Object *object, Object *other)
{
    if (other->flags & 0x04000000) {
        if (object->ground != NULL) {
            s32 sector = OBJECT_SECTOR(object);

            if (sector >= 0 && other->ground != NULL) {
                s32 otherSector = OBJECT_SECTOR(other);

                if (otherSector >= 0) {
                    if (((g_world->level->sectors + otherSector)->flags >> 3) == 0) {
                        if (g_world->level->sectors[sector].unk00 ==
                                g_world->level->sectors[otherSector].unk00 &&
                            ((object->flags & 0x20) ||
                             (u32)(object->position.y - other->position.y + 0x3000) <= 0x6000)) {
                            return 1;
                        }
                        return -1;
                    }
                }
            }
        }
    }
    return 0;
}

s32 ThinkHopper(Object *object, WarriorData *data) /* Name guessed. */
{
    s32 buttons = 0;
    Dasher *own = data->unk4C0;
    WarriorData *enemy;
    Object *target;
    s32 busy;
    s32 range;
    s32 ready;
    s32 way; /* and before that what CheckSameGround returns: the match needs one variable */
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    range = GetWeaponRange(data->weapons[0].weapon);
    target = NULL;
    ready = 0;
    if (own->chase.unk01 < 2) {
        if (g_settings.unk00 != 0 && busy == 0 && data->opponent != NULL &&
            (CheckSameGround(object, data->opponent) != 0 ||
             (!(data->opponent->flags & 0x4000000) &&
              (data->mover.unk10 != 0 ||
               (enemy->side->character == 11 && enemy->unk3D6 > 0 && enemy->mover.unk10 == 0) ||
               (enemy->side->character != 8 && data->opponentDistance <= (range * 3 >> 2) - 0x5000 &&
                data->opponent->position.y < object->position.y && !(NextRandom() & 0xFF)))))) {
            SET_CHASE_STATE(&own->chase, 3, 90 + NextRandom() % 150);
        } else {
            ready = IsWeaponReady(data, 0);
            if (ready && IsShotClear(object, data->weapons[0].target)) {
                buttons |= g_actionButtons[0];
            }
        }
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (own->chase.unk01 < 3 &&
               (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
                IS_CREATURE_NEAR(object, data, 0xE00))) {
        SET_CHASE_STATE(&own->chase, 0, 0);
        target = data->opponent;
    } else {
        switch (own->chase.unk01) {
        case 0:
            if (g_settings.unk00 != 0 && data->opponent != NULL &&
                CheckSameGround(object, data->opponent) != 0) {
                goto dash;
            }
            SET_CHASE_STATE(&own->chase, 1, 90 + NextRandom() % 210);
            /* fall through */
        case 1:
            if (ChooseDefence(object, data, 30, 1) >= 2) {
                target = (Object *)FindRetreatPlace(object, data->threat, &own->chase, 0x4B000);
                if (target != NULL) {
                    own->chase.target = target;
                    own->chase.until = g_time + 15;
                    break;
                }
            }
        seek:
            target = ChooseChaseTarget(object, data, &own->chase, range * 3 >> 1);
            if (own->chase.unk08 < g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            break;
        case 3:
        dash:
            target = data->opponent;
            if (busy != 0 || target == NULL || enemy->mover.unk10 != 0 ||
                own->chase.unk08 < g_time) {
                goto stop;
            }
            if (!(target->flags & 0x4000000) &&
                data->energy < GetWeaponCost(data->weapons[1].weapon)) {
                goto seek;
            }
            if (data->opponentDistance >= 0x7800 || target->position.y >= object->position.y ||
                CheckSameGround(object, data->opponent) <= 0) {
                break;
            }
            if (g_settings.unk00 == 0) {
                if (HAS_AIM(data, 0) && data->energy >= GetWeaponCost(data->weapons[0].weapon) &&
                    (u32)data->weapons[0].unk10 < GetWeaponRange(data->weapons[0].weapon) &&
                    IsShotClear(object, data->weapons[0].target)) {
                    buttons |= g_actionButtons[0];
                }
                goto seek;
            }
            if (own->state == 1 && !(HELD_BUTTONS(data) & g_actionButtons[3])) {
                buttons |= g_actionButtons[3];
            }
            SET_CHASE_STATE(&own->chase, 4, 90 + NextRandom() % 210);
            break;
        case 4:
            if (object->flags & 0x20) {
                if (data->opponent == NULL) {
                    goto stop;
                }
                if (data->opponentDistance <= 0xC000) {
                    if (own->state == 1 && !(HELD_BUTTONS(data) & g_actionButtons[3])) {
                        buttons |= g_actionButtons[3];
                        break;
                    }
                    if (own->state == 0 || (own->state == 2 && data->mover.unk48 > 0)) {
                        goto stop;
                    }
                    break;
                }
            }
            if (data->opponent == NULL || (way = CheckSameGround(object, data->opponent)) == 0 ||
                own->chase.unk08 < g_time) {
            stop:
                SET_CHASE_STATE(&own->chase, 0, 0);
            } else if (data->opponentDistance > 0xC000 || way < 0) {
                SET_CHASE_STATE(&own->chase, 3, 0);
                target = data->opponent;
            } else {
                buttons |= g_actionButtons[2];
            }
            break;
        }
    }
    if (((object->flags & 0x20) && own->state == 0) ||
        (!(object->flags & 0x20) && own->chase.unk01 != 4 &&
         !(HELD_BUTTONS(data) & g_actionButtons[3]))) {
        buttons |= g_actionButtons[3];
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
        buttons &= 0xFFFF0FFF;
        if (IS_HEADING_FOR(object, heading) && target == NULL && own->chase.unk01 < 2 &&
            object->heading == object->targetHeading && own->state == 1 &&
            !(HELD_BUTTONS(data) & 0xF000) &&
            (!(NextRandom() & 3) ||
             (!(buttons & g_actionButtons[0]) &&
              (ready || !IsShotClear(object, data->opponent) || IS_WEAPON_LOADED(data, 0))))) {
            TAKE_OPPONENT(&own->chase, data, target, 15);
            goto follow;
        }
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    if ((way & 0x88) && (object->flags & 0x20) && own->state == 1 &&
        ((way & 8) || (own->chase.unk01 != 3 && target->unk50 != 3 &&
                       target->position.y < object->position.y)) &&
        !(HELD_BUTTONS(data) & g_actionButtons[3]) &&
        FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x9000) {
        buttons |= g_actionButtons[3];
    }
    if (own->chase.unk01 != 4 && !(way & 8) && HAS_SURE_AIM(data, 1) &&
        data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
        (u32)data->weapons[1].unk10 <= 0xBFFF &&
        (s8)CanFireWeapon(object, data->weapons[1].weapon) &&
        (data->weapons[1].target != data->opponent ||
         !(data->weapons[1].target->flags & 0x4000000))) {
        buttons &= ~g_actionButtons[0];
        buttons |= g_actionButtons[1];
    }
    if ((way & 0x80) && own->chase.unk01 != 3 &&
        FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= GetPathStepButtons(&object->position);
end:
    return buttons;
}

/* Lets a warrior down that is too high above the ground. */
static __inline__ void SinkTo(WarriorData *data, Hopper *own, s32 height)
{
    data->mover.unk04 = -1;
    data->mover.move.unk08 = own->climb;
    if (data->mover.unk48 < -height) {
        data->mover.move.unk08 = 0;
        data->mover.unk48 = -height;
    }
}

/* The events of the character of ThinkHopper, which hovers at a height above the ground. */
s32 HandleHopperEvent(Object *object, s32 event, void *arg) /* Name guessed. */
{
    WarriorData *data;
    Hopper *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 1:
        BuildSheets(own->log.sheets, 5, data->side->unkB8);
        break;
    case 2:
        func_800401DC(own->log.sheets, 5);
        break;
    case 6: {
        s32 result = HandleDefaultEvent(object, event, arg);

        if ((result & 0xFFFF) == 8 && own->hover < HOVER_RISE) {
            result = 0xFFFF000C;
        }
        return result;
    }
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            data->side->flags |= 0x20;
            own->log.place = data->side->side != 1 ? 2 : 0;
            own->log.yOffset = -1;
            own->climb = data->mover.move.unk08;
            FillData((u8 *)own, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            }
        }
        break;
    case 10:
        if (object->flags & 0x20) {
            Object *found[2];

            g_nearHandlers[object->kind](object, found, 0);
            if (found[0] != NULL) {
                Vec3 delta;

                delta.x = found[0]->position.x - object->position.x;
                delta.y = found[0]->position.y - object->position.y;
                delta.z = found[0]->position.z - object->position.z;
                if (EstimateLength(delta.x, delta.y, delta.z) < 0x32000) {
                    FaceVelocity(object, &delta, data->mover.unk12);
                    return 0;
                }
            }
        }
        break;
    case 3:
        HandleDefaultEvent(object, event, arg);
        data->side->flags &= ~0x20;
        break;
    case 11: {
        s8 held = data->flags & 1;
        s32 buttons = HandleDefaultEvent(object, event, arg);

        if (g_flags & 2) {
            return buttons;
        }
        if (object->flags & 0x20) {
            s32 height;

            if (data->unk3F8 != 0 || (object->flags & 0x4000000)) {
                if (data->mover.unk48 > 0) {
                    data->mover.unk04 = -1;
                    data->mover.unk48 = 0;
                }
                data->mover.move.unk08 = own->climb;
                return buttons & ~g_actionButtons[3];
            }
            height = object->position.y - object->unkC8->position.y -
                     data->mover.totals[2] * data->side->unkB6;
            if (own->hover == HOVER_OFF) {
                if (height >= 0 || object->lastStep.y <= 0) {
                    data->mover.unk48 = 0;
                    if ((buttons & g_actionButtons[3]) && !held) {
                        buttons &= ~g_actionButtons[3];
                        own->hover = HOVER_RISE;
                        data->mover.unk04 = -1;
                        data->mover.move.unk08 = own->climb;
                        data->flags |= 1;
                    } else {
                        buttons |= g_actionButtons[3];
                        if (height > 0x800) {
                            SinkTo(data, own, height);
                        } else {
                            data->mover.move.unk08 = 0;
                        }
                        own->hover = HOVER_KEEP;
                    }
                } else {
                    buttons |= g_actionButtons[3];
                    data->mover.move.unk08 = 0;
                }
            } else if (own->hover == HOVER_KEEP) {
                if ((buttons & g_actionButtons[3]) && !held) {
                    own->hover = HOVER_RISE;
                    buttons &= ~g_actionButtons[3];
                    data->mover.unk04 = -1;
                    data->mover.unk48 = 0;
                    data->mover.move.unk08 = own->climb;
                    data->flags |= 1;
                } else {
                    buttons |= g_actionButtons[3];
                    if (height > 0x800) {
                        SinkTo(data, own, height);
                    } else if (height < -0x800) {
                        data->mover.unk04 = 1;
                    } else {
                        data->mover.unk04 = -1;
                        data->mover.unk48 = 0;
                        data->mover.move.unk08 = 0;
                    }
                }
            } else if (own->hover == HOVER_RISE) {
                if (data->mover.unk48 > 0 && -data->mover.move.unk08 >= data->mover.unk48) {
                    buttons |= g_actionButtons[3];
                    own->hover = HOVER_KEEP;
                } else {
                    buttons &= ~g_actionButtons[3];
                }
            }
        } else {
            own->hover = HOVER_OFF;
            if (held) {
                buttons &= ~g_actionButtons[3];
            }
        }
        return buttons;
    }
    case 17: {
        s32 side;

        if (arg == NULL) {
            return 1;
        }
        own->target = arg;
        if (object->flags & 0x4000000) {
            side = data->side->side;
        } else {
            side = 1 - data->side->side;
        }
        own->log.place = side != 0 ? 2 : 0;
        if (CheckMashPress(own->timers, side)) {
            s32 amount = NextRandom() % 3 * 8 + 8;

            AddHitMark(&own->log, 0, (own->target->timer + 7) / 8);
            if ((own->target->timer -= amount) <= 0) {
                own->target->timer = 0;
                return 1;
            }
        }
        return 0;
    }
    case 15:
        if (own->target != NULL) {
            DrawHealthBar(&own->log, own->target->timer, 8);
            own->target = NULL;
        } else {
            own->log.next = 0;
            own->log.used = 0;
        }
        break;
    case 18: {
        s32 sector;

        if (arg == NULL) {
            return ThinkHopper(object, data);
        }
        *(s32 *)arg = !(object->flags & 0x20) && object->ground != NULL &&
                              (sector = OBJECT_SECTOR(object)) >= 0 &&
                              (g_world->level->sectors + sector)->flags << 24 < 0
                          ? 0
                          : 5;
        break;
    }
    case 19: {
        Mover *mover = arg;

        if (mover->flags & 2) {
            mover->powerResult = TryPowerOnCell((MapPos *)mover->to, &mover->cost);
            if (mover->powerResult != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;
                s32 value; /* the health, then what the damage is worth */

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &g_match.teams[side].units[unit];
                value = piece->health;
                if ((value < piece->maxHealth - 50 || piece->insaneTurns > 0) && piece->overloadTurns == 0) {
                    if (piece->insaneTurns > 0) {
                        value -= piece->health >> 1;
                    }
                    value = ((piece->maxHealth - value) << 12) / piece->maxHealth *
                                g_characters[piece->character].unk3E >>
                            1;
                    if (mover->unk16 & 8) {
                        value *= 2;
                    }
                    RateAttackMove(mover, value);
                }
            }
        }
        break;
    }
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

void UpdateCarrier(Object *object)
{
    WarriorData *data = object->data;
    Carrier *own = data->unk4C0;

    UpdateWarriorState(object, data);
    if (data->unk3F8 == 0) {
        if (own->state == 0) {
            UpdateWarriorWeapons(object, data);
            if (data->unk474[1] != NULL) {
                own->object = data->unk474[1];
                own->state = 1;
                StartRush(object, data);
            }
        } else if (own->state == 1) {
            data->unk3D6 = 2;
            if ((object->flags & 0x40) || (data->flags & 0x20000) ||
                data->mover.effects[5].unk00 != NULL || data->mover.effects[2].unk00 != NULL) {
                own->object->timer = 1;
                own->object = NULL;
                own->state = 2;
                data->unk3D6 = 60;
                data->mover.unk10 = ~data->mover.unk10;
                data->mover.move.unk08 >>= 4;
                data->mover.move.unk10 >>= 4;
                data->flags &= ~0x100;
            }
        } else if (own->state == 2 && data->unk3D6 == 0) {
            own->state = 0;
        }
    }
    UpdateWarriorEnergy(object, data);
}

s32 ThinkCarrier(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Carrier *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 busy;
    s32 ready LEFTOVER(0);
    s32 way;
    s32 height;
    s32 distance;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (own->chase.unk01 != 3) {
        if (g_settings.unk00 != 0 && (data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy))) {
            SET_CHASE_STATE(&own->chase, 3, 150 + NextRandom() % 150);
        } else {
            ready = IsWeaponReady(data, 0);
            if (ready && IsShotClear(object, data->weapons[0].target)) {
                buttons |= g_actionButtons[0];
            }
        }
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (IS_CREATURE_NEAR(object, data, 0xC00) && (buttons |= g_actionButtons[3]) != 0) {
        SET_CHASE_STATE(&own->chase, 0, 0);
        target = data->opponent;
    } else {
        switch (own->chase.unk01) {
        case 0:
            if (data->opponent != NULL && busy == 0 && enemy->mover.unk10 == 0) {
                u32 chance = NextRandom() & 31;

                if (g_settings.unk00 != 0 && chance < 5 && own->others.first != NULL) {
                    target = PickNode(&own->others);
                    buttons &= ~g_actionButtons[0];
                    SET_CHASE(&own->chase, 4, 0, target, 0);
                    break;
                }
                if (chance < 9 || (g_settings.unk00 != 0 && chance < 23)) {
                    buttons &= ~g_actionButtons[0];
                    SET_CHASE_STATE(&own->chase, 3, 150 + NextRandom() % 150);
                    break;
                }
            }
            SET_CHASE_STATE(&own->chase, 1, 90 + NextRandom() % 210);
            /* fall through */
        case 1:
            target = ChooseChaseTarget(object, data, &own->chase,
                                   GetWeaponRange(data->weapons[0].weapon) >> 2);
            if (own->chase.unk08 <= g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            break;
        case 3:
            target = data->opponent;
            if (target == NULL || busy != 0 || enemy->mover.unk10 != 0 ||
                own->chase.unk08 < g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            } else if (data->opponentDistance <= 0x9FFF &&
                       target->position.y - target->unkC8->position.y <= 0x9FFF &&
                       (s8)CanFireWeapon(object, data->weapons[1].weapon) &&
                       data->energy >= GetWeaponCost(data->weapons[1].weapon)) {
                buttons = g_actionButtons[1];
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            break;
        case 4:
            target = own->chase.target;
            delta.x = target->position.x - object->position.x;
            delta.y = target->position.y - object->position.y;
            delta.z = target->position.z - object->position.z;
            distance = FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12);
            if (g_settings.unk00 == 2 && data->opponent != NULL && data->opponentDistance <= 0x13FFF) {
                target = data->opponent;
                SET_CHASE_STATE(&own->chase, 3, 150 + NextRandom() % 150);
            } else if (data->other != NULL && data->otherDistance <= 0x13FFF &&
                       FixedMul(data->otherDistance, data->otherDistance, 12) < distance) {
                target = data->other;
            } else if (distance <= 0x18FFF) {
                target = NULL;
                if ((s8)CanFireWeapon(object, data->weapons[2].weapon) &&
                    data->energy >= GetWeaponCost(data->weapons[2].weapon)) {
                    buttons = g_actionButtons[2];
                    SET_CHASE_STATE(&own->chase, 0, 0);
                    return 0;
                }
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
            if (target == NULL && own->chase.unk01 < 2 &&
                object->heading == object->targetHeading && !(HELD_BUTTONS(data) & 0xF000) &&
                (!(NextRandom() & 3) ||
                 (!(buttons & g_actionButtons[0]) &&
                  (ready || !IsShotClear(object, data->opponent) || IS_WEAPON_LOADED(data, 0))))) {
                TAKE_OPPONENT(&own->chase, data, target, 15);
                goto follow;
            }
        }
        if (own->chase.unk01 < 3 &&
            ((object->flags & 0x20) || !(HELD_BUTTONS(data) & g_actionButtons[3])) &&
            object->position.y - object->unkC8->position.y <= 0x31FFF) {
            buttons |= g_actionButtons[3];
        }
    }
    if (target != NULL && target == data->other) {
        buttons &= ~g_actionButtons[3];
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    height = target->position.y - object->position.y;
    if (target == data->opponent) {
        height += 0x14000;
    }
    if (own->chase.unk01 == 3 || ((way & 0xA0) == 0x20 && delta.y + 0x14000 > 0) || height > 0) {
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

s32 HandleCarrierEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Carrier *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            D_801246DC[data->side->side] = UpdateCarrier;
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
    case 3:
    case 5:
        HandleDefaultEvent(object, event, arg);
        if (own->state == 1) {
            data->unk3D6 = 0;
            data->flags &= ~0x100;
            data->mover.move.unk08 >>= 4;
            data->mover.move.unk10 >>= 4;
            data->mover.unk10 = ~data->mover.unk10;
            own->object->timer = 1;
            own->object = NULL;
        }
        own->state = 0;
        break;
    case 6:
        if (own->state == 1) {
            return 0xFFFF0006;
        }
        if (own->state == 2) {
            return 0xFFFF000E;
        }
        return HandleDefaultEvent(object, event, arg);
    case 18:
        if (arg != NULL) {
            s32 sector;

            *(s32 *)arg =
                own->state == 2 || (!(object->flags & 0x20) && object->ground != NULL &&
                                    (sector = OBJECT_SECTOR(object)) >= 0 &&
                                    (g_world->level->sectors + sector)->flags << 24 < 0)
                    ? 0
                    : 6;
        } else {
            return ThinkCarrier(object, data);
        }
        break;
    case 19: { /* the same as in HandleBarrierMakerEvent; as an inline function it doesn't match */
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0 && mover->unk18 < 0) {
            MapPos home;

            if (GetBaseCell(&home, mover->side)) {
                s32 i;

                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = mover->from->x + g_neighbourSteps[i].x;
                    pos.y = mover->from->y + g_neighbourSteps[i].y;
                    if (IsCellOnMap(&pos) && ((MAP_CELL(&pos)->untriedSteps & 0x40) ||
                                                GetCellStanding(mover->side, &pos) == 0x40)) {
                        mover->powerResult = TryPowerOnCell(&pos, &mover->cost);
                        if (mover->powerResult != 0 && SimulateCellFights(&pos, mover) < mover->unk18) {
                            AddPlan(mover, &pos, 0, 2, -mover->unk18);
                        }
                    }
                }
            }
        }
        break;
    }
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

/* The colour of something that fades in from the start'th step on. level is < 0 before it. */
#define SET_FADE_LEVEL(level, step, start)                                    \
    {                                                                         \
        if ((step) < 20) {                                                    \
            (level) = (step) - (start);                                       \
            if ((level) < 4) {                                                \
                if ((level) >= 0) {                                           \
                    (level) = ((level) + 1) * 127 / 5;                        \
                    g_drawColor = GREY(level);                                 \
                }                                                             \
            }                                                                 \
        } else {                                                              \
            (level) = 0;                                                      \
        }                                                                     \
    }

void DrawUnitPanels(void)
{
    s32 side;
    s32 i;

    for (side = 0; side < 2; side++) {
        for (i = 0; i < 2; i++) {
            PanelSlot *slot = &g_panelSlots[side][i];

            if (slot->wanted != slot->shown) {
                if (slot->wanted != slot->last) {
                    slot->last = slot->wanted;
                    if ((slot->wanted & 3) == side && ((slot->wanted >> 8) & 7) == 1) {
                        if (side == g_match.state.side) {
                            QueueBankSfx(g_strategySounds, 4);
                        } else {
                            QueueBankSfx(g_strategySounds, 5);
                        }
                    }
                }
                if ((slot->shown & 3) != 2) {
                    slot->direction = -1;
                }
            }
            if (slot->direction != 0) {
                slot->time += slot->direction;
                if (slot->direction < 0) {
                    if (slot->time <= 0) {
                        slot->time = 0;
                        slot->shown = slot->wanted;
                        if ((slot->shown & 3) == side) {
                            slot->direction = 1;
                        }
                    } else if ((slot->wanted & 3) == side && slot->wanted == slot->shown) {
                        slot->direction = 1;
                    }
                } else if (slot->time > 20) {
                    slot->time = 20;
                }
            }
            if (slot->time > 0) {
                SelectPanel panel;
                Picture *picture;
                TeamUnit *unit = &g_teams[side].units[(slot->shown >> 2) & 0x3F];
                s32 x;
                s32 step;
                s32 start;
                s32 level;
                s32 turns;
                s32 marks;

                panel.side = side;
                panel.portrait = unit->character;
                panel.health = unit->health;
                panel.maxHealth = unit->maxHealth;
                panel.maxEnergy = 0;
                panel.flags = 1;
                panel.picture = g_hudSheets[unit->character + 26].id;
                panel.name = g_unitNames[unit->character][unit->number];
                FillData((u8 *)panel.shotCosts, 0xFF, sizeof(panel.shotCosts));
                DrawSelectPanel(&panel, slot->time, 0, i * 60);
                turns = unit->insaneTurns;
                marks = unit->overloadTurns;
                if (turns > 0 || marks > 0) {
                    x = 50;
                    if (side == 0) {
                        step = 11;
                    } else {
                        step = -11;
                        x = 259;
                    }
                    start = 6;
                    if (turns > 0) {
                        if (turns > 3) {
                            turns = 3;
                        }
                        GetSheetImage((u8 *)&g_hudSheets[24], 0, &picture);
                        do {
                            SET_FADE_LEVEL(level, slot->time, start);
                            if (level >= 0) {
                                DrawImage(POSITION(x, i * 60 + 36), 0, (s32)picture, 2);
                            }
                            g_drawColor = 0;
                            start++;
                            x += step;
                        } while (--turns);
                    }
                    if (marks > 0) {
                        GetSheetImage((u8 *)&g_hudSheets[25], 0, &picture);
                        do {
                            SET_FADE_LEVEL(level, slot->time, start);
                            if (level >= 0) {
                                DrawImage(POSITION(x, i * 60 + 36), 0, (s32)picture, 2);
                            }
                            g_drawColor = 0;
                            start++;
                            x += step;
                        } while (--marks);
                    }
                }
                if (side != g_match.state.side) {
                    SET_FADE_LEVEL(level, slot->time, 10);
                    if (level >= 0) {
                        char text[20];
                        s32 kind;

                        if (side == 0) {
                            x = 16;
                            kind = 8;
                        } else {
                            x = 304;
                            kind = 10;
                        }
                        sprintf(text, g_aurFormat, g_teams[side].aur);
                        DrawShadowedText(POSITION(x, 50), (s32)text, kind, (s32)g_fontSheets);
                        g_drawColor = 0;
                    }
                }
            }
        }
    }
}

void ShowAttackMarks(void)
{
    if (g_moveMarks.objects[0] != NULL || g_targetCellCount == 0) {
        if (g_markSound != -1) {
            return;
        }
    } else {
        s32 i;

        for (i = 0; i < g_targetCellCount; i++) {
            Object *mark = CreateMapObject(g_match.state.side + 1);

            if (mark != NULL) {
                Vec3 delta;
                s32 pitch;

                mark->flags |= 0x100;
                GetCellCentre(&g_targetCells[i], &delta);
                VEC_MIDDLE(&mark->position, &g_moveMarks.from, &delta);
                VEC_SUBTRACT(&delta, &g_moveMarks.from);
                pitch = -ArcSine(delta.y, g_map->cellSize) & 0xFFF;
                MakeRotationYX(&mark->rotation, pitch, VectorAngle(delta.z, delta.x));
                g_moveMarks.objects[i] = mark;
            }
        }
    }
    g_markSound = StartBankSfx(g_strategySounds, 15, -1, -1);
}

s32 FindAttackCells(MapPos *from)
{
    s32 i;

    GetCellCentre(from, &g_moveMarks.from);
    g_targetCellCount = 0;
    for (i = 0; i < 6; i++) {
        MapPos to;

        to.x = from->x + g_neighbourSteps[i].x;
        to.y = from->y + g_neighbourSteps[i].y;
        if (IsCellOnMap(&to) && AreCellsAdjacent(from, (CellRef *)&to) &&
            GetCellUnit(1 - g_match.state.side, &to) != NO_UNIT &&
            func_8003A648(g_match.state.side, D_8011BF0C[0]->character, (CellRef *)&to) == 0) {
            g_targetCells[g_targetCellCount++] = to;
        }
    }
    return g_targetCellCount;
}
