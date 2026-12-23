#include "common.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_8005240C.h"
#include "u_800539F8.h"
#include "u_8005944C.h"
#include "u_8005CCB0.h"
#include "u_800634F0.h"
#include "u_80071BFC.h"
#include "u_80079138.h"
#include "u_800821EC.h"
#include "u_80098270.h"
#include "u_8009CC78.h"

s32 func_80071BFC(void)
{
    s32 result = 0;

    if (D_8011BE5C.unk03 < 0 || D_8011BE5C.state == 2 || (g_flags & 0x400000)) {
        result = 1;
    }
    return result;
}

s32 func_80071C48(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Chase *chase = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    s32 busy;
    s32 ready;
    s32 way;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (chase->unk01 == 3) {
        ready = 0;
    } else {
        ready = IsWeaponReady(data, 1);
        if (ready && func_8002A2D0(object, data->weapons[1].target)) {
            buttons |= D_800DE6BC[1];
        } else if (D_800C9FA4.unk00 != 0 && HAS_SURE_AIM(data, 2) &&
                   data->energy >= func_80043548(data->weapons[2].weapon) &&
                   (u32)data->weapons[2].unk10 <= 0x3E7FFF &&
                   ((data->unk3D4 != 0 && D_800C9FA4.unk00 == 2) ||
                    (u32)data->weapons[2].unk10 > 0x46000)) {
            buttons |= D_800DE6BC[2];
        }
    }
    if (HAS_AIM(data, 0) && data->energy >= func_80043548(data->weapons[0].weapon) &&
        (u32)data->weapons[0].unk10 <= 0xEFFF) {
        buttons = D_800DE6BC[0];
    }
    if (chase->unk01 == 2) {
        target = func_8002C4BC(object, data, chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (busy == 0 && data->unk400 != NULL && data->unk3FC <= 0x1E000 && chase->unk01 != 3 &&
                IS_WEAPON_LOADED(data, 0) && IS_LEAVING(object, data->unk400, &delta)) ||
               IS_CREATURE_NEAR(object, data, 0xA00)) {
        SET_CHASE_STATE(chase, 0, 0);
        target = data->unk400;
    } else {
        switch (chase->unk01) {
        case 0:
            SET_CHASE_STATE(chase, 1, 90 + func_8005BAE0() % 210);
            /* fall through */
        case 1:
            target =
                func_8002C628(object, data, chase, func_8004370C(data->weapons[1].weapon) * 3 >> 1);
            if ((data->mover.unk0A == 0 || !IS_WEAPON_LOADED(data, 0) ||
                 (data->unk400 != NULL && (enemy->mover.unk10 != 0 || (enemy->flags & 0x40000)))) &&
                chase->unk08 >= g_time) {
                break;
            }
            if (busy != 0 || !IS_WEAPON_LOADED(data, 0) || data->unk400 == NULL ||
                data->unk3FC > 0x32000 || enemy->mover.unk10 != 0 || (enemy->flags & 0x40000) ||
                (func_8005BAE0() & 1)) {
                SET_CHASE_STATE(chase, 0, 0);
                break;
            }
            SET_CHASE_STATE(chase, 3, 90 + func_8005BAE0() % 210);
            /* fall through */
        case 3:
            target = data->unk400;
            if (target == NULL || busy != 0 || chase->unk08 < g_time || enemy->mover.unk10 != 0 ||
                (enemy->flags & 0x40000)) {
                SET_CHASE_STATE(chase, 0, 0);
            } else if (data->unk3FC <= 0xBFFF) {
                target = NULL;
            }
            break;
        }
    }
    if ((object->flags & 0x20) && data->mover.unk04 >= 0) {
        buttons |= D_800DE6BC[3];
    }
    if (target != NULL) {
        goto follow;
    }
search:
    if (data->unk400 != NULL && target == NULL && chase->unk01 < 2) {
        if (D_800C9FA4.unk00 != 0 && !(object->flags & 0x20) &&
            !(HELD_BUTTONS(data) & D_800DE6BC[3])) {
            buttons |= D_800DE6BC[3];
        }
        if (IS_TURN_DUE(object, data, buttons, ready, 1)) {
            TAKE_OPPONENT(chase, data, target, 15);
            goto follow;
        }
    }
    goto end;
follow:
    way = func_8002B57C(object, target, &delta);
    STEER_UP(object, data, way, &delta, buttons, 0x238);
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= func_8002BC74(&object->position);
end:
    return buttons;
}

s32 func_800728D4(Object *object, s32 event, void *arg)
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
            func_800539F8(object, 0, 0);
            func_80098F48((u8 *)own, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_80071C48(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if (mover->flags & 2) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &D_8011C1C8.teams[side].units[unit];
                if (piece->unk01 == 0) {
                    s32 health = piece->health;
                    s32 damage = (u32)mover->unk2C >> 16;
                    s32 score;

                    if (health < damage) {
                        damage = health;
                    }
                    score = (((piece->maxHealth >> 1) - (health - damage)) << 12) /
                            piece->maxHealth * ((Side *)D_800DE8EC)[piece->character].unk3E;
                    if (score > 0) {
                        func_800A7FF4(mover, score);
                    }
                }
            }
        }
        break;
    }
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

#define LEAP_COST 0 /* energy: the leap is free, unlike the attacks of others */

/* Ends everything that changes how a warrior moves. */
static __inline__ void DropChanges(MoverData *mover)
{
    s32 i;

    for (i = 0; i < 20; i++) {
        mover->changes[i].frames = 0;
    }
}

static __inline__ void DropEffects(MoverData *mover)
{
    s32 i;

    for (i = 0; i < 7; i++) {
        mover->effects[i].unk00 = NULL;
    }
}

/* Moves the warrior with a Leaper. The special attack charges for 30 frames while the button is
 * held. Then the warrior rises out of sight, marks appear on the ground, and the landing hits
 * the others. */
