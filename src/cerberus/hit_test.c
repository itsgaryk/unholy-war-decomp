#include "common.h"
#include "hit_test.h"

s32 g_hitPairCount;

void AddHitPair(s32 first, s32 second)
{
    if (g_hitPairCount < PAIR_LIST_LENGTH) {
        g_hitPairs[g_hitPairCount].first = first;
        g_hitPairs[g_hitPairCount].second = second;
        g_hitPairCount++;
    }
}

/* Tests all pairs of objects, and each object and the emitters, for hits. */
void TestHits(void)
{
    Object *object;

    for (object = g_objectList; object != NULL; object = object->next) {
        g_hitPairCount = 0;
        if (!(object->flags & 0x2000)) {
            PrepareObjectHits(object);
            if (!(object->flags & 0x2000)) {
                continue;
            }
        }
        if (object->kind == 0 || object->kind == 4) {
            continue;
        }
        if (object->nodeFlags & NODE_HIDDEN) {
            if (object->kind != OBJECT_WARRIOR) {
                continue;
            }
        } else {
            Vec3 position = object->lastPosition;
            s32 size = object->unk7A;
            Object *other = object->next;
            s32 (*hits)() = g_hitHandlers[object->kind];
            s32 (*moves)() = g_nearHandlers[object->kind];

            for (; other != NULL; other = other->next) {
                s32 (*otherHits)();
                s32 first;
                s32 second;
                Vec3 speed;
                s32 reach; /* then whether they meet and when: the match needs one variable */

                if (!(other->flags & 0x2000)) {
                    PrepareObjectHits(other);
                    if (!(other->flags & 0x2000)) {
                        continue;
                    }
                }
                if (other->kind == 0 || other->kind == 4 || (other->nodeFlags & NODE_HIDDEN)) {
                    continue;
                }
                first = hits(object, other, -2);
                if (first == -2) {
                    continue;
                }
                otherHits = g_hitHandlers[other->kind];
                second = otherHits(other, object, -2);
                if (!(first | second)) {
                    continue;
                }
                speed.x = object->velocity.x - other->velocity.x;
                speed.y = object->velocity.y - other->velocity.y;
                speed.z = object->velocity.z - other->velocity.z;
                reach = ((size + other->unk7A) << 5) + EstimateLength(speed.x, speed.y, speed.z);
                if (first <= 0 && second <= 0) {
                    reach = IS_WITHIN(&position, &other->lastPosition, reach);
                } else {
                    Vec3 delta;
                    s32 distance;

                    delta.x = other->lastPosition.x - position.x;
                    delta.y = other->lastPosition.y - position.y;
                    delta.z = other->lastPosition.z - position.z;
                    distance = EstimateLength(delta.x, delta.y, delta.z) + 1;
                    if (distance < first) {
                        first = moves(object, other, distance);
                    } else if (first > 0) {
                        first = 0;
                    }
                    if (distance < second) {
                        second = g_nearHandlers[other->kind](other, object, distance);
                    } else if (second > 0) {
                        second = 0;
                    }
                    reach = (first | second) && distance < reach;
                }
                if (reach) {
                    reach = SweepSpheres(object, other, &speed);
                    if (reach <= 0x1000) {
                        if (first && hits(object, other, reach) && object->hitTime >= reach) {
                            object->hitTime = reach;
                        }
                        if (second && otherHits(other, object, reach) && other->hitTime >= reach) {
                            other->hitTime = reach;
                        }
                    }
                }
            }
        }
        if (object->spheres != NULL) {
            s32 kind = object->kind;
            SoundEmitter *emitter;

            if (kind == OBJECT_SUMMONED) {
                kind = OBJECT_WARRIOR;
            }
            for (emitter = g_world->places[kind]; emitter != NULL; emitter = emitter->unk00) {
                if (!(emitter->flags & 0x81) && !(emitter->unk52 & 1)) {
                    s32 distance = (emitter->unk5A << 5) + 0xF000;

                    if (IS_WITHIN(&object->lastPosition, &emitter->position, distance) &&
                        g_hitHandlers[object->kind](object, emitter, -1)) {
                        CollideWithEmitter(object, emitter);
                    }
                }
            }
        }
        if (g_hitPairCount != 0) {
            Pair *pair = g_hitPairs;

            do {
                if (object->hitTime >= pair->second && pair->first != 0) {
                    TriggerEmitter((SoundEmitter *)pair->first, 0);
                }
                pair++;
            } while (--g_hitPairCount != 0);
        }
    }
}
