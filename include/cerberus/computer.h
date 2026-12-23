#ifndef COMPUTER_H
#define COMPUTER_H

#include "computer_fighter.h"
#include "u_8001D088.h"
#include "image_sheets.h"
#include "random_trig.h"

/*
 * What the functions share that steer the computer's warriors. Each character has its own, which
 * returns the buttons that the computer holds down. Chase.unk01 is what the warrior is up to: 0
 * nothing, 1 a target from ChooseChaseTarget, 2 one from PickChaseTarget, 3 the opponent.
 */

static __inline__ void AddNode(NodeList *list, LinkedNode *node)
{
    node->next = list->first;
    list->first = node;
    list->count++;
}

/* True when a weapon has a target that is worth a shot: the opponent, anything but a projectile, or
 * a projectile that has slowed down. */
#define HAS_AIM(data, slot)                                                                        \
    ((data)->weapons[slot].target != NULL &&                                                       \
     ((data)->weapons[slot].target == (data)->opponent ||                                            \
      (data)->weapons[slot].target->kind != OBJECT_PROJECTILE ||                                  \
      func_8004386C((data)->weapons[slot].target) >= 0 ||                                          \
      ((data)->weapons[slot].target->holder == NULL &&                                              \
       VEC_DOT(&(data)->weapons[slot].target->velocity,                                            \
               &(data)->weapons[slot].target->velocity) <= 0x3011)))

/* The same without the part about slow projectiles. */
#define HAS_SURE_AIM(data, slot)                                                                   \
    ((data)->weapons[slot].target != NULL &&                                                       \
     ((data)->weapons[slot].target == (data)->opponent ||                                            \
      (data)->weapons[slot].target->kind != OBJECT_PROJECTILE ||                                  \
      func_8004386C((data)->weapons[slot].target) >= 0))

/* True when the opponent can be fought: Chase starts state 3 only then. */
#define IS_OPPONENT_OPEN(data, enemy)                                                              \
    ((data)->opponent != NULL && (enemy)->mover.unk10 == 0 && !((enemy)->flags & 0x40000))

#define IS_WEAPON_LOADED(data, slot)                                                               \
    ((data)->weapons[slot].unk10 != -1 && (data)->weapons[slot].unk06 == 0)

/* Reasons to drop everything and go for the opponent. */
#define IS_OPPONENT_MARKED(data, enemy)                                                            \
    ((data)->opponent != NULL && (enemy)->unk3D6 > 0 && (enemy)->mover.unk10 == 0)
#define IS_CREATURE_NEAR(object, data, distance)                                                   \
    ((data)->threat != NULL && func_8004386C((data)->threat) == 6 &&                               \
     GetPullStrength(object, (data)->threat, 0) > (distance))

/* Goes to another state for a number of frames. Not do { } while (0), which doesn't match. */
#define SET_CHASE(chase, newState, step, newTarget, frames)                   \
    {                                                                         \
        (chase)->unk08 = g_time + (frames);                                   \
        (chase)->target = (newTarget);                                        \
        (chase)->unk01 = (newState);                                          \
        (chase)->unk02 = (step);                                              \
    }

#define SET_CHASE_STATE(chase, newState, frames) SET_CHASE(chase, newState, 0, NULL, frames)

/* Turns to the opponent, for some frames in state 1. */
#define TAKE_OPPONENT(chase, data, newTarget, frames)                         \
    {                                                                         \
        (newTarget) = (data)->opponent;                                         \
        if ((chase)->unk01 == 1) {                                            \
            (chase)->unk02 = 1;                                               \
            (chase)->until = g_time + (frames);                               \
            (chase)->target = (newTarget);                                    \
        }                                                                     \
    }

/* Presses the button to jump or fly up when the target is above at some angle, from minAngle to
 * 90 degrees. The nested ifs keep the compiler from joining the two comparisons. */
#define STEER_CLIMB(data, way, delta, buttons, minAngle)                                           \
    if (((way) & 0x20) && !(HELD_BUTTONS(data) & g_actionButtons[3])) {                                 \
        s32 angle = ArcSine((delta)->y, VEC_LENGTH_LONG(delta)) & 0xFFF;                     \
                                                                                                   \
        if (angle <= 0x400) {                                                                      \
            if (angle >= (minAngle)) {                                                             \
                (buttons) |= g_actionButtons[3];                                                        \
            }                                                                                      \
        }                                                                                          \
    }