void func_80072B54(Object *object)
{
    WarriorData *data = object->data;
    Leaper *own = data->unk4C0;
    Object *other = func_800572CC(1 - data->side->side);
    Object *effect;

    if (own->state >= LEAP_AIM && own->state <= LEAP_LAND) {
        if ((object->flags & 0x40) || (data->flags & 0x20000) ||
            (other != NULL && object->position.y <= other->position.y)) {
            if (data->health > 0) {
                if (!(object->flags & 0x40) &&
                    object->position.y - object->unkC8->position.y > 0xF000) {
                    object->unk93 = 1;
                    object->unk90 = 0;
                    object->unk91 = 0;
                    data->unk3F8 = 1;
                    object->nodeFlags |= NODE_VISIBLE;
                    object->flags |= 0x100;
                    own->time = 0;
                }
                if (other != NULL) {
                    ((WarriorData *)other->data)->entry.unk06 = 0;
                }
                if (own->mark != NULL) {
                    own->mark->nodeFlags |= NODE_DELETE;
                }
                if (own->ownMark != NULL) {
                    own->ownMark->nodeFlags |= NODE_DELETE;
                }
                data->mover.unk10 = 0;
                func_8005D0C8(data->side->sounds, 6, own->voice);
                own->voice = -1;
                func_800449C8(object, object, &data->weapons[2]);
                data->health = 0;
            }
        } else {
            if (own->mark != NULL && other != NULL && ((WarriorData *)other->data)->unk3F8 != 0) {
                own->mark->nodeFlags |= NODE_DELETE;
                own->mark = NULL;
            }
            if (own->ownMark != NULL) {
                own->ownMark->position = object->unkC8->position;
            }
        }
    }
    func_80056108(object, data);
    if (own->state == LEAP_NONE) {
        if (object->unk91 == 3) {
            if (data->flags & 8) {
                if (own->time == 0) {
                    if (data->energy >= LEAP_COST) {
                        data->energy -= LEAP_COST;
                        own->time++;
                    } else {
                        data->flags |= 0x80;
                    }
                } else if (++own->time == 30) {
                    own->time = 29;
                }
                data->flags &= ~8;
            }
            func_80056DDC(object, data);
            func_80056C10(object, data);
            return;
        }
        if (data->unk3F8 != 0 ||
            (other != NULL && ((WarriorData *)other->data)->unk3F8 != 0)) {
            data->flags &= ~8;
        }
        if (data->flags & 8) {
            if (own->time == 0) {
                if (data->energy >= LEAP_COST) {
                    data->energy -= LEAP_COST;
                    own->time++;
                } else {
                    data->flags |= 0x80;
                }
            } else if (++own->time == 30) {
                data->mover.unk10 = -10000;
                func_800526F0(&data->unk4A8);
                func_800526F0(&data->unk4A4);
                if (data->unk3D3 >= 0) {
                    func_8005D0C8(data->side->sounds, 0, data->unk3D3);
                }
                data->unk3D3 = -2;
                effect = func_80035204(own->models[0]);
                if (effect != NULL) {
                    *(MATRIX *)&effect->rotation = *(MATRIX *)&object->rotation;
                    effect->lastPosition = effect->position;
                    effect->unk74 = effect->unk76 = effect->unk78 = effect->unk7A = 0x1900;
                }
                own->voice = func_8005CF68(data->side->sounds, 5, -1, -1);
                own->volume = 0x1000;
                own->volumeStep = 0x51;
                own->height = 0x1E000;
                data->side->unkB6 = 500;
                data->mover.move = data->side->move;
                SET_MOVER_STEP(&data->mover);
                data->flags |= 0x100;
                object->velocity.x = object->velocity.z = 0;
                object->flags |= 0x400;
                data->mover.move.unk0C <<= 2;
                data->mover.move.unk04 <<= 1;
                own->time = 10;
                own->state = LEAP_START;
                own->tilt = 0x3FF;
                data->side->flags &= ~4;
                data->mover.unk50.x = data->mover.unk50.y = data->mover.unk50.z = 0;
                object->unkBA = 0;
                DropChanges(&data->mover);
            }
        } else {
            own->time = 0;
        }
        data->flags &= ~8;
        func_80056DDC(object, data);
    } else if (own->state == LEAP_START) {
        DropChanges(&data->mover);
        if (--own->time == 0) {
            own->state = LEAP_RISE;
            own->time = 50;
        }
    } else if (own->state == LEAP_RISE) {
        if (own->voice != -1) {
            s32 volume = own->volume - own->volumeStep;

            if (volume < 0) {
                volume = 0;
            }
            if (volume != own->volume) {
                own->volume = volume;
                func_8005CE74(data->side->sounds, 5, own->voice, (s16)volume);
            }
        }
        if (--own->time == 0) {
            func_8005D0C8(data->side->sounds, 5, own->voice);
            own->voice = -1;
            own->state = LEAP_TOP;
            own->height = 0x32000;
            own->time = 10;
        } else if (own->time == 30) {
            if (other != NULL) {
                ((WarriorData *)other->data)->entry.unk06 = 1;
            }
            data->entry.unk06 = 1;
            func_8005CBDC(data->side->sounds, 8);
        }
    } else if (own->state == LEAP_TOP) {
        if (--own->time == 0) {
            if (other != NULL) {
                own->mark = func_800518CC(own->models[1]);
                if (own->mark != NULL) {
                    func_80051EFC(own->mark, other, other, 0);
                }
            } else {
                own->mark = NULL;
            }
            own->ownMark = func_800518CC(own->models[1]);
            if (own->ownMark != NULL) {
                own->ownMark->position = object->unkC8->position;
                own->ownMark->flags &= ~0x20;
            }
            func_8005CBDC(data->side->sounds, 7);
            own->soundDelay = 30;
            object->flags &= ~0x400;
            own->state = LEAP_AIM;
            own->time = 10;
            own->tilt = -0x3FF;
        }
    } else {
        if (own->voice != -1) {
            s32 pitch = own->pitch + own->pitchStep;
            s32 volume;

            if (pitch > 0x3000) {
                pitch = 0x3000;
            }
            if (pitch != own->pitch) {
                own->pitch = pitch;
                func_8005CD84(data->side->sounds, 6, own->voice, (s16)pitch);
            }
            volume = own->volume + own->volumeStep;
            if (volume > 0x1000) {
                volume = 0x1000;
            }
            if (volume != own->volume) {
                own->volume = volume;
                func_8005CE74(data->side->sounds, 6, own->voice, (s16)volume);
            }
        } else if (--own->soundDelay == 0) {
            own->voice = func_8005CF68(data->side->sounds, 6, 0, -1);
            own->pitch = 0x1000;
            own->pitchStep = 0x2D;
            own->volume = 0;
            own->volumeStep = 0x88;
        }
        if (own->state == LEAP_AIM) {
            if (--own->time == 0) {
                own->height = 0xF000;
                own->state = LEAP_FALL;
                own->time = 60;
                data->mover.move.unk10 = -0x3000;
                data->mover.move.unk20 = 0xE66;
                data->mover.move.unk1C = 0x4CC;
                data->mover.unk12 = 0x800;
                data->mover.move.unk18 <<= 1;
            }
        } else if (own->state == LEAP_FALL) {
            if (--own->time == 0) {
                own->height = 0x46000;
                own->time = 30;
                own->state = LEAP_LAND;
            }
        } else if (own->state == LEAP_LAND) {
            if (own->time != 0) {
                own->time--;
            }
        }
    }
    if (own->state != LEAP_NONE) {
        DropEffects(&data->mover);
    }
    func_80056C10(object, data);
}

