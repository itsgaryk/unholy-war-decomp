#include "common.h"
#include "u_8004CF94.h"

s32 D_800DE770;

void func_8004CF94(s32 first, s32 second)
{
    if (D_800DE770 < PAIR_LIST_LENGTH) {
        D_800E01C4[D_800DE770].first = first;
        D_800E01C4[D_800DE770].second = second;
        D_800DE770++;
    }
}

/* Tests all pairs of objects, and each object and the emitters, for hits. */
void func_8004CFD8(void)
{
    Object *object;

    for (object = D_800DE8F0; object != NULL; object = object->next) {
        D_800DE770 = 0;
        if (!(object->flags & 0x2000)) {
            func_8004CAE8(object);
            if (!(object->flags & 0x2000)) {
                continue;
            }
        }
        if (object->unk92 == 0 || object->unk92 == 4) {
            continue;
        }
        if (object->nodeFlags & NODE_VISIBLE) {
            if (object->unk92 != OBJECT_WARRIOR) {
                continue;
            }
        } else {
            Vec3 position = object->lastPosition;
            s32 size = object->unk7A;
            Object *other = object->next;
            s32 (*hits)() = D_8011D658[object->unk92];
            s32 (*moves)() = D_8011B78C[object->unk92];

            for (; other != NULL; other = other->next) {
                s32 (*otherHits)();
                s32 first;
                s32 second;
                Vec3 speed;
                s32 reach; /* then whether they meet and when: the match needs one variable */

                if (!(other->flags & 0x2000)) {
                    func_8004CAE8(other);
                    if (!(other->flags & 0x2000)) {
                        continue;
                    }
                }
                if (other->unk92 == 0 || other->unk92 == 4 || (other->nodeFlags & NODE_VISIBLE)) {
                    continue;
                }
                first = hits(object, other, -2);
                if (first == -2) {
                    continue;
                }
                otherHits = D_8011D658[other->unk92];
                second = otherHits(other, object, -2);
                if (!(first | second)) {
                    continue;
                }
                speed.x = object->velocity.x - other->velocity.x;
                speed.y = object->velocity.y - other->velocity.y;
                speed.z = object->velocity.z - other->velocity.z;
                reach = ((size + other->unk7A) << 5) + func_8003524C(speed.x, speed.y, speed.z);
                if (first <= 0 && second <= 0) {
                    reach = IS_WITHIN(&position, &other->lastPosition, reach);
                } else {
                    Vec3 delta;
                    s32 distance;

                    delta.x = other->lastPosition.x - position.x;
                    delta.y = other->lastPosition.y - position.y;
                    delta.z = other->lastPosition.z - position.z;
                    distance = func_8003524C(delta.x, delta.y, delta.z) + 1;
                    if (distance < first) {
                        first = moves(object, other, distance);
                    } else if (first > 0) {
                        first = 0;
                    }
                    if (distance < second) {
                        second = D_8011B78C[other->unk92](other, object, distance);
                    } else if (second > 0) {
                        second = 0;
                    }
                    reach = (first | second) && distance < reach;
                }
                if (reach) {
                    reach = func_80049510(object, other, &speed);
                    if (reach <= 0x1000) {
                        if (first && hits(object, other, reach) && object->unkA2 >= reach) {
                            object->unkA2 = reach;
                        }
                        if (second && otherHits(other, object, reach) && other->unkA2 >= reach) {
                            other->unkA2 = reach;
                        }
                    }
                }
            }
        }
        if (object->spheres != NULL) {
            s32 kind = object->unk92;
            SoundEmitter *emitter;

            if (kind == OBJECT_SUMMONED) {
                kind = OBJECT_WARRIOR;
            }
            for (emitter = D_800DE988->unk68[kind]; emitter != NULL; emitter = emitter->unk00) {
                if (!(emitter->flags & 0x81) && !(emitter->unk52 & 1)) {
                    s32 distance = (emitter->unk5A << 5) + 0xF000;

                    if (IS_WITHIN(&object->lastPosition, &emitter->position, distance) &&
                        D_8011D658[object->unk92](object, emitter, -1)) {
                        func_80049888(object, emitter);
                    }
                }
            }
        }
        if (D_800DE770 != 0) {
            Pair *pair = D_800E01C4;

            do {
                if (object->unkA2 >= pair->second && pair->first != 0) {
                    func_8005A74C((SoundEmitter *)pair->first, 0);
                }
                pair++;
            } while (--D_800DE770 != 0);
        }
    }
}
