#include "common.h"
#include "object.h"
#include "gte.h"
#include "u_8005BAE0.h"
#include "u_80040340.h"
#include "u_8004D55C.h"
#include "u_8005CCB0.h"
#include "u_8002F7F4.h"
#include "u_8005242C.h"
#include "u_80079138.h"

Object *D_800DE948;

Object *func_800449C8(Object *object, Object *owner, WeaponSlot *slot)
{
    Weapon *weapon = slot->weapon;
    Attack *attack;
    Object *shot;
    Object *extra;
    s32 count;
    s32 extraCount;
    s32 delay;

    slot->unk06 = weapon->unk06;
    attack = WEAPON_ATTACK(weapon);
    count = attack->shotCount;
    extra = NULL;
    extraCount = attack->unk31;
    delay = attack->delay;
    do {
        if (g_flags & 2) {
            shot = func_80044830(weapon, NULL, owner, 1);
            shot->position = D_8011DFB0.position;
            shot->lastPosition = shot->position;
            shot->unk74 = shot->unk76 = shot->unk78 = shot->unk7A = 0x500;
            if (D_8011DFB0.time == -1) {
                PlayWeaponSound(shot, weapon, 1);
            }
        } else {
            shot = func_80044830(weapon, object, owner, 2);
            if (shot != NULL) {
                ProjectileData *data;
                s32 timer;
                u8 kind;

                weapon->unk09++;
                data = shot->data;
                data->slot.unk06 = 0;
                func_800438DC(&data->slot, 1, -1);
                if ((data->slot.target = slot->target) != NULL) {
                    data->unk22 |= 4;
                }
                if (attack->unk00_2) {
                    Object *to = owner != NULL ? owner : object;

                    func_80051EFC(shot, to, slot->unk08 != NULL ? (Object *)slot->unk08 : to,
                                  !attack->unk00_26);
                }
                if (slot->unk08 != NULL) {
                    shot->position = slot->unk08->position;
                }
                if (slot->key != 0) {
                    ObjectChannel *channel = &object->channels[slot->key - 1];
                    RotMatrix rotation;

                    gte_MulMatrix0(&channel->node->rotation, &channel->rotation, &rotation);
                    shot->heading = func_8005BC74(-rotation.m[2][2], -rotation.m[0][2]);
                    shot->unkB8 = func_8005BE40(rotation.m[1][2], 0x1000) & 0xFFF;
                }
                if (attack->unk42 != 0 && object != NULL && object->flags & 0x10) {
                    ((MoverData *)object->data)->unk12 = attack->unk42;
                }
                timer = weapon->delay;
                timer += delay;
                if (timer != 0) {
                    if (attack->delay != 0) {
                        if ((data->slot.unk08 = slot->unk08) == NULL) {
                            data->slot.unk08 = (ObjectNode *)object;
                        }
                    }
                    shot->timer = timer;
                    shot->nodeFlags |= NODE_VISIBLE;
                } else {
                    data->slot.unk08 = NULL;
                    func_800444A0(shot, weapon);
                    kind = attack->kind;
                    if (kind >= 8 && object->unk50 == 0 && object->flags & 0x10) {
                        AddChange(object, NULL, kind, attack->changeFrames, attack);
                    }
                }
                delay += attack->delay;
                if (extraCount != 0) {
                    extraCount--;
                    extra = func_80044830(weapon, shot, owner, 0);
                    if (extra != NULL) {
                        func_8009EB70(&extra->rotation, extra->heading + 0x800);
                        if (attack->unk00_0) {
                            func_80051EFC(extra, object,
                                          slot->unk08 != NULL ? (Object *)slot->unk08 : object,
                                          !attack->unk00_24);
                        }
                    }
                }
                if (object->unk50 == 0 && !(shot->nodeFlags & NODE_VISIBLE) && data->unk22 & 0x10 &&
                    !attack->unk00_2) {
                    VEC_SUB(&shot->velocity, &shot->position, &object->lastPosition);
                    shot->position = object->lastPosition;
                    shot->lastPosition = shot->position;
                    shot->unk74 = shot->unk76 = shot->unk78 = shot->unk7A = 0x80;
                }
            }
        }
    } while (--count != 0);
    if (!(g_flags & 2) && !attack->unk00_30) {
        PlayFirstWeaponSound(object, weapon);
    }
    D_800DE948 = extra;
    if (weapon->unk44 != 0) {
        func_80032844(weapon->unk44);
    }
    return shot;
}