s32 func_8007357C(Object *object, WarriorData *data)
{
    s32 buttons;
    Leaper *own = data->unk4C0;
    WarriorData *enemy;
    Object *target;
    s32 busy;
    s8 isNear;
    s32 way;
    s32 height;
    s16 heading;
    Vec3 delta;

    if (own->state < 4 || (own->state == 4 && own->time >= 50)) {
        return 0;
    }
    buttons = 0;
    target = NULL;
    busy = func_8002C9FC(data, &enemy);
    if (data->unk400 != NULL && own->chase.unk01 != 5) {
        if (D_800C9FA4.unk00 != 0 && data->health <= 150 && enemy->health > enemy->maxHealth >> 1 &&
            !(func_8005BAE0() & 0x1F)) {
            SET_CHASE_STATE(&own->chase, 5, 0);
            func_8002C4BC(object, data, &own->chase);
            own->chase.until = 0;
        } else if (own->chase.unk01 != 4 &&
                   (enemy->mover.unk10 != 0 ||
                    (own->chase.unk01 != 3 &&
                     data->energy < func_80043548(data->weapons[0].weapon)))) {
            SET_CHASE_STATE(&own->chase, 4, 150 + func_8005BAE0() % 90);
            own->chase.until = 0;
        } else if (own->chase.unk01 == 3 && busy != 0) {
            SET_CHASE_STATE(&own->chase, 0, 0);
        }
    }
    if (own->chase.unk01 == 2) {
        target = func_8002C4BC(object, data, &own->chase);
    } else if ((own->chase.unk01 != 5 && IS_OPPONENT_MARKED(data, enemy) &&
                own->chase.unk01 != 4) ||
               (own->chase.unk01 != 3 && data->unk400 != NULL && data->unk3FC <= 0x1E000 &&
                data->mover.unk0A == 0 && IS_WEAPON_LOADED(data, 0) &&
                IS_LEAVING(object, data->unk400, &delta)) ||
               (IS_CREATURE_NEAR(object, data, 0xC00) && (buttons |= D_800DE6BC[3]) != 0)) {
        if (own->chase.unk01 != 4) {
            SET_CHASE_STATE(&own->chase, 0, 0);
        }
        target = data->unk400;
    } else {
        switch (own->chase.unk01) {
        case 0:
            target = data->unk400;
            if (target == NULL) {
                break;
            }
            if (busy == 0 && data->energy >= func_80043548(data->weapons[1].weapon) &&
                (func_8005BAE0() & 1)) {
                SET_CHASE_STATE(&own->chase, 3, 150);
                own->chase.until = 0;
                func_8002C4BC(object, data, &own->chase);
            } else {
                SET_CHASE_STATE(&own->chase, 1, 90 + func_8005BAE0() % 210);
            }
            break;
        case 4:
            if (!(object->flags & 0x20)) {
                if ((data->energy == data->side->maxEnergy &&
                     (busy >= 0 || enemy->mover.unk10 == 0)) ||
                    (IS_OPPONENT_MARKED(data, enemy) &&
                     data->energy >= func_80043548(data->weapons[0].weapon))) {
                    SET_CHASE_STATE(&own->chase, 0, 0);
                    break;
                }
                own->chase.unk08 = g_time;
            }
            if (func_8002BFA4(object, data, 30, 1) >= 2) {
                target = (Object *)func_8002C1C4(object, data->unk410, &own->chase, 0x4B000);
                if (target != NULL) {
                    if (object->position.y - object->unkC8->position.y <= 0x13FFF &&
                        own->chase.unk08 >= g_time) {
                        buttons |= D_800DE6BC[3];
                        SET_CHASE_STATE(&own->chase, 4, 75 + func_8005BAE0() % 45);
                    }
                    own->chase.target = target;
                    own->chase.until = g_time + 15;
                    break;
                }
            }
            isNear = 0;
            if (own->chase.unk08 >= g_time ||
                data->energy >= func_80043548(data->weapons[1].weapon)) {
                if (data->unk400 != NULL &&
                    (data->unk3FC <= 0x1DFFF ||
                     (data->unk3FC <= 0x3BFFF && func_8002A2D0(object, data->unk400)))) {
                    isNear = 1;
                    if (data->energy >= func_80043548(data->weapons[1].weapon)) {
                        SET_CHASE_STATE(&own->chase, 0, 0);
                    } else if (own->chase.unk08 < g_time) {
                        SET_CHASE_STATE(&own->chase, 4, 75 + func_8005BAE0() % 45);
                    }
                } else {
                    target = data->unk408;
                    if (target != NULL) {
                        Vec3 between;

                        if (data->unk400 == NULL || data->unk404 <= 0x1DFFF) {
                            break;
                        }
                        delta.x = target->position.x - object->position.x;
                        delta.y = data->unk408->position.y - object->position.y;
                        delta.z = data->unk408->position.z - object->position.z;
                        between.x = data->unk408->position.x - data->unk400->position.x;
                        between.y = data->unk408->position.y - data->unk400->position.y;
                        between.z = data->unk408->position.z - data->unk400->position.z;
                        if ((FixedMul(delta.x, between.x, 12) + FixedMul(delta.z, between.z, 12) >
                                 0 &&
                             FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <
                                 FixedMul(between.x, between.x, 12) +
                                     FixedMul(between.z, between.z, 12)) ||
                            !func_8002A2D0(data->unk400, data->unk408)) {
                            break;
                        }
                    }
                }
            }
            target = func_8002C4BC(object, data, &own->chase);
            if (target != NULL && isNear) {
                buttons |= D_800DE6BC[3];
            }
            break;
        case 1:
            target =
                func_8002C628(object, data, &own->chase, func_8004370C(data->weapons[0].weapon));
            if (own->chase.unk08 <= g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            break;
        case 3:
            target = own->chase.target;
            if (target != NULL) {
                delta.x = target->position.x - object->position.x;
                delta.y = target->position.y - object->position.y;
                delta.z = target->position.z - object->position.z;
                if (FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x18FFFF ||
                    own->chase.unk08 < g_time) {
                    own->chase.unk08 = g_time + 240;
                    own->chase.target = NULL;
                }
                break;
            }
            target = data->unk400;
            if (target == NULL) {
                break;
            }
            if (own->chase.unk08 >= g_time) {
                if (own->chase.unk02 != 1) {
                    delta.x = target->position.x - object->position.x;
                    delta.y = target->position.y - object->position.y;
                    delta.z = target->position.z - object->position.z;
                    if (FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <=
                        0x63FFF) {
                        buttons |= D_800DE6BC[1];
                        own->chase.unk08 = g_time + 90;
                        own->chase.unk02 = 1;
                    }
                }
            } else {
                SET_CHASE_STATE(&own->chase, 0, 0);
            }
            break;
        case 5:
            if (own->state == 6) {
                return D_800DE6BC[2];
            }
            if (own->state < 3) {
                target = own->chase.target;
            } else {
                target = data->unk400;
            }
            if (target != NULL) {
                delta.x = target->position.x - object->position.x;
                delta.y = target->position.y - object->position.y;
                delta.z = target->position.z - object->position.z;
                if (FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x18FFF) {
                    target = NULL;
                }
            }
            break;
        }
    }
    if (own->chase.unk01 != 5 && own->chase.unk01 != 3 && HAS_AIM(data, 0) &&
        data->energy >= func_80043548(data->weapons[0].weapon) &&
        (u32)data->weapons[0].unk10 < func_8004370C(data->weapons[0].weapon) &&
        func_8002A2D0(object, data->weapons[0].target)) {
        buttons |= D_800DE6BC[0];
    }
    if (target == NULL) {
        if (data->unk400 != NULL && own->chase.unk01 != 5) {
            delta.x = data->unk400->position.x - object->position.x;
            delta.y = data->unk400->position.y - object->position.y;
            delta.z = data->unk400->position.z - object->position.z;
            heading = func_8002BB58(&delta, &buttons);
            if (IS_HEADING_FOR(object, heading)) {
                buttons &= 0xFFFF0FFF;
            }
        }
    } else {
        way = func_8002B57C(object, target, &delta);
        height = target->position.y - object->position.y;
        if (target == data->unk400) {
            height += 0x19000;
        }
        if (((way & 0xA0) == 0x20 && delta.y + 0x19000 > 0) ||
            (height > 0 && own->chase.unk01 != 4)) {
            if ((object->flags & 0x20) || !(HELD_BUTTONS(data) & D_800DE6BC[3])) {
                buttons |= D_800DE6BC[3];
            }
        }
        buttons |= func_8002BC74(&object->position);
    }
    return buttons;
}

/* The piece on a cell, its side, and what it would lose. */
static __inline__ TeamUnit *GetHitPiece(MapPos *pos, s32 damage, s32 *side, s32 *lost)
{
    TeamUnit *piece;
    s32 unit;

    do { /* as in a macro; without it the registers differ */
        CellOwner *owner = CELL_OWNER(pos);

        *side = owner->side;
        unit = owner->unit;
    } while (0);
    piece = &D_8011C1C8.teams[*side].units[unit];
    *lost = damage;
    if (piece->health < damage) {
        *lost = piece->health;
    }
    return piece;
}

s32 func_8007459C(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Leaper *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            func_800539F8(object, event, NULL);
            D_801246DC[data->side->side] = func_80072B54;
            own->time = 0;
            own->state = LEAP_NONE;
            own->tilt = 0;
            func_80098F48((u8 *)own, 0, sizeof(Chase));
        } else {
            AddNode(&own->chase.nodes, arg);
        }
        break;
    case 1:
        data->side->unkC4 = 0;
        func_8003517C((void **)own->models, 2, object->flags & 0x8000);
        func_80040028(&own->sheet, 1, data->side->unkB8);
        break;
    case 2:
        func_800401DC(&own->sheet, 1);
        if (own->models[0] != NULL) {
            func_800351FC((void **)own->models, 2);
        }
        break;
    case 10:
        if (!(g_flags & 2) && own->tilt != 0) {
            if (object->unkB8 != own->tilt) {
                object->unkB8 = func_800524D0(own->tilt, object->unkB8, 0x6B);
                func_8009ED08(&object->rotation, -object->unkB8, object->heading + 0x800);
            }
            return 0;
        }
        object->unkB8 = 0;
        break;
    case 11:
        if (!(g_flags & 2) && own->state != LEAP_NONE) {
            if (own->state < LEAP_TOP) {
                return D_800DE6BC[3];
            }
            if (own->state == LEAP_TOP || object->unkB8 != own->tilt) {
                return 0;
            }
            return func_800539F8(object, event, arg) & ~D_800DE6BC[3];
        }
        return func_800539F8(object, event, arg);
    case 14:
        if (own->state >= LEAP_NONE) {
            break;
        }
        if (own->state >= 0) {
            View *view = arg;

            if (own->time >= 2) {
                s32 part = (FIXED_ONE << 12) / ((own->time - 1) << 12);

                if (own->state == LEAP_START) {
                    Vec3 delta;

                    delta.x = object->position.x - view->to.x;
                    delta.y = object->position.y - view->to.y;
                    delta.z = object->position.z - view->to.z;
                    VEC_SCALE(&delta, &delta, part, 12);
                    VEC_ADD(&view->to, &view->to, &delta);
                    delta.x = object->position.x - view->from.x;
                    delta.y = object->position.y - view->from.y;
                    delta.z = object->position.z - view->from.z;
                    delta.y += own->height;
                    VEC_SCALE(&delta, &delta, part, 12);
                    VEC_ADD(&view->from, &view->from, &delta);
                } else {
                    s32 height = view->from.y - view->to.y;

                    view->to = object->position;
                    view->from = object->position;
                    height += FixedMul(own->height - height, part, 12);
                    view->from.y += height;
                }
            } else {
                view->to = object->position;
                view->from = object->position;
                view->from.y += own->height;
            }
            D_80124764[0].flags &= ~1;
            return 0;
        }
        break;
    case 15:
        if ((own->state == LEAP_NONE && own->time != 0) || own->state == LEAP_START) {
            Picture *image;
            s32 width;

            if (own->state == LEAP_NONE) {
                width = (own->time * 106 + 29) / 30;
            } else {
                width = 106;
            }
            func_8004045C(&own->sheet, 0, &image);
            if (data->side->side == 0) {
                func_80098270(XY(20, 200), 0, (s32)image, 0);
                func_8004045C(&own->sheet, 1, &image);
                func_80098270(XY((20 + PICTURE_WIDTH(image)) & 0xFFFF, 200), 0, (s32)image, 0);
                func_80098B2C(XY(24, 204), XY(width & 0xFFFF, 16), 0x1000, 0x80);
                func_8004045C(&own->sheet, 2, &image);
                func_80098270(XY(26, 206), 0, (s32)image, 2);
                func_8004045C(&own->sheet, 3, &image);
                func_80098270(XY((26 + PICTURE_WIDTH(image)) & 0xFFFF, 206), 0, (s32)image, 2);
            } else {
                func_80098270(XY((300 - PICTURE_WIDTH(image) * 2) & 0xFFFF, 200), 0, (s32)image, 0);
                func_8004045C(&own->sheet, 1, &image);
                func_80098270(XY((300 - PICTURE_WIDTH(image)) & 0xFFFF, 200), 0, (s32)image, 0);
                func_80098B2C(XY((296 - width) & 0xFFFF, 204), XY(width & 0xFFFF, 16), 0x1000,
                              0x80);
                func_8004045C(&own->sheet, 2, &image);
                func_80098270(XY((294 - PICTURE_WIDTH(image) * 2) & 0xFFFF, 206), 0, (s32)image, 2);
                func_8004045C(&own->sheet, 3, &image);
                func_80098270(XY((294 - PICTURE_WIDTH(image)) & 0xFFFF, 206), 0, (s32)image, 2);
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            s32 sector;

            *(s32 *)arg = !(object->flags & 0x20) && object->ground != NULL &&
                                  (sector = OBJECT_SECTOR(object)) >= 0 &&
                                  (D_800DE988->level->sectors + sector)->flags << 24 < 0
                              ? 0
                              : 6;
        } else {
            return func_8007357C(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && (mover->unk16 & 0x10)) {
            s32 i;

            for (i = 0; i < 6; i++) {
                MapPos pos;

                pos.x = mover->to->x + D_800C5F64[i].x;
                pos.y = mover->to->y + D_800C5F64[i].y;
                if (func_8003D2F4(&pos) &&
                    (mover->unk2C = func_8007E144(&pos, &mover->cost)) != 0) {
                    s32 damage = (u32)mover->unk2C >> 16;
                    s32 score = -((mover->unit->health << 12) /
                                  ((Side *)D_800DE8EC)[mover->unit->character].maxHealth) *
                                ((Side *)D_800DE8EC)[mover->unit->character].unk3E;
                    MapCell *cell;
                    s32 flags;
                    MapPos *hit = &D_80123E3C[D_800DE914];

                    do {
                        s32 side;
                        s32 lost;
                        s32 value;
                        TeamUnit *piece;

                        hit--;
                        piece = GetHitPiece(hit, damage, &side, &lost);
                        value = (lost << 12) / ((Side *)D_800DE8EC)[piece->character].maxHealth *
                               ((Side *)D_800DE8EC)[piece->character].unk3E;
                        if (side == mover->side) {
                            score -= value;
                        } else {
                            score += value;
                        }
                    } while (hit != D_80123E3C);
                    cell = MAP_CELL(&pos);
                    flags = 2;
                    if (cell->distance != 0) {
                        flags = mover->flags & 1;
                        if (flags != 0 && mover->info->power >= cell->distance >> 12) {
                            flags |= 2;
                        }
                    }
                    if ((flags & 3) == 1 && D_8011C1C8.state.highlight == 1) {
                        if (score > 0) {
                            score >>= 1;
                        } else {
                            score <<= 1;
                        }
                    }
                    func_800A7284(mover, &pos, cell->distance, flags | 0x10, score);
                }
            }
        }
        break;
    }
    case 3:
    case 5:
        func_800539F8(object, event, arg);
        own->time = 0;
        break;
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

static __inline__ s32 IsOpponentAway(WarriorData *data)
{
    Object *opponent = func_800572CC(1 - data->side->side);

    return opponent != NULL && ((WarriorData *)opponent->data)->unk3F8 != 0;
}

/* Moves the warrior with a Diver. The special attack charges while the button is held, and then
 * drops shots from random directions on the place where the opponent will be. */
void func_80075334(Object *object)
{
    WarriorData *data = object->data;
    Diver *own = data->unk4C0;
    Object *other;

    func_80056108(object, data);
    func_80056DDC(object, data);
    switch (own->state) {
    case DIVER_IDLE:
        if (data->flags & 8) {
            if (func_8002F134(object) != 0) {
                data->flags &= ~8;
            } else {
                s16 cost = func_80043548(own->weapon);

                if (data->energy < cost) {
                    data->flags = (data->flags & ~8) | 0x80;
                } else {
                    data->energy -= cost;
                    own->state = DIVER_CHARGING;
                }
            }
        }
        break;
    case DIVER_CHARGING: {
        s8 pressed;
        s8 charging;
        Object *opponent;

        data->unk3D0++;
        data->unk3D6 = 1;
        pressed = (data->flags & 8) != 0;
        data->flags &= ~8;
        if (!(charging = func_8002F134(object) == 7) || !pressed || (object->flags & 0x20) ||
            data->unk3F8 != 0 ||
            ((opponent = func_800572CC(1 - data->side->side)) != NULL &&
             ((WarriorData *)opponent->data)->unk3F8 != 0)) {
            if (charging) {
                func_8002F238(object, -0x180, 0);
            }
            own->state = DIVER_IDLE;
        } else if (func_8002F164(object) >= FIXED_ONE) {
            own->state = DIVER_FIRING;
            own->time = 300;
            own->delay = 15 + func_8005BAE0() % 15;
        }
        break;
    }
    case DIVER_FIRING:
        data->flags &= ~8;
        if (--own->time == 0) {
            own->state = DIVER_IDLE;
        } else if (--own->delay == 0) {
            other = func_800572CC(1 - data->side->side);
            if (other != NULL) {
                Vec3 position;
                Vec3 lastPosition;
                Vec3 delta;
                s32 range = func_80043764(own->weapon) * 15;
                s32 heading;
                s32 pitch;

                VEC_SCALE(&delta, &other->velocity, 15 * FIXED_ONE, 12);
                position = object->position;
                lastPosition = other->lastPosition;
                VEC_ADD(&other->lastPosition, &other->lastPosition, &delta);
                heading = func_8005BAE0() & 0xFFF;
                pitch = 0x400 - ((func_8005BAE0() & 0xFFF) >> 3);
                delta.x = FixedMul(FixedMul(range, func_8005BC24(heading) >> 2, 12),
                                   func_8005BC24(0x400 - pitch) >> 2, 12);
                delta.y = FixedMul(range, func_8005BC24(pitch) >> 2, 12);
                delta.z = FixedMul(FixedMul(range, func_8005BC24(0x400 - heading) >> 2, 12),
                                   func_8005BC24(0x400 - pitch) >> 2, 12);
                VEC_ADD(&object->position, &other->lastPosition, &delta);
                data->weapons[2].weapon = own->weapon;
                data->weapons[2].target = other;
                func_800449C8(object, object, &data->weapons[2]);
                data->weapons[2].weapon = NULL;
                object->position = position;
                other->lastPosition = lastPosition;
            }
            own->delay = 15 + func_8005BAE0() % 15;
        }
        break;
    }
    func_80056C10(object, data);
}

s32 func_800758C0(Object *object, WarriorData *data)
{
    s32 buttons = 0;
    Diver *own = data->unk4C0;
    WarriorData *enemy;
    Object *target = NULL;
    Object *aim;
    s32 busy;
    s32 way;
    s16 heading;
    Vec3 delta;

    busy = func_8002C9FC(data, &enemy);
    if (own->chase.unk02 == 2 && (!(object->flags & 0x20) || data->mover.unk04 <= 0)) {
        buttons |= D_800DE6BC[1];
        own->chase.unk02 = 0;
    }
    if (HAS_AIM(data, 0) && data->energy >= func_80043548(data->weapons[0].weapon) &&
        (u32)data->weapons[0].unk10 <= 0x77FF) {
        buttons = D_800DE6BC[0];
    } else if (!(object->flags & 0x20) && data->energy >= func_80043548(own->weapon) &&
               HAS_SURE_AIM(data, 1) && data->energy >= func_80043548(data->weapons[1].weapon) &&
               (u32)data->weapons[1].unk10 < func_8004370C(data->weapons[1].weapon)) {
        buttons |= D_800DE6BC[3];
        own->chase.unk02 = 2;
    }
    if (own->chase.unk01 == 2) {
        target = func_8002C4BC(object, data, &own->chase);
    } else if ((own->state != 1 &&
                (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy))) ||
               (busy == 0 && data->unk400 != NULL && data->unk3FC <= 0x1E000 &&
                data->mover.unk0A == 0 && own->chase.unk01 != 3 && IS_WEAPON_LOADED(data, 0) &&
                IS_LEAVING(object, data->unk400, &delta)) ||
               IS_CREATURE_NEAR(object, data, 0xC00)) {
        SET_CHASE(&own->chase, 0, own->chase.unk02, NULL, 0);
        target = data->unk400;
    } else {
        switch (own->chase.unk01) {
        case 5:
            if (busy == 0 && own->chase.unk02 == 0 && IS_OPPONENT_OPEN(data, enemy) &&
                IS_DIVE_NEAR(data, own)) {
                own->chase.until = 0;
                SET_CHASE(&own->chase, 3, 0, data->unk400, 0);
            }
            /* fall through */
        case 3:
            aim = own->chase.target;
            if (aim == data->unk400) {
                if (busy == 0 && enemy->mover.unk10 == 0 && !(enemy->flags & 0x40000) &&
                    IS_DIVE_NEAR(data, own)) {
                    if (buttons & D_800DE6BC[0]) {
                        own->chase.until = g_time + 11;
                    } else if ((own->chase.until < g_time || data->unk3FC > 0xF000) &&
                               (data->unk3FC > 0x5000 || aim->velocity.x != 0 ||
                                aim->velocity.z != 0)) {
                        own->chase.until = 0;
                        target = aim;
                    }
                    break;
                }
            } else if (aim == data->unk408) {
                target = aim;
                break;
            }
            own->chase.until = 0;
            SET_CHASE(&own->chase, 0, own->chase.unk02, NULL, 0);
            /* fall through */
        case 0:
        case 4:
            if (busy == 0 && own->chase.unk02 == 0 && IS_OPPONENT_OPEN(data, enemy) &&
                IS_DIVE_NEAR(data, own)) {
                own->chase.until = 0;
                SET_CHASE(&own->chase, 3, 0, data->unk400, 0);
            } else if (data->unk408 != NULL && own->state == 0) {
                SET_CHASE(&own->chase, 5, own->chase.unk02, target = data->unk408, 0);
            } else if (own->chase.unk01 == 4) {
                if (own->state == 1 ||
                    (D_800C9FA4.unk00 != 0 && own->state == 0 && data->unk400 != NULL &&
                     enemy->mover.unk10 == 0 && enemy->mover.unk0A == 0 &&
                     !(enemy->flags & 0x40000) && data->unk3FC > 0x64000 &&
                     !(object->flags & 0x20) && data->energy >= func_80043548(own->weapon) &&
                     !func_8002A2D0(object, data->unk400))) {
                    own->chase.unk02 = 0;
                    return D_800DE6BC[2];
                }
                if (busy != 0 || (data->unk400 != NULL &&
                                  (enemy->mover.unk10 != 0 || (enemy->flags & 0x40000)))) {
                    target = func_8002C4BC(object, data, &own->chase);
                } else {
                    Object *node = own->chase.target;

                    delta.x = node->position.x - object->position.x;
                    delta.y = node->position.y - object->position.y;
                    delta.z = node->position.z - object->position.z;
                    if (FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) > 0x19000) {
                        target = node;
                    } else {
                        SET_CHASE(&own->chase, 0, own->chase.unk02, NULL, 0);
                    }
                }
            } else if (own->chase.nodes.count != 0) {
                target = PickNode(&own->chase.nodes);
                SET_CHASE(&own->chase, 4, own->chase.unk02, target, 0);
            }
            break;
        }
    }
    if ((object->flags & 0x20) && data->mover.unk04 >= 0) {
        buttons |= D_800DE6BC[3];
    }
    if (target != NULL) {
        goto follow;
    }
search:
    if (data->unk400 != NULL && (own->chase.unk01 != 3 || own->chase.until < g_time)) {
        delta.x = data->unk400->position.x - object->position.x;
        delta.y = data->unk400->position.y - object->position.y;
        delta.z = data->unk400->position.z - object->position.z;
        heading = func_8002BB58(&delta, &buttons);
        if (IS_HEADING_FOR(object, heading)) {
            buttons &= 0xFFFF0FFF;
        }
    }
    goto end;
follow:
    way = func_8002B57C(object, target, &delta);
    STEER_UP(object, data, way, &delta, buttons, 0x238);
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= func_8002BC74(&object->position);
end:
    return buttons;
}