/* The same, or stays up when the warrior is in the air already. */
#define STEER_UP(object, data, way, delta, buttons, minAngle)                                      \
    {                                                                                              \
        if ((object)->flags & 0x20) {                                                              \
            if ((way) & 8) {                                                                       \
                (buttons) |= g_actionButtons[3];                                                        \
            }                                                                                      \
        } else {                                                                                   \
            STEER_CLIMB(data, way, delta, buttons, minAngle)                                       \
        }                                                                                          \
    }

/* True when the heading of a warrior is as good as the one of eight directions, as they look from the
 * camera, that is nearest to another heading. */
#define IS_SAME_WAY(turned, wanted)                                                                \
    ((((turned) - g_cameras[0].view.heading + 0x900) & 0xFFF) >> 9 ==                             \
     (((wanted) - g_cameras[0].view.heading + 0x100) & 0xFFF) >> 9)

#define IS_HEADING_FOR(object, wanted) IS_SAME_WAY((object)->targetHeading, wanted)

/* True when an object moves away from another, compared with it. Leaves the difference in delta. */
#define IS_LEAVING(object, other, delta)                                                           \
    ((delta)->x = (object)->lastStep.x - (other)->lastStep.x,                                            \
     (delta)->y = (object)->lastStep.y - (other)->lastStep.y,                                            \
     (delta)->z = (object)->lastStep.z - (other)->lastStep.z,                                            \
     FixedMul((object)->lastStep.x, (delta)->x, 12) + FixedMul((object)->lastStep.z, (delta)->z, 12) < 0)

/* The four buttons that do something in a fight, and the directions. */
#define USED_BUTTONS                                                                               \
    (g_actionButtons[0] | g_actionButtons[1] | g_actionButtons[2] | (u16)(g_actionButtons[3] | 0xF000))

/* The buttons that a side holds down. */
#define HELD_BUTTONS(data) g_lastPlayerButtons[(data)->side->side]

/* True when a weapon has a target and can be used on it. */
static __inline__ s32 IsWeaponReady(WarriorData *data, s32 slot)
{
    s32 ready = 0;

    if (HAS_AIM(data, slot) && data->energy >= GetWeaponCost(data->weapons[slot].weapon) &&
        (u32)data->weapons[slot].unk10 < GetWeaponRange(data->weapons[slot].weapon)) {
        ready = 1;
    }
    return ready;
}

/* The same with HAS_SURE_AIM. Here an inline function doesn't match. */
#define CHECK_WEAPON_READY(ready, data, slot)                                                      \
    {                                                                                              \
        (ready) = 0;                                                                               \
        if (HAS_SURE_AIM(data, slot) &&                                                            \
            (data)->energy >= GetWeaponCost((data)->weapons[slot].weapon) &&                       \
            (u32)(data)->weapons[slot].unk10 < GetWeaponRange((data)->weapons[slot].weapon)) {      \
            (ready) = 1;                                                                           \
        }                                                                                          \
    }

/* Whether to turn to the opponent now: always one time in four, otherwise when a weapon could be
 * used or is loaded. */
#define IS_TURN_DUE(object, data, buttons, ready, slot)                                            \
    (!(HELD_BUTTONS(data) & 0xF000) &&                                                             \
     (!(NextRandom() & 3) ||                                                                    \
      (!((object)->flags & 0x20) && !((buttons) & g_actionButtons[slot]) &&                             \
       ((ready) || !IsShotClear(object, (data)->opponent) || IS_WEAPON_LOADED(data, slot)))))

/* A random one of the nodes of a list that is not empty. */
static __inline__ Object *PickNode(NodeList *list)
{
    s32 left = NextRandom() % list->count;
    LinkedNode *node = list->first;

    while (left-- != 0) {
        node = node->next;
    }
    return (Object *)node;
}

s32 FindWayToObject(Object *object, Object *target, Vec3 *delta);
s32 GetPathStepButtons(Vec3 *position);
Object *ChooseChaseTarget(Object *object, void *moverData, Chase *chase, s32 range);
s32 ChooseDefence(Object *object, WarriorData *data, s32 frames, s8 sometimes);
s32 func_8002C9FC(WarriorData *data, WarriorData **enemy);
s32 ArcSine(s32 opposite, s32 hypotenuse);

#endif
