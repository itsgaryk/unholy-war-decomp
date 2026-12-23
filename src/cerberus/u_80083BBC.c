#include "common.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_8005242C.h"
#include "u_800539F8.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_80079138.h"
#include "u_80083BBC.h"
#include "u_80098270.h"

static __inline__ s32 NotNegative(s32 value)
{
    if (value < 0) {
        value = 0;
    }
    return value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80083BBC", func_80083BBC);

void func_80084418(Object *object)
{
    WarriorData *data = object->data;
    Swallower *own = data->unk4C0;

    func_80055474(object, data);
    func_80055C3C(object, data);
    if (data->unk3F8 == 0) {
        if (own->sides[data->side->side].time != 0) {
            if (own->sides[data->side->side].time > 0) {
                own->sides[data->side->side].time--;
            } else {
                own->sides[data->side->side].time++;
            }
            data->mover.input = 0xA000;
            if (own->sides[data->side->side].time == 0) {
                object->velocity.x = object->velocity.y = object->velocity.z = 0;
            } else {
                Object *other = func_800572CC(1 - data->side->side);

                if (other != NULL) {
                    Vec3 delta;
                    s32 unk14;
                    s32 unk28;
                    s32 unk18;
                    s32 unk20;

                    delta.x = other->lastPosition.x - object->lastPosition.x;
                    delta.y = other->lastPosition.y - object->lastPosition.y;
                    delta.z = other->lastPosition.z - object->lastPosition.z;
                    delta.x = (s16)func_8005BD64(-delta.z, -delta.x);
                    if (own->sides[data->side->side].time < 0) {
                        delta.x = (delta.x + 0x800) & 0xFFF;
                    }
                    if (delta.y != 0) {
                        delta.y /= own->sides[data->side->side].time;
                        if (delta.y != 0) {
                            if (own->sides[data->side->side].time < 0) {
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
                    object->velocity.x = -(func_8005BC24((s16)delta.x) >> 2);
                    object->velocity.z = -(func_8005BC24((s16)(0x400 - delta.x)) >> 2);
                    data->mover.unk12 <<= 2;
                    unk14 = data->mover.move.unk14;
                    unk28 = data->mover.move.unk28;
                    unk18 = data->mover.move.unk18;
                    unk20 = data->mover.move.unk20;
                    data->mover.move.unk14 = data->mover.move.unk18 = unk14 * 8;
                    data->mover.move.unk28 = data->mover.move.unk20 = unk28 * 8;
                    func_800552C4(object, data);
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
    func_800552C4(object, data);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80083BBC", func_800847C8);

s32 func_800856C8(Object *object, s32 event, void *arg)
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
            func_800539F8(object, event, 0);
            D_8011DCB4[data->side->side] = func_80084418;
            D_801246DC[data->side->side] = func_80083BBC;
            own->sides[data->side->side].time = 0;
            own->log.unk02 = 1;
            own->log.unk03 = 0;
            func_800521F4(object);
            func_80098F48((u8 *)own, 0, 0x2C);
            func_80098F48((u8 *)&own->otherCount, 0, 8);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = own->nodes;
                own->nodes = node;
                own->nodeCount++;
            } else {
                node->next = own->others;
                own->others = node;
                own->otherCount++;
            }
        }
        break;
    case 1:
        data->side->unkC2 = 250;
        func_8003517C(own->unkB8, 1, object->flags & 0x8000);
        func_80040028(own->log.sheets, 5, data->side->unkB8);
        break;
    case 2:
        if (own->unkB8[0] != NULL) {
            func_800351FC(own->unkB8, 1);
        }
        func_800401DC(own->log.sheets, 5);
        break;
    case 10:
        if (object->unk4C != NULL) {
            return 0;
        }
        break;
    case 6:
        if (object->unk4C != NULL) {
            return 0xFFFF000C;
        }
        if (own->sides[data->side->side].time != 0) {
            return 0xFFFF0006;
        }
        break;
    case 3: {
        Object *holder;
        Ground *ground;

        func_800539F8(object, event, arg);
        holder = object->unk4C;
        if (holder != NULL) {
            func_800521F4(object);
            object->velocity.x = object->velocity.y = object->velocity.z = 0;
            object->flags |= 0x20;
            data->mover.unk05 = 0;
            data->mover.unk48 = 0;
            data->mover.unk04 = -1;
            func_8009EB70(&object->rotation, object->heading + 0x800);
            object->ground = holder->ground;
            if (object->ground != NULL) {
                object->position.x = holder->position.x;
                object->position.z = holder->position.z;
                object->groundIndex = holder->groundIndex;
                object->ground = func_8003642C(object, &object->groundIndex);
                if (object->ground == NULL) {
                    object->position.y += 0x4000;
                    func_8003697C(object);
                    object->position.y = holder->position.y;
                }
                ground = object->ground;
                if (ground != NULL) {
                    Vec3 floor;

                    func_800353B4(ground, object->groundIndex, &object->position, &floor);
                    if (floor.y > object->position.y) {
                        object->position.y = floor.y + 0x800;
                    }
                }
            }
        }
        break;
    }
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
            return func_800847C8(object, data);
        }
        break;
    case 15:
        if (object->unk4C != NULL) {
            func_80082724(&own->log, object->unkC2, 100);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 score = -(mover->unk18 >> 2);

                if (score < 0) {
                    score = -0x2000;
                }
                func_800A7284(mover, (MapPos *)mover->to, 0, 6, score);
            }
        }
        break;
    }
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80083BBC", func_80085B4C);

s32 func_8008675C(Object *object, s32 event, void *arg)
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
            func_800539F8(object, 0, 0);
            func_80098F48((u8 *)burrow, 0, 0x2C);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = burrow->nodes;
                burrow->nodes = node;
                burrow->nodeCount++;
            }
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_80085B4C(object, data);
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

                pos.x = mover->from->x + D_800C5F64[i].x;
                pos.y = mover->from->y + D_800C5F64[i].y;
                if (func_8003D2F4(&pos)) {
                    mover->unk2C = func_8007E144(&pos, &mover->cost);
                    if (mover->unk2C != 0) {
                        TeamUnit *piece;

                        GET_CELL_OWNER(&pos, &side, &unit);
                        piece = &D_8011C1C8.teams[side].units[unit];
                        if (piece->unk02 <= 0) {
                            s32 score =
                                ((mover->unit->maxHealth - mover->unit->health) << 12) + 0xA000;

                            func_800A7284(mover, &pos, 0, 2, NotNegative(score - mover->unk18));
                        }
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80083BBC", func_800869F4);

s32 func_800879C0(Object *object, s32 event, void *arg)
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
            func_800539F8(object, 0, 0);
            func_80098F48((u8 *)burrow, 0, 0x2C);
            func_80098F48((u8 *)&burrow->otherCount, 0, 8);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = burrow->nodes;
                burrow->nodes = node;
                burrow->nodeCount++;
            } else {
                node->next = burrow->others;
                burrow->others = node;
                burrow->otherCount++;
            }
        }
        break;
    case 16:
        if (((s16 *)arg)[2] == 0 && !(object->flags & 0x20)) {
            burrow->flags |= 2;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_800869F4(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 2) && mover->distance == 0 && mover->unk18 < 0) {
            MapPos home;

            if (func_80079224(&home, mover->side)) {
                s32 i;

                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = mover->from->x + D_800C5F64[i].x;
                    pos.y = mover->from->y + D_800C5F64[i].y;
                    if (func_8003D2F4(&pos) && ((MAP_CELL(&pos)->unk04 & 0x40) ||
                                                func_800A5CB4(mover->side, &pos) == 0x40)) {
                        mover->unk2C = func_8007E144(&pos, &mover->cost);
                        if (mover->unk2C != 0 && func_800A5ED4(&pos, mover) < mover->unk18) {
                            func_800A7284(mover, &pos, 0, 2, -mover->unk18);
                        }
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