s32 func_800766FC(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Diver *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 1:
        own->weapon = data->weapons[2].weapon;
        data->weapons[2].weapon = NULL;
        func_80040028(&own->sheet, 1, data->side->unkB8);
        break;
    case 2:
        func_800401DC(&own->sheet, 1);
        data->weapons[2].weapon = own->weapon;
        own->weapon = NULL;
        break;
    case 0:
        if (arg == NULL) {
            func_800539F8(object, event, NULL);
            D_801246DC[data->side->side] = func_80075334;
            func_80098F48((u8 *)own, 0, sizeof(Chase));
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                AddNode(&own->chase.nodes, node);
            }
        }
        break;
    case 11: {
        s32 buttons = func_800539F8(object, event, arg);

        if (own->state == DIVER_CHARGING) {
            buttons &= ~(D_800DE6BC[3] | 0xF000 | D_800DE6BC[0] | D_800DE6BC[1]);
        }
        return buttons;
    }
    case 15:
        if ((own->state == DIVER_CHARGING && func_8002F134(object) == 7) ||
            (own->state == DIVER_FIRING && own->time > 284)) {
            Picture *image;
            s32 width;

            if (own->state == DIVER_FIRING) {
                width = 106;
            } else {
                width = func_8002F164(object);
                width = (width * 106) >> 12;
                if (width == 0) {
                    width = 1;
                }
            }
            func_8004045C(&own->sheet, 0, &image);
            if (data->side->side == 0) {
                func_80098270(XY(20, 200), 0, (s32)image, 0);
                func_80098B2C(XY(33, 204), XY(width & 0xFFFF, 17), 0x1000, 0x80);
                func_8004045C(&own->sheet, 1, &image);
                func_80098270(XY(36, 205), 0, (s32)image, 2);
            } else {
                func_80098270(XY((300 - PICTURE_WIDTH(image)) & 0xFFFF, 200), 0, (s32)image, 0);
                func_80098B2C(XY((287 - width) & 0xFFFF, 204), XY(width & 0xFFFF, 17), 0x1000,
                              0x80);
                func_8004045C(&own->sheet, 1, &image);
                func_80098270(XY((284 - PICTURE_WIDTH(image)) & 0xFFFF, 205), 0, (s32)image, 2);
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_800758C0(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if (mover->flags & 2) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &D_8011C1C8.teams[side].units[unit];
                if (piece->unk01 == 0) {
                    s32 health = piece->health;
                    s32 damage = (u32)mover->unk2C >> 16;
                    s32 score;

                    if (health < damage) {
                        damage = health;
                    }
                    score = (((piece->maxHealth >> 1) - (health - damage)) << 12) /
                            piece->maxHealth * ((Side *)D_800DE8EC)[piece->character].unk3E;
                    if (score > 0) {
                        func_800A7FF4(mover, score);
                    }
                }
            }
        }
        break;
    }
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

