#include "common.h"
#include "u_800386AC.h"
#include "map_board.h"
#include "object_update.h"
#include "u_800539F8.h"
#include "swapper_burrower.h"
#include "u_80034748.h"
#include "map_powers.h"
#include "draw_2d.h"

/* Starts or stops the effect that goes with the other weapon. */
static __inline__ void ToggleEffect(Swapper *own)
{
    own->swapped ^= 1;
    if (own->swapped & 1) {
        own->timer = 7;
    } else if (own->effect != NULL) {
        own->effect->nodeFlags |= NODE_DELETE;
        own->timer = 0;
        own->effect = NULL;
    }
}

/* Puts the other weapon in the second slot. */
static __inline__ void SwapWeapons(WarriorData *data)
{
    Weapon *weapon = data->unk45C.weapon;

    data->unk45C.weapon = data->weapons[1].weapon;
    data->weapons[1].weapon = weapon;
    ToggleEffect(data->unk4C0);
}

/* Lets two warriors change headings and the way they move. */
static __inline__ void ExchangeMotion(Object *object, Object *other, WarriorData *otherData)
{
    WarriorData *data;
    s32 flags;
    s8 unk04;
    u8 unk05;
    s32 unk48;
    Vec3 velocity;

    object->targetHeading = other->heading;
    other->targetHeading = object->heading;
    object->heading = object->targetHeading;
    other->heading = other->targetHeading;
    data = object->data;
    flags = object->flags;
    unk04 = data->mover.unk04;
    unk05 = data->mover.unk05;
    unk48 = data->mover.unk48;
    velocity = object->velocity;
    data->mover.unk04 = otherData->mover.unk04;
    data->mover.unk05 = otherData->mover.unk05;
    data->mover.unk48 = otherData->mover.unk48;
    object->flags &= ~0x20;
    object->flags |= other->flags & 0x20;
    object->velocity = other->velocity;
    otherData->mover.unk04 = unk04;
    otherData->mover.unk05 = unk05;
    otherData->mover.unk48 = unk48;
    flags &= 0x20;
    other->flags = (other->flags & ~0x20) | flags;
    other->velocity = velocity;
}

/* Sends an effect to a warrior, where it arrives after 12 frames. */
#define SEND_TO(effect, to)                                                                        \
    do {                                                                                           \
        (effect)->timer = 13;                                                                      \
        VEC_SUB(&(effect)->velocity, &(to)->position, &(effect)->position);                        \
        (effect)->velocity.y += (to)->unk76 << 5;                                                  \
        VEC_SCALE(&(effect)->velocity, &(effect)->velocity, FIXED_ONE / 12, 12);                   \
    } while (0)

void UpdateSwapper(Object *object)
{
    WarriorData *data = object->data;
    Swapper *own = data->unk4C0;
    Weapon *weapon;
    Object *other;
    Object *effect;
    s8 pressed;

    UpdateWarriorState(object, data);
    weapon = data->weapons[2].weapon;
    data->weapons[2].weapon = NULL;
    UpdateWarriorWeapons(object, data);
    data->weapons[2].weapon = weapon;
    if ((own->swapped & 1) && data->unk474[1] != NULL) {
        SwapWeapons(data);
    }
    pressed = (data->flags & 8) != 0;
    UpdateWarriorEnergy(object, data);
    if (own->timer != 0 && --own->timer == 0) {
        effect = own->effect = CloneDisplayObject(own->effectModel[0]);
        if (effect != NULL) {
            effect->flags &= ~0x800000;
            own->effect->position = object->position;
            AttachObject(own->effect, object, object, 0);
            own->effect->lastPosition = own->effect->position;
            own->effect->unk74 = own->effect->unk76 = own->effect->unk78 =
                own->effect->unk7A = 0x180;
        }
        QueueBankSfx(data->side->sounds, 5);
    }
    if (object->updateIndex != 3 && data->unk3F8 == 0 && pressed) {
        if (data->energy < GetWeaponCost(weapon)) {
            data->flags |= 0x80;
        } else {
            other = GetSideObject(1 - data->side->side);
            if (other != NULL && !(other->nodeFlags & NODE_HIDDEN) && other->holder == NULL) {
                WarriorData *otherData = other->data;

                if (otherData->unk3F8 == 0 && otherData->mover.unk10 == 0 &&
                    otherData->mover.totals[10] == 0) {
                    ExchangeMotion(object, other, otherData);
                    WarpWarrior(object, &other->position, 10);
                    WarpWarrior(other, &object->position, 10);
                    data->energy -= GetWeaponCost(weapon);
                    data->weapons[2].target = other;
                    effect = FireWeaponShots(object, object, &data->weapons[2]);
                    SEND_TO(effect, other);
                    data->weapons[2].target = object;
                    effect = FireWeaponShots(other, object, &data->weapons[2]);
                    SEND_TO(effect, object);
                }
            }
        }
    }
}

