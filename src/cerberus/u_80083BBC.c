#include "common.h"
#include "gte.h"
#include "map_board.h"
#include "object_update.h"
#include "fighters.h"
#include "u_800539F8.h"
#include "random_trig.h"
#include "u_8005CCB0.h"
#include "map_powers.h"
#include "u_80083BBC.h"
#include "u_8009D838.h"
#include "draw_2d.h"

static __inline__ s32 NotNegative(s32 value)
{
    if (value < 0) {
        value = 0;
    }
    return value;
}

/* Puts a warrior down where the one stands that holds it, facing the other way. */
static __inline__ void LeaveHolder(Object *object, WarriorData *data)
{
    Object *holder = object->holder;

    if (holder != NULL) {
        Ground *ground;
        Vec3 floor;

        DetachObject(object);
        object->velocity.x = object->velocity.y = object->velocity.z = 0;
        object->flags |= 0x20;
        data->mover.unk05 = 0;
        data->mover.unk48 = 0;
        data->mover.unk04 = -1;
        MakeRotationY(&object->rotation, object->heading + 0x800);
        object->ground = holder->ground;
        if (object->ground != NULL) {
            object->position.x = holder->position.x;
            object->position.z = holder->position.z;
            object->groundIndex = holder->groundIndex;
            object->ground = MoveOverGround(object, &object->groundIndex);
            if (object->ground == NULL) {
                object->position.y += 0x4000;
                SnapToGround(object);
                object->position.y = holder->position.y;
            }
            ground = object->ground;
            if (ground != NULL) {
                ProjectOntoFace(ground, object->groundIndex, &object->position, &floor);
                if (floor.y > object->position.y) {
                    object->position.y = floor.y + 0x800;
                }
            }
        }
    }
}

/* Moves the warrior that swallows its opponent. The one inside and the one outside press buttons
 * against each other: the first pulls Object.unkC2 down to 0 and gets out. */
void UpdateSwallower(Object *object)
{
    WarriorData *data = object->data;
    Swallower *own = data->unk4C0;
    s8 pressed;

    UpdateWarriorState(object, data);
    if (object->holder != NULL || own->times[data->side->side][8] != 0) {
        data->flags &= ~0xA;
    }
    UpdateWarriorWeapons(object, data);
    pressed = (u32)data->flags >> 2 & 1;
    if (object->updateIndex != 3 && data->unk3F8 == 0) {
        Object *other = GetSideObject(1 - data->side->side);

        if (object->holder != NULL) {
            WarriorData *enemy;

            if (own->state != 0 && --own->state == 0) {
                own->state = 15;
            }
            if (own->soundTimer != 0 && --own->soundTimer == 0) {
                Object *clone;

                own->soundTimer = NextRandom() % 13 + 3;
                QueueBankSfx(data->side->sounds, NextRandom() % 3 + 7);
                clone = CloneDisplayObject(own->unkB8[0]);
                if (clone != NULL) {
                    *(MATRIX *)&clone->rotation = *(MATRIX *)&object->rotation;
                    AttachObject(clone, object, NULL, 1);
                    clone->lastPosition = clone->position;
                    clone->unk74 = clone->unk76 = clone->unk78 = clone->unk7A = 0x180;
                }
            }
            object->unkC2 -= own->drainSpeed >> 12;
            if (own->drainSpeed < 0x65000) {
                own->drainSpeed += 0x562;
                if (own->drainSpeed > 0x65000) {
                    own->drainSpeed = 0x65000;
                }
            }
            enemy = other->data;
            if (enemy->unk3F8 == 2 || enemy->unk3F8 == 3) {
                object->unkC2 = 0;
            } else {
                s32 hits = CheckMashPress(own->times[data->side->side], data->side->side) != 0;

                if (CheckMashPress(own->times[enemy->side->side], enemy->side->side)) {
                    hits |= 2;
                }
                if (hits) {
                    s32 x = (object->unkC2 + 99) / 100;

                    if (hits & 1) {
                        object->unkC2 += 100;
                        AddHitMark(&own->log, 0, x);
                    }
                    if (hits & 2) {
                        object->unkC2 -= 100;
                        AddHitMark(&own->log, 1, x);
                    }
                }
            }
            if (object->unkC2 <= 0) {
                own->times[data->side->side][8] = data->side->character == 8 ? -4 : -10;
                LeaveHolder(object, data);
            } else if (object->unkC2 > 2000) {
                object->unkC2 = 2000;
            }
        } else if (other != NULL && other->holder == NULL) {
            if ((own->swallowCooldown == 0 || --own->swallowCooldown == 0) && pressed &&
                !IsSideDefeated(1 - data->side->side)) {
                if (data->energy < 250) {
                    data->flags |= 0x80;
                } else {
                    data->energy -= 250;
                    own->swallowCooldown = 30;
                    QueueBankSfx(data->side->sounds, 5);
                    if (data->flags & 0x20000) {
                        Vec3 position;
                        RotMatrix inverse;
                        Object *part;

swallow:
                        own->soundTimer = 1;
                        own->state = 15;
                        own->log.next = 0;
                        own->log.used = 0;
                        own->swallowCooldown += 30;
                        QueueBankSfx(data->side->sounds, 6);
                        position = object->position;
                        object->position = ((Object *)data->weapons[0].unk08)->position;
                        part = AttachObject(object, other, NULL, 1);
                        object->position = position;
                        object->unkC2 = 1000;
                        own->drainSpeed = 0;
                        TRANSPOSE_MATRIX(&part->rotation, &inverse);
                        gte_MulMatrix0(&inverse, &object->rotation, &inverse);
                        MatrixToTurn(&inverse, &object->turn);
                        own->times[data->side->side][8] = 0;
                    } else {
                        own->times[data->side->side][8] = data->side->character == 8 ? 4 : 10;
                    }
                }
            } else if (own->times[data->side->side][8] > 0 && (data->flags & 0x20000)) {
                goto swallow;
            }
        }
    }
    UpdateWarriorEnergy(object, data);
}