s32 func_80076C70(Object *object, WarriorData *data)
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
    CHECK_WEAPON_READY(ready, data, 1);
    if (ready && func_8002A2D0(object, data->weapons[1].target)) {
        buttons |= D_800DE6BC[1];
    }
    if (HAS_AIM(data, 0) && data->energy >= func_80043548(data->weapons[0].weapon) &&
        (u32)data->weapons[0].unk10 <= 0x13FFF) {
        buttons = D_800DE6BC[0];
    }
    if (own->chase.unk01 == 2) {
        target = func_8002C4BC(object, data, &own->chase);
    } else if (busy > 0 || data->mover.unk10 != 0 || IS_OPPONENT_MARKED(data, enemy) ||
               (busy == 0 && data->unk400 != NULL && data->unk3FC <= 0x14000 &&
                IS_WEAPON_LOADED(data, 0) && IS_LEAVING(object, data->unk400, &delta)) ||
               IS_CREATURE_NEAR(object, data, 0xA00)) {
        SET_CHASE_STATE(&own->chase, 0, 0);
        target = data->unk400;
    } else {
        switch (own->chase.unk01) {
        case 0:
            SET_CHASE_STATE(&own->chase, 1, 90 + func_8005BAE0() % 210);
            /* fall through */
        case 1:
            target = func_8002C628(object, data, &own->chase,
                                   func_8004370C(data->weapons[1].weapon) * 3 >> 1);
            if (D_800C9FA4.unk00 == 2 && target != NULL && target != data->unk400 &&
                data->unk400 != NULL && !(object->flags & 0x20) && data->unk3FC <= 0x1E000 &&
                IS_LEAVING(object, data->unk400, &delta)) {
                buttons |= D_800DE6BC[2];
            }
            if ((data->mover.unk0A == 0 || !IS_WEAPON_LOADED(data, 0) ||
                 (data->unk400 != NULL && (enemy->mover.unk10 != 0 || (enemy->flags & 0x40000)))) &&
                own->chase.unk08 >= g_time) {
                break;
            }
            if (D_800C9FA4.unk00 != 0 && data->mover.unk0A == 0 && own->others.first != NULL &&
                (func_8005BAE0() & 1)) {
                target = PickNode(&own->others);
                SET_CHASE(&own->chase, 4, 0, target, 0);
                break;
            }
            SET_CHASE_STATE(&own->chase, 3, 90 + func_8005BAE0() % 210);
            /* fall through */
        case 3:
            target = data->unk400;
            if (target == NULL || busy != 0 || enemy->mover.unk10 != 0 ||
                (enemy->flags & 0x40000) || own->chase.unk08 < g_time) {
                SET_CHASE_STATE(&own->chase, 0, 0);
            } else if (data->unk3FC <= 0xEFFF ||
                       (!IS_WEAPON_LOADED(data, 0) && data->unk3FC <= 0x18FFF)) {
                target = NULL;
            }
            break;
        case 4:
            target = own->chase.target;
            delta.x = target->position.x - object->position.x;
            delta.y = target->position.y - object->position.y;
            delta.z = target->position.z - object->position.z;
            distance = FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12);
            if (busy == 0 && IS_OPPONENT_OPEN(data, enemy) &&
                (data->mover.unk0A != 0 || data->unk3FC <= 0x13FFF)) {
                target = data->unk400;
                SET_CHASE_STATE(&own->chase, 3, 90 + func_8005BAE0() % 210);
            } else if (data->unk408 != NULL && data->unk404 <= 0x13FFF &&
                       func_80059EF4(data->unk408) == 2 &&
                       FixedMul(data->unk404, data->unk404, 12) < distance) {
                target = data->unk408;
            } else if (distance <= 0x18FFF) {
                target = NULL;
                if (!(object->flags & 0x20) &&
                    data->energy >= func_80043548(data->weapons[2].weapon)) {
                    buttons |= D_800DE6BC[2];
                    SET_CHASE_STATE(&own->chase, 0, 0);
                }
            }
            break;
        }
    }
    if ((object->flags & 0x20) && data->mover.unk04 >= 0) {
        buttons |= D_800DE6BC[3];
    }
    if (target != NULL) {
        goto follow;
    }