s32 ThinkSwapper(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Swapper *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 ready;
    s32 busy;
    s32 way;
    s16 heading;
    Vec3 delta;
    s32 use; /* and how much danger there is: the match needs one variable for both */

    busy = func_8002C9FC(data, &enemy);
    ready = IsWeaponReady(data, 0);
    if (ready && IsShotClear(object, data->weapons[0].target)) {
        buttons |= g_actionButtons[0];
    }
    if (own->swapped & 1) {
        if (HAS_SURE_AIM(data, 1) && data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
            (u32)data->weapons[1].unk10 < GetWeaponRange(data->weapons[1].weapon)) {
            buttons |= g_actionButtons[1];
        }
    } else if (HAS_SURE_AIM(data, 1) && data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
               (u32)data->weapons[1].unk10 <= 0x18FFF) {
        use = data->weapons[1].target != data->other;

        if (!use) {
            s32 chance;

            switch (GetPickupSlot(data->other)) {
            case 1:
                use = data->health == data->maxHealth;
                break;
            case 2:
                chance = NextRandom();
                use = g_settings.unk00 == 1 ? !(chance & 63) : !(chance & 3);
                break;
            case 3:
            case 4:
                break;
            case 5:
                chance = NextRandom();
                use = g_settings.unk00 == 1 ? !(chance & 63) : !(chance & 3);
                break;
            }
        }
        if (use) {
            buttons |= g_actionButtons[1];
        }
    }
    if (g_settings.unk00 != 0 && data->energy >= GetWeaponCost(data->weapons[2].weapon) &&
        ((data->opponent != NULL && enemy->other != NULL && enemy->otherDistance <= 0x1E000) ||
         ((use = ChooseDefence(object, data, 7, 1)) != 0 && use != 1) ||
         IS_CREATURE_NEAR(object, data, 0xC00))) {
        buttons = g_actionButtons[2];
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (data->opponent != NULL && data->opponentDistance <= 0x14000 && data->mover.unk0A == 0 &&
                IS_WEAPON_LOADED(data, 0) && IS_LEAVING(object, data->opponent, &delta))) {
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
            if (own->chase.unk08 < g_time) {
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
                    TAKE_OPPONENT(&own->chase, data, target, 7);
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

void RemoveHeldObject(Object *object)
{
    if (object != NULL) {
        HeldObject *held = ((WarriorData *)object->data)->unk4C0;
        Object *other = held->object;

        if (other != NULL) {
            other->nodeFlags |= NODE_DELETE;
            held->object = NULL;
        }
    }
}

s32 HandleSwapperEvent(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Swapper *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            HandleDefaultEvent(object, event, 0);
            D_801246DC[data->side->side] = UpdateSwapper;
            if ((own->swapped & 1) && HasStageList()) {
                Weapon *weapon = data->unk45C.weapon;

                data->unk45C.weapon = data->weapons[1].weapon;
                data->weapons[1].weapon = weapon;
            }
            own->swapped = 0;
            own->effect = NULL;
            own->timer = 0;
            FillData((u8 *)own, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            }
        }
        break;
    case 1:
        LoadObjects(own->effectModel, 1, object->flags & 0x8000);
        break;
    case 2:
        if (own->effectModel[0] != NULL) {
            func_800351FC(own->effectModel, 1);
        }
        break;
    case 12: {
        Object *other = arg;

        if (other->kind == 0) {
            Weapon *weapon = data->unk45C.weapon;

            data->unk45C.weapon = data->weapons[1].weapon;
            data->weapons[1].weapon = weapon;
            ToggleEffect(data->unk4C0);
        } else if (other->kind != 5) {
            AimWeapons(&data->weapons[0], 3, object, other);
        } else if (!(own->swapped & 1)) {
            AimWeapons(&data->weapons[1], 1, object, other);
        }
        break;
    }
    case 5:
        if (own->effect != NULL && HasStageList()) {
            own->effect->nodeFlags |= NODE_DELETE;
            own->effect = NULL;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return ThinkSwapper(object, data);
        }
        break;
    case 4:
        break;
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

void UpdateBurrower(Object *object)
{
    WarriorData *data = object->data;
    s8 fire;

    UpdateWarriorState(object, data);
    UpdateWarriorWeapons(object, data);
    fire = ((u32)data->flags >> 2) & 1;
    if ((object->velocity.x != 0 || object->velocity.y != 0 || object->velocity.z != 0) &&
        object->hitTime != 0 && data->unk3D0 == 0) {
        u16 unk9C = data->side->unk9C;

        data->side->unk9C = unk9C * 2;
        if (data->mover.unk0A != 0) {
            data->side->unk9C += unk9C;
        }
        UpdateWarriorEnergy(object, data);
        data->side->unk9C = unk9C;
    } else {
        UpdateWarriorEnergy(object, data);
    }
    if (object->updateIndex != 3 && data->unk3F8 == 0) {
        Burrow *burrow = data->unk4C0;

        if (fire && burrow->timer == 0) {
            burrow->timer = 5;
            burrow->hidden = 0;
            object->kind = 4;
        }
        if (burrow->timer != 0) {
            burrow->timer--;
            SetObjectFade(object, burrow->timer, burrow->hidden);
            if (burrow->timer == 0) {
                if (burrow->hidden == 1) {
                    object->kind = OBJECT_WARRIOR;
                } else {
                    burrow->hidden = 1;
                    burrow->timer = 5;
                    PlaceOnGround(&burrow->target, &object->position, CanBurrowStep);
                    object->velocity.x = object->velocity.y = object->velocity.z = 0;
                    object->flags &= ~0x20;
                    WarpWarrior(object, &burrow->unk64, 10);
                    object->updateIndex = data->side->side + 1;
                    D_801246DC[data->side->side] = UpdateBurrowedShot;
                }
            }
        }
    }
}

s32 ThinkBurrower(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Burrow *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 ready;
    s32 busy;
    s32 way;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (data->energy >= GetWeaponCost(data->weapons[1].weapon) &&
        ((ChooseDefence(object, data, 7, 0) &&
          (g_settings.unk00 == 2 || (g_settings.unk00 == 0 && !(NextRandom() & 31)) ||
           (g_settings.unk00 == 1 && !(NextRandom() & 3)))) ||
         (data->opponent != NULL && (enemy->side->character == 11 || enemy->side->character == 14) &&
          data->opponentDistance <= 0x28000 && busy < 0 && enemy->unk3D6 > 0 &&
          (g_settings.unk00 == 2 || (g_settings.unk00 == 1 && !(NextRandom() & 31)))) ||
         (IS_CREATURE_NEAR(object, data, 0xA00) &&
          (g_settings.unk00 == 2 || (g_settings.unk00 == 1 && !(NextRandom() & 127)))))) {
        own->chase.target = NULL;
        own->chase.unk02 = 0;
        return g_actionButtons[1];
    }
    ready = IsWeaponReady(data, 0);
    if (ready && IsShotClear(object, data->weapons[0].target)) {
        buttons |= g_actionButtons[0];
    }
    if (g_settings.unk00 != 0 && !(object->flags & 0x20) &&
        data->energy >= GetWeaponCost(data->weapons[2].weapon) &&
        ((data->fullEnergyFrames != 0 && g_settings.unk00 == 2) ||
         (buttons == 0 && data->opponent != NULL && enemy->mover.unk0A == 0 &&
          (data->opponentDistance > 0x64000 ||
           (data->opponentDistance > 0x46000 && !IsShotClear(object, data->opponent)))))) {
        buttons = g_actionButtons[2];
        if (own->chase.unk01 == 3) {
            SET_CHASE_STATE(&own->chase, 0, 0);
        }
    }
    if (own->chase.unk01 == 2) {
        target = PickChaseTarget(object, data, &own->chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (data->opponent != NULL && data->opponentDistance <= 0x1E000 && IS_WEAPON_LOADED(data, 0) &&
                IS_LEAVING(object, data->opponent, &delta))) {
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
            if (own->chase.unk08 >= g_time) {
                break;
            }
            if (g_settings.unk00 == 0 || own->chase.nodes.first == NULL ||
                GetWeaponCost(data->weapons[2].weapon) == 0x1400 || (NextRandom() & 1)) {
                SET_CHASE_STATE(&own->chase, 0, 0);
                break;
            }
            own->chase.until = 0;
            SET_CHASE_STATE(&own->chase, 3, 300);
            /* fall through */
        case 3:
            if (data->other != NULL && data->otherDistance <= 0x13FFF) {
                if (data->opponent == NULL) {
                    target = data->other;
                } else {
                    Vec3 between;

                    delta.x = data->other->position.x - object->position.x;
                    delta.y = data->other->position.y - object->position.y;
                    delta.z = data->other->position.z - object->position.z;
                    between.x = data->other->position.x - data->opponent->position.x;
                    between.y = data->other->position.y - data->opponent->position.y;
                    between.z = data->other->position.z - data->opponent->position.z;
                    if (FixedMul(delta.x, between.x, 12) + FixedMul(delta.z, between.z, 12) > 0 &&
                        FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <
                            FixedMul(between.x, between.x, 12) +
                                FixedMul(between.z, between.z, 12)) {
                        target = data->other;
                    }
                }
            }
            if (target == NULL) {
                target = PickChaseTarget(object, data, &own->chase);
                if (target == NULL) {
                    target = data->opponent;
                    if (target != NULL) {
                        own->chase.unk02 = 1;
                        own->chase.until = g_time + 15;
                        own->chase.target = target;
                    }
                }
            }
            if (own->chase.unk08 < g_time) {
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

s32 HandleBurrowerEvent(Object *object, s32 event, void *arg)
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
            HandleDefaultEvent(object, event, 0);
            D_801246DC[data->side->side] = UpdateBurrower;
            burrow->timer = burrow->hidden = 0;
            burrow->unkC2 = 1;
            burrow->unk94 = 0;
            FillData((u8 *)burrow, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            AddNode(&burrow->chase.nodes, node);
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return ThinkBurrower(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 0xA) == 2 && (mover->distance >> 12) > mover->info->movement) {
            s32 turns;
            s32 score;

            mover->distance = 0;
            turns = GetBarrierTurns(mover->to, mover->unit->character);
            if (turns != 0) {
                mover->distance += (mover->info->movement << 12) * ((turns + 1) >> 1);
            }
            score = RateCellEffect(mover);
            mover->distance += mover->info->movement << 13;
            if (mover->unk16 == 0x40 &&
                (mover->powerResult = TryPowerOnCell((MapPos *)mover->to, &mover->cost)) != 0) {
                AddPlan(mover, (MapPos *)mover->to, mover->distance, mover->unk16 | 2, score);
            } else if ((mover->distance >> 12) > mover->info->movement + 1) {
                s32 i;

                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = mover->to->x + g_neighbourSteps[i].x;
                    pos.y = mover->to->y + g_neighbourSteps[i].y;
                    if (IsCellOnMap(&pos) && AreCellsAdjacent(&pos, mover->to)) {
                        mover->powerResult = TryPowerOnCell(&pos, &mover->cost);
                        if (mover->powerResult != 0) {
                            AddPlan(mover, &pos, mover->distance, mover->unk16 | 2, score);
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

void UpdateBurrowedShot(Object *object)
{
    D_801246DC[2](object);
    if (object->kind == OBJECT_WARRIOR) {
        WarriorData *data = object->data;

        object->kind = 4;
        if (data->weapons[1].weapon != NULL) {
            FireWeaponShots(object, object, &data->weapons[1]);
        }
        D_801246DC[data->side->side] = UpdateBurrower;
    }
}

/* Whether a step from one place to another is allowed: not at all with 0, with 1 only over a
 * distance of 50 or more on the ground, always with any other. */
s32 CanBurrowStep(Vec3 *from, Vec3 *to, s32 step)
{

    if (step == 0) {
        return 0;
    }
    if (step == 1) {
        s32 x = (to->x - from->x) >> 12;
        s32 z = (to->z - from->z) >> 12;

        if (x * x + z * z < 2500) {
            return 0;
        }
    }
    return 1;
}