void MoveSwallower(Object *object)
{
    WarriorData *data = object->data;
    Swallower *own = data->unk4C0;

    UpdateWarriorInput(object, data);
    ReadAttackButtons(object, data);
    if (data->unk3F8 == 0) {
        if (own->times[data->side->side][8] != 0) {
            if (own->times[data->side->side][8] > 0) {
                own->times[data->side->side][8]--;
            } else {
                own->times[data->side->side][8]++;
            }
            data->mover.input = 0xA000;
            if (own->times[data->side->side][8] == 0) {
                object->velocity.x = object->velocity.y = object->velocity.z = 0;
            } else {
                Object *other = GetSideObject(1 - data->side->side);

                if (other != NULL) {
                    Vec3 delta;
                    s32 unk14;
                    s32 unk28;
                    s32 unk18;
                    s32 unk20;

                    delta.x = other->lastPosition.x - object->lastPosition.x;
                    delta.y = other->lastPosition.y - object->lastPosition.y;
                    delta.z = other->lastPosition.z - object->lastPosition.z;
                    delta.x = (s16)VectorAngle(-delta.z, -delta.x);
                    if (own->times[data->side->side][8] < 0) {
                        delta.x = (delta.x + 0x800) & 0xFFF;
                    }
                    if (delta.y != 0) {
                        delta.y /= own->times[data->side->side][8];
                        if (delta.y != 0) {
                            if (own->times[data->side->side][8] < 0) {
                                delta.y = -delta.y;
                            }
                            object->flags |= 0x20;
                            if (delta.y > (data->side->character == 8 ? 0x1000 : 0x3000)) {
                                delta.y = data->side->character == 8 ? 0x1000 : 0x3000;
                            } else if (delta.y < (data->side->character == 8 ? -0x1000 : -0x3000)) {
                                delta.y = data->side->character == 8 ? -0x1000 : -0x3000;
                            }
                            data->mover.unk48 = delta.y;
                            if (delta.y > 0) {
                                data->mover.unk04 = 1;
                            } else {
                                data->mover.unk04 = -1;
                            }
                        }
                    }
                    object->velocity.x = -(Sine((s16)delta.x) >> 2);
                    object->velocity.z = -(Sine((s16)(0x400 - delta.x)) >> 2);
                    data->mover.unk12 <<= 2;
                    unk14 = data->mover.move.unk14;
                    unk28 = data->mover.move.unk28;
                    unk18 = data->mover.move.unk18;
                    unk20 = data->mover.move.unk20;
                    data->mover.move.unk14 = data->mover.move.unk18 = unk14 * 8;
                    data->mover.move.unk28 = data->mover.move.unk20 = unk28 * 8;
                    ApplyInput(object, data);
                    data->mover.move.unk14 = unk14;
                    data->mover.move.unk28 = unk28;
                    data->mover.move.unk18 = unk18;
                    data->mover.move.unk20 = unk20;
                    data->mover.unk12 >>= 2;
                    return;
                }
            }
        }
    }
    ApplyInput(object, data);
}