search:
    if (data->unk400 != NULL) {
        delta.x = data->unk400->position.x - object->position.x;
        delta.y = data->unk400->position.y - object->position.y;
        delta.z = data->unk400->position.z - object->position.z;
        heading = func_8002BB58(&delta, &buttons);
        if (IS_HEADING_FOR(object, heading)) {
            buttons &= 0xFFFF0FFF;
            if (target == NULL && own->chase.unk01 < 2) {
                if (D_800C9FA4.unk00 != 0 && !(object->flags & 0x20) &&
                    !(HELD_BUTTONS(data) & D_800DE6BC[3])) {
                    buttons |= D_800DE6BC[3];
                }
                if (object->heading == object->targetHeading &&
                    IS_TURN_DUE(object, data, buttons, ready, 1)) {
                    TAKE_OPPONENT(&own->chase, data, target, 15);
                    goto follow;
                }
            }
        }
    }
    goto end;
follow:
    way = func_8002B57C(object, target, &delta);
    STEER_UP(object, data, way, &delta, buttons, 0x238);
    if ((way & 0x80) && FixedMul(delta.x, delta.x, 12) + FixedMul(delta.z, delta.z, 12) <= 0x8FFF) {
        goto search;
    }
    buttons |= func_8002BC74(&object->position);
