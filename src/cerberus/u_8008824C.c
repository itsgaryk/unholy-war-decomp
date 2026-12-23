#include "common.h"
#include "u_800386AC.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_800539F8.h"
#include "u_8008824C.h"
#include "u_80098270.h"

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008824C", func_8008824C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008824C", func_800887C4);

void func_80089398(Object *object)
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

s32 func_800893DC(Object *object, s32 event, void *arg)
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
            func_800539F8(object, event, 0);
            D_801246DC[data->side->side] = func_8008824C;
            if ((own->swapped & 1) && func_80038850()) {
                Weapon *weapon = data->unk45C.weapon;

                data->unk45C.weapon = data->weapons[1].weapon;
                data->weapons[1].weapon = weapon;
            }
            own->swapped = 0;
            own->effect = NULL;
            own->timer = 0;
            func_80098F48((u8 *)own, 0, 0x2C);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = own->nodes;
                own->nodes = node;
                own->nodeCount++;
            }
        }
        break;
    case 1:
        func_8003517C(own->unk34, 1, object->flags & 0x8000);
        break;
    case 2:
        if (own->unk34[0] != NULL) {
            func_800351FC(own->unk34, 1);
        }
        break;
    case 12: {
        Object *other = arg;

        if (other->unk92 == 0) {
            Weapon *weapon = data->unk45C.weapon;

            data->unk45C.weapon = data->weapons[1].weapon;
            data->weapons[1].weapon = weapon;
            ToggleEffect(data->unk4C0);
        } else if (other->unk92 != 5) {
            func_80043ABC(&data->weapons[0], 3, object, other);
        } else if (!(own->swapped & 1)) {
            func_80043ABC(&data->weapons[1], 1, object, other);
        }
        break;
    }
    case 5:
        if (own->effect != NULL && func_80038850()) {
            own->effect->nodeFlags |= NODE_DELETE;
            own->effect = NULL;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_800887C4(object, data);
        }
        break;
    case 4:
        break;
    case 19: {
        Mover *mover = arg;

        if (mover->flags & 2) {
            mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost);
            if (mover->unk2C != 0) {
                s32 side;
                s32 unit;
                TeamUnit *piece;
                s32 value; /* the health, then what the damage is worth */

                GET_CELL_OWNER(mover->to, &side, &unit);
                piece = &D_8011C1C8.teams[side].units[unit];
                value = piece->health;
                if ((value < piece->maxHealth - 50 || piece->unk02 > 0) && piece->unk01 == 0) {
                    if (piece->unk02 > 0) {
                        value -= piece->health >> 1;
                    }
                    value = ((piece->maxHealth - value) << 12) / piece->maxHealth *
                                ((Side *)D_800DE8EC)[piece->character].unk3E >>
                            1;
                    if (mover->unk16 & 8) {
                        value *= 2;
                    }
                    func_800A7FF4(mover, value);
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

void func_80089814(Object *object)
{
    WarriorData *data = object->data;
    s8 fire;

    func_80056108(object, data);
    func_80056DDC(object, data);
    fire = ((u32)data->flags >> 2) & 1;
    if ((object->velocity.x != 0 || object->velocity.y != 0 || object->velocity.z != 0) &&
        object->unkA2 != 0 && data->unk3D0 == 0) {
        u16 unk9C = data->side->unk9C;

        data->side->unk9C = unk9C * 2;
        if (data->mover.unk0A != 0) {
            data->side->unk9C += unk9C;
        }
        func_80056C10(object, data);
        data->side->unk9C = unk9C;
    } else {
        func_80056C10(object, data);
    }
    if (object->unk91 != 3 && data->unk3F8 == 0) {
        Burrow *burrow = data->unk4C0;

        if (fire && burrow->timer == 0) {
            burrow->timer = 5;
            burrow->hidden = 0;
            object->unk92 = 4;
        }
        if (burrow->timer != 0) {
            burrow->timer--;
            func_800521FC(object, burrow->timer, burrow->hidden);
            if (burrow->timer == 0) {
                if (burrow->hidden == 1) {
                    object->unk92 = OBJECT_WARRIOR;
                } else {
                    burrow->hidden = 1;
                    burrow->timer = 5;
                    func_80036D84(&burrow->target, &object->position, func_8008AC50);
                    object->velocity.x = object->velocity.y = object->velocity.z = 0;
                    object->flags &= ~0x20;
                    func_80052E60(object, &burrow->unk64, 10);
                    object->unk91 = data->side->side + 1;
                    D_801246DC[data->side->side] = func_8008ABB0;
                }
            }
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008824C", func_80089A48);

s32 func_8008A8B0(Object *object, s32 event, void *arg)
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
            func_800539F8(object, event, 0);
            D_801246DC[data->side->side] = func_80089814;
            burrow->timer = burrow->hidden = 0;
            burrow->unkC2 = 1;
            burrow->unk94 = 0;
            func_80098F48((u8 *)burrow, 0, 0x2C);
        } else {
            LinkedNode *node = arg;

            node->next = burrow->nodes;
            burrow->nodes = node;
            burrow->nodeCount++;
        }
        break;
    case 18:
        if (arg != NULL) {
            *(s32 *)arg = data->mover.unk0C != 0 ? 6 : 4;
        } else {
            return func_80089A48(object, data);
        }
        break;
    case 19: {
        Mover *mover = arg;

        if ((mover->flags & 0xA) == 2 && (mover->distance >> 12) > mover->info->power) {
            s32 turns;
            s32 score;

            mover->distance = 0;
            turns = func_80078604(mover->to, mover->unit->character);
            if (turns != 0) {
                mover->distance += (mover->info->power << 12) * ((turns + 1) >> 1);
            }
            score = func_800A81B0(mover);
            mover->distance += mover->info->power << 13;
            if (mover->unk16 == 0x40 &&
                (mover->unk2C = func_8007E144((MapPos *)mover->to, &mover->cost)) != 0) {
                func_800A7284(mover, (MapPos *)mover->to, mover->distance, mover->unk16 | 2, score);
            } else if ((mover->distance >> 12) > mover->info->power + 1) {
                s32 i;

                for (i = 0; i < 6; i++) {
                    MapPos pos;

                    pos.x = mover->to->x + D_800C5F64[i].x;
                    pos.y = mover->to->y + D_800C5F64[i].y;
                    if (func_8003D2F4(&pos) && func_8003BD90(&pos, mover->to)) {
                        mover->unk2C = func_8007E144(&pos, &mover->cost);
                        if (mover->unk2C != 0) {
                            func_800A7284(mover, &pos, mover->distance, mover->unk16 | 2, score);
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

void func_8008ABB0(Object *object)
{
    D_801246DC[2](object);
    if (object->unk92 == OBJECT_WARRIOR) {
        WarriorData *data = object->data;

        object->unk92 = 4;
        if (data->weapons[1].weapon != NULL) {
            func_800449C8(object, object, &data->weapons[1]);
        }
        D_801246DC[data->side->side] = func_80089814;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008824C", func_8008AC50);
#else
/* What is left: the original loads the 1 of the result after the comparison (3 words) */
s32 func_8008AC50(Vec3 *from, Vec3 *to, s32 step)
{
    if (step == 0) {
        return 0;
    }
    if (step == 1) {
        s32 x = (to->x - from->x) >> 12;
        s32 z = (to->z - from->z) >> 12;

        return x * x + z * z >= 2500;
    }
    return 1;
}
#endif