/* What holds the warrior. The match needs the read through a pointer to the member. */
static __inline__ Object *GetHolder(Object **holder)
{
    return *holder;
}

/* How far the opponent can be to be swallowed. */
#define SWALLOW_RANGE(object, data)                                                                \
    ((data)->side->character == 8 ? 0xA000                                                         \
                                  : IsShotClear(object, (data)->opponent) ? 0x32000 : 0)

s32 ThinkSwallower(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Swallower *own = data->unk4C0;
    WarriorData *enemy;
    Object *target;
    s32 ready;
    s32 busy;
    s32 way;
    s16 heading;
    Vec3 delta;
    s32 distance;

    if (GetHolder(&object->holder) != NULL) {
        s32 held = HELD_BUTTONS(data) & USED_BUTTONS;
        s8 *time = own->times[data->side->side];
        u32 button = 0x8000;

        do {
            if ((button & USED_BUTTONS) && !(held & button) && *time == 0) {
                buttons |= button;
                break;
            }
            button >>= 1;
            time++;
        } while (button != 0);
        SET_CHASE_STATE(&own->chase, 0, 0);
        return buttons;
    }
    target = NULL;
    busy = func_8002C9FC(data, &enemy);
    if (own->chase.unk01 != 3) {
        s32 range = GetWeaponRange(data->weapons[0].weapon);

        if (busy >= 0 && (busy > 0 || data->mover.unk10 != 0 ||
                          (IS_OPPONENT_MARKED(data, enemy) && !(enemy->flags & 0x40000)) ||
                          (data->opponent != NULL && data->opponentDistance <= (range * 3 >> 2) - 0x5000 &&
                           (NextRandom() & 63) < 4))) {
            SET_CHASE_STATE(&own->chase, 3, 90 + NextRandom() % 150);
        }
    }
    ready = IsWeaponReady(data, 0);
    if (ready &&
        (own->chase.unk01 != 3 || data->energy >= GetWeaponCost(data->weapons[0].weapon) + 250) &&
        IsShotClear(object, data->weapons[0].target)) {
        buttons |= g_actionButtons[0];
    } else if (g_settings.unk00 != 0 && own->chase.unk01 != 4 && !(object->flags & 0x20) &&
               data->opponent != NULL && data->opponentDistance > 0x46000 &&
               data->energy >= GetWeaponCost(data->weapons[2].weapon)) {
        buttons |= g_actionButtons[2];
        if (own->chase.unk01 == 4) {
            SET_CHASE_STATE(&own->chase, 0, 0);
        }
    }
    if (data->opponent != NULL && data->opponentDistance <= SWALLOW_RANGE(object, data) &&
        (u32)(data->opponent->position.y - object->position.y + SWALLOW_RANGE(object, data) / 2) <=
            SWALLOW_RANGE(object, data) &&
        data->energy >= 250) {
        buttons = g_actionButtons[1];
        SET_CHASE_STATE(&own->chase, 0, 0);
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (IS_CREATURE_NEAR(object, data, 0xC00)) {
        SET_CHASE_STATE(&own->chase, 0, 0);
        target = data->opponent;
    } else {
        switch (own->chase.unk01) {
        case 0:
            SET_CHASE_STATE(&own->chase, 1, 90 + NextRandom() % 210);
            /* fall through */
        case 1:
            target = ChooseChaseTarget(object, data, &own->chase,
                                   GetWeaponRange(data->weapons[0].weapon) * 5 >> 2);
            if (own->chase.unk08 >= g_time) {
                break;
            }
            if (g_settings.unk00 != 0 && own->others.first != NULL &&
                GetWeaponCost(data->weapons[2].weapon) != 0x1400 && !(NextRandom() & 1)) {
                Object *node = PickNode(&own->others);

                SET_CHASE(&own->chase, 4, 0, node, 0);
            } else {
                SET_CHASE_STATE(&own->chase, 0, 0);
                break;
            }
            /* fall through */
        case 4:
            target = own->chase.target;
            delta.x = target->position.x - object->position.x;
            delta.y = target->position.y - object->position.y;
            delta.z = target->position.z - object->position.z;
            distance = FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12);
            if (data->other != NULL && data->otherDistance <= 0x13FFF &&
                FixedMul(data->otherDistance, data->otherDistance, 12) < distance) {
                target = data->other;
            } else if (distance <= 0x18FFF && !(object->flags & 0x20) &&
                       data->energy >= GetWeaponCost(data->weapons[2].weapon)) {
                buttons |= g_actionButtons[2];
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            break;
        case 3:
            target = data->opponent;
            if (target == NULL || busy != 0 || enemy->mover.unk10 != 0 ||
                (enemy->flags & 0x40000) || own->chase.unk08 < g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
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
    STEER_UP(object, data, way, &delta, buttons, 0x31C);
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= GetPathStepButtons(&object->position);
end:
    return buttons;
}

s32 HandleSwallowerEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Swallower *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            D_8011DCB4[data->side->side] = MoveSwallower;
            D_801246DC[data->side->side] = UpdateSwallower;
            own->times[data->side->side][8] = 0;
            own->log.place = 1;
            own->log.yOffset = 0;
            DetachObject(object);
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
    case 1:
        data->side->shotCosts[1] = 250;
        LoadObjects(own->unkB8, 1, object->flags & 0x8000);
        BuildSheets(own->log.sheets, 5, data->side->unkB8);
        break;
    case 2:
        if (own->unkB8[0] != NULL) {
            func_800351FC(own->unkB8, 1);
        }
        func_800401DC(own->log.sheets, 5);
        break;
    case 10:
        if (object->holder != NULL) {
            return 0;
        }
        break;
    case 6:
        if (object->holder != NULL) {
            return 0xFFFF000C;
        }
        if (own->times[data->side->side][8] != 0) {
            return 0xFFFF0006;
        }
        break;
    case 3:
        HandleDefaultEvent(object, event, arg);
        LeaveHolder(object, data);
        break;
    case 8:
        if (own->state == 15) {
            *(s32 *)arg = data->side->character == 8 ? 40 : 60;
        } else {
            *(s32 *)arg = 0;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = (data->mover.unk0C != 0 || data->side->character == 15) ? 6 : 4;
        } else {
            return ThinkSwallower(object, data);
        }
        break;
    case 15:
        if (object->holder != NULL) {
            DrawHealthBar(&own->log, object->unkC2, 100);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0) {
            mover->powerResult = TryPowerOnCell((MapPos *)mover->to, &mover->cost);
            if (mover->powerResult != 0) {
                s32 score = -(mover->unk18 >> 2);

                if (score < 0) {
                    score = -0x2000;
                }
                AddPlan(mover, (MapPos *)mover->to, 0, 6, score);
            }
        }
        break;
    }
    default:
        return HandleDefaultEvent(object, event, arg);
    }
    return -1;
}

s32 ThinkMaddener(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Chase *chase = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 ready;
    s32 busy;
    s32 way;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (chase->unk01 == 3) {
        ready = 0;
    } else {
        CHECK_WEAPON_READY(ready, data, 1);
        if (ready && IsShotClear(object, data->weapons[1].target)) {
            buttons |= g_actionButtons[1];
        }
    }
    if (HAS_SURE_AIM(data, 0) && data->energy >= GetWeaponCost(data->weapons[0].weapon) &&
        (u32)data->weapons[0].unk10 <= 0x9FFF) {
        buttons = g_actionButtons[0];
        SET_CHASE_STATE(chase, 0, 0);
    } else if (ChooseDefence(object, data, 7, 1) == 2 ||
               (data->opponent != NULL &&
                (enemy->side->character == 11 || enemy->side->character == 14) &&
                data->opponentDistance <= 0x28000 && busy < 0 && enemy->unk3D6 > 0)) {
        buttons = g_actionButtons[2];
    }
    if (chase->unk01 == 2) {
        target = PickChaseTarget(object, data, chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (busy == 0 && data->opponent != NULL && data->opponentDistance <= 0x19000 &&
                data->mover.unk0A == 0 && chase->unk01 != 3 && IS_WEAPON_LOADED(data, 0) &&
                IS_LEAVING(object, data->opponent, &delta)) ||
               IS_CREATURE_NEAR(object, data, 0xE00)) {
        SET_CHASE_STATE(chase, 0, 0);
        target = data->opponent;
    } else {
        switch (chase->unk01) {
        case 0:
            SET_CHASE_STATE(chase, 1, 90 + NextRandom() % 210);
            /* fall through */
        case 1:
            target = ChooseChaseTarget(object, data, chase, GetWeaponRange(data->weapons[1].weapon));
            if ((data->mover.unk0A == 0 || !IS_WEAPON_LOADED(data, 0) ||
                 (data->opponent != NULL && (enemy->mover.unk10 != 0 || (enemy->flags & 0x40000)))) &&
                chase->unk08 >= g_time) {
                break;
            }
            if (busy != 0 || !IS_WEAPON_LOADED(data, 0) || !IS_OPPONENT_OPEN(data, enemy) ||
                (NextRandom() & 1)) {
                SET_CHASE_STATE(chase, 0, 0);
                break;
            }
            SET_CHASE_STATE(chase, 3, 90 + NextRandom() % 210);
            /* fall through */
        case 3:
            target = data->opponent;
            if (target == NULL || busy != 0 || chase->unk08 < g_time || enemy->mover.unk10 != 0 ||
                (enemy->flags & 0x40000) || !IS_WEAPON_LOADED(data, 0)) {
                SET_CHASE_STATE(chase, 0, 0);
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
            if (target == NULL && chase->unk01 < 2) {
                if (g_settings.unk00 != 0 && !(object->flags & 0x20) &&
                    !(HELD_BUTTONS(data) & g_actionButtons[3])) {
                    buttons |= g_actionButtons[3];
                }
                if (object->heading == object->targetHeading &&
                    IS_TURN_DUE(object, data, buttons, ready, 1)) {
                    TAKE_OPPONENT(chase, data, target, 15);
                    goto follow;
                }
            }
        }
    }
    goto end;
follow:
    way = FindWayToObject(object, target, &delta);
    STEER_UP(object, data, way, &delta, buttons, 0x238);
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= GetPathStepButtons(&object->position);
end:
    return buttons;
}

s32 HandleMaddenerEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Burrow *burrow;

    if (object != NULL) {
        data = object->data;
        burrow = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, 0, 0);
            FillData((u8 *)burrow, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&burrow->chase.nodes, node);
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return ThinkMaddener(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0) {
            s32 i;

            for (i = 0; i < 6; i++) {
                MapPos pos;
                s32 side;
                s32 unit;

                pos.x = mover->from->x + g_neighbourSteps[i].x;
                pos.y = mover->from->y + g_neighbourSteps[i].y;
                if (IsCellOnMap(&pos)) {
                    mover->powerResult = TryPowerOnCell(&pos, &mover->cost);
                    if (mover->powerResult != 0) {
                        TeamUnit *piece;

                        GET_CELL_OWNER(&pos, &side, &unit);
                        piece = &g_match.teams[side].units[unit];
                        if (piece->insaneTurns <= 0) {
                            s32 score =
                                ((mover->unit->maxHealth - mover->unit->health) << 12) + 0xA000;

                            AddPlan(mover, &pos, 0, 2, NotNegative(score - mover->unk18));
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

s32 ThinkBarrierMaker(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    NodeLists *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 ready;
    s32 busy;
    s32 way;
    s16 heading;
    Vec3 delta;
    s32 distance;

    busy = func_8002C9FC(data, &enemy);
    ready = 0;
    if (own->chase.unk01 != 3) {
        ready = IsWeaponReady(data, 0);
        if (ready && IsShotClear(object, data->weapons[0].target)) {
            buttons |= g_actionButtons[0];
        }
    }
    if (HAS_AIM(data, 1) && data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
        (u32)data->weapons[1].unk10 <= 0x7FFF) {
        buttons = g_actionButtons[1];
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (busy == 0 && data->opponent != NULL && data->opponentDistance <= 0x28000 &&
                data->mover.unk0A == 0 && own->chase.unk01 != 3 && IS_WEAPON_LOADED(data, 1) &&
                IS_LEAVING(object, data->opponent, &delta)) ||
               IS_CREATURE_NEAR(object, data, 0xA00)) {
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
            if ((data->mover.unk0A == 0 || data->energy < data->side->maxEnergy >> 2 ||
                 (data->opponent != NULL && (enemy->mover.unk10 != 0 || (enemy->flags & 0x40000)))) &&
                own->chase.unk08 >= g_time) {
                break;
            }
            if (busy != 0 ||
                (data->opponent != NULL && (enemy->mover.unk10 != 0 || (enemy->flags & 0x40000)))) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            } else if (g_settings.unk00 != 0 && data->mover.unk0A == 0 &&
                       own->others.first != NULL && (NextRandom() & 1)) {
                target = PickNode(&own->others);
                SET_CHASE(&own->chase, 4, 0, target, 0);
                break;
            } else {
                SET_CHASE_STATE(&own->chase, 3, 90 + NextRandom() % 210);
            }
            buttons &= ~g_actionButtons[0];
            /* fall through */
        case 3:
            target = data->opponent;
            if (target == NULL || busy != 0 || enemy->mover.unk10 != 0 ||
                (enemy->flags & 0x40000) || own->chase.unk08 < g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            } else if (data->opponentDistance < 0x5000 && target->velocity.x == 0 &&
                       target->velocity.z == 0) {
                target = NULL;
            }
            break;
        case 4:
            target = own->chase.target;
            delta.x = target->position.x - object->position.x;
            delta.y = target->position.y - object->position.y;
            delta.z = target->position.z - object->position.z;
            distance = FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12);
            if (busy == 0 && data->opponent != NULL && enemy->mover.unk10 == 0 &&
                (data->mover.unk0A != 0 || data->opponentDistance <= 0x13FFF)) {
                target = data->opponent;
                SET_CHASE_STATE(&own->chase, 3, 90 + NextRandom() % 210);
            } else if (data->other != NULL && data->otherDistance <= 0x13FFF &&
                       GetPickupSlot(data->other) == 2 &&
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
                    (!(HELD_BUTTONS(data) & 0xF000) || (NextRandom() & 3)) &&
                    ((object->flags & 0x20) || (buttons & g_actionButtons[0]) ||
                     (!ready && IsShotClear(object, data->opponent) &&
                      !IS_WEAPON_LOADED(data, 0)))) {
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
    } else if ((own->chase.unk00 & 2) && g_settings.unk00 != 0 && buttons == 0 &&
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

s32 HandleBarrierMakerEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    NodeLists *burrow;

    if (object != NULL) {
        data = object->data;
        burrow = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, 0, 0);
            FillData((u8 *)burrow, 0, sizeof(Chase));
            FillData((u8 *)&burrow->others, 0, sizeof(burrow->others));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&burrow->chase.nodes, node);
            } else {
                AddNode(&burrow->others, node);
            }
        }
        break;
    case 16:
        if (((s16 *)arg)[2] == 0 && !(object->flags & 0x20)) {
            burrow->chase.unk00 |= 2;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return ThinkBarrierMaker(object, data);
        }
        break;
    case 19: {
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