end:
    return buttons;
}

s32 func_80077BC0(Object *object, s32 event, void *arg)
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
            func_800539F8(object, 0, 0);
            func_80098F48((u8 *)own, 0, sizeof(Chase));
            func_80098F48((u8 *)&own->others, 0, sizeof(own->others));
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
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_80076C70(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && !(mover->unk16 & 8)) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &D_8011C1C8.teams[side].units[unit];
                if (piece->health < piece->maxHealth && piece->unk01 == 0 && piece->unk02 <= 0) {
                    s32 score = ((piece->maxHealth - piece->health * 2) << 12) / piece->maxHealth *
                                ((Side *)D_800DE8EC)[piece->character].unk3E;

                    if (score > 0) {
                        func_800A7FF4(mover, score);
                    }
                }
            }
        }
        break;
    }
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

void func_80077E70(TeamUnit *unit, s32 side, s32 index)
{
    MapPos pos;

    func_8003C8F4(&unit->position, &pos);
    if (unit->unk02 != 0 && unit->health > 0) {
        if (D_8011BDAC[side][index] == NULL) {
            D_8011BDAC[side][index] = func_8003C678(&pos, 9);
        }
    } else if (D_8011BDAC[side][index] != NULL) {
        D_8011BDAC[side][index]->nodeFlags |= NODE_DELETE;
        D_8011BDAC[side][index] = NULL;
    }
    if (unit->unk01 != 0 && unit->health > 0) {
        if (D_8011B7B8[side][index] == NULL) {
            D_8011B7B8[side][index] = func_8003C678(&pos, 10);
        }
    } else if (D_8011B7B8[side][index] != NULL) {
        D_8011B7B8[side][index]->nodeFlags |= NODE_DELETE;
        D_8011B7B8[side][index] = NULL;
    }
}

void func_80078000(Object *object, s32 side, s32 index)
{
    Object *other = D_8011BDAC[side][index];

    if (other != NULL) {
        func_80051EFC(other, object, object, 0);
    }
    other = D_8011B7B8[side][index];

    if (other != NULL) {
        func_80051EFC(other, object, object, 0);
    }
}

void func_8007809C(TeamUnit *unit, s32 side, s32 index)
{
    Object *object = D_8011BDAC[side][index];

    if (object != NULL) {
        func_800521F4(object);
        object->position = unit->position;
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x500;
        object->nodeFlags |= 0x40;
    }
    object = D_8011B7B8[side][index];
    if (object != NULL) {
        func_800521F4(object);
        object->position = unit->position;
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x500;
        object->nodeFlags |= 0x40;
    }
}

void func_800781D4(Object *object, s32 side, s32 index)
{
    Object *other = D_8011BDAC[side][index];

    if (other != NULL) {
        other->position = object->position;
        other->lastPosition = other->position;
        other->unk74 = other->unk76 = other->unk78 = other->unk7A = D_800DE958->unk04 >> 5;
    }
    other = D_8011B7B8[side][index];

    if (other != NULL) {
        other->position = object->position;
        other->lastPosition = other->position;
        other->unk74 = other->unk76 = other->unk78 = other->unk7A = D_800DE958->unk04 >> 5;
    }
}

__inline__ void func_800782DC(void)
{
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *pos = &D_8011C1C8.state.sources[i];

        if (pos->x != -1 && D_8011BF10[i] == NULL) {
            D_8011BF10[i] = func_8003C678(pos, 0);
        }
    }
}

__inline__ s32 func_8007836C(s32 side)
{
    Team *team = &D_8011C1C8.teams[side];
    s32 income = team->home.pos.x != -1 ? 10 : 0;
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *pos = &D_8011C1C8.state.sources[i];

        if (pos->x != -1) {
            s32 holder = func_8003CBEC(side, pos); /* the unit, then its character */

            if (holder != NO_UNIT) {
                s32 value = 20;

                holder = team->units[holder].character;
                if (holder == 3 || holder == 10) {
                    value = 40;
                }
                income += value;
            }
        }
    }
    return income;
}

void func_8007845C(s32 side)
{
    s32 income = func_8007836C(side);

    D_8011C1C8.teams[side].unk04 += income;
    D_8011C1C8.teams[side].unk0C += income;
    func_800782DC();
}

s32 func_80078604(CellRef *cell, s32 side)
{
    CellEffect *effect = D_8011C1C8.state.effects;
    s32 i;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && cell->x == effect->pos.x && cell->y == effect->pos.y &&
            side != effect->side) {
            return effect->turns;
        }
    }
    return 0;
}

void func_8007867C(MapPos *pos, s32 side)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns == 0) {
            effect->side = side;
            effect->turns = 5;
            effect->pos = *pos;
            D_80123738[i] = func_8003C678(pos, side == 5 ? 7 : 8);
            return;
        }
    }
}

__inline__ void func_8007871C(void)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && D_80123738[i] == NULL) {
            D_80123738[i] = func_8003C678(&effect->pos, effect->side == 5 ? 7 : 8);
        }
    }
}

void func_800787D0(void)
{
    s32 i;
    CellEffect *effect = D_8011C1C8.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && --effect->turns == 0) {
            Object *object = D_80123738[i];

            if (object != NULL) {
                object->unk91 = 0;
                object->nodeFlags |= NODE_DELETE;
                D_80123738[i] = NULL;
            }
        }
    }
    func_8007871C();
}

void func_800788F4(void)
{
    PieceInfo *infos = D_800DE980;
    TeamUnit *unit = D_8011C1C8.teams[D_8011C1C8.state.side].units;
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0) {
            MapPos pos;
            TerrainRule *rule;

            func_8003C8F4(&unit->position, &pos);
            rule = &infos[unit->character].terrain[MAP_CELL(&pos)->terrain];
            if (rule->effect == 1) {
                unit->health -= rule->amount;
                if (unit->health <= 0) {
                    func_8003DF18(unit, D_8011C1C8.state.side, i, 1);
                }
            } else if (rule->effect == 2) {
                unit->health += rule->amount;
                if (unit->health > unit->maxHealth) {
                    unit->health = unit->maxHealth;
                }
            }
        }
    }
    func_8007845C(D_8011C1C8.state.side);
    func_800787D0();
}

void func_80078AB0(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        func_80034AA4(&D_8011CC6C[i * 4]);
        func_80034AA4(&D_8011CC6C[i * 4 + 1]);
    }
    func_800647E4();
    func_800401DC(D_8011CC6C, 42);
    FREE_SOUNDS(D_800DE9B0);
    func_800351FC(D_8011B6F8, 12);
    for (i = 12; i < 28; i++) {
        func_800582C0(D_8011B728, i - 12);
    }
}

void func_80078B78(void)
{
    s32 i;

    func_80040028(D_8011CC6C, 42, (s32)D_800DE904->unkA4);
    func_8006481C();
    for (i = 0; i < 2; i++) {
        func_80034A40(&D_8011CC6C[i * 4]);
        func_80034A40(&D_8011CC6C[i * 4 + 1]);
    }
    D_800DE980 = (PieceInfo *)(D_800DE944 + func_8009CED0(D_800DE91C++));
    D_800DE97C = (MapColumn *)(D_800DE944 + func_8009CED0(D_800DE91C++));
    D_800DE958 = (Map *)&D_800DE97C[MAP_SIZE];
    D_800DE9B0 = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C++)));
    func_8003517C(D_8011B6F8, 12, 0x2000000);
    for (i = 12; i < 28; i++) {
        func_80058194(D_8011B728, i - 12);
    }
}

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_80071BFC", D_80018FAC);
