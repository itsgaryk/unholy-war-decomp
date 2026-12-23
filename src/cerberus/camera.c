#include "common.h"
#include "fixed.h"
#include "sdk.h"
#include "camera.h"
#include "computer_fighter.h"
#include "u_8009D838.h"
#include "random_trig.h"
#include "sfx_queue.h"
#include "u_8005CCB0.h"
#include "map_board.h"
#include "lighting.h"
#include "weapons.h"
#include "u_8005E2E4.h"
#include "u_80071BFC.h"
#include "u_800539F8.h"
#include "message_box.h"
#include "gte.h"
#include "strategy.h"

s16 g_shakeFrames; /* frames left of a shake (ShakeCamera), */
s16 g_shakeStrength; /* and how strong it is */
/* How far the camera of a fight stays away while there is nobody to follow, or -1. */
s32 D_800DE720;

/* Moves a track on by step, and goes to end if it was at its end. */
#define ADVANCE_TRACK(track, step, end)                                       \
{                                                                             \
    u32 time = track->time + step;                                            \
    u32 length = KEY_TIME(track->length);                                     \
                                                                              \
    track->time = time;                                                       \
    if (time >= length) {                                                     \
        if (!(track->flags & 2)) {                                            \
            if (time > length) {                                              \
                track->time -= step;                                          \
                if (step < 0) {                                               \
                    if (track->time == 0) {                                   \
                        goto end;                                             \
                    }                                                         \
                    track->time = 0;                                          \
                } else {                                                      \
                    if (track->time == length) {                              \
                        goto end;                                             \
                    }                                                         \
                    track->time = length;                                     \
                }                                                             \
            }                                                                 \
        } else if ((s32)track->time < 0) {                                    \
            track->time += length;                                            \
        } else {                                                              \
            track->time = 0;                                                  \
        }                                                                     \
    }                                                                         \
}

/* Moves something along the places of a track, but no further than distance. Returns whether it
 * moved. */
s8 MoveAlongTrack(KeyTrack *track, Vec3 *place, s32 step, s32 distance)
{
    s32 whole = distance; /* distance is what is left of it */

    do {
        u32 old = track->time;

        ADVANCE_TRACK(track, step, end);
        if (track->time != old + step && (track->flags & 3) != 3) {
            GetTrackPosition(track->time, track, place);
        } else {
            Vec3 delta;
            Vec3 next;
            s32 length;

            GetTrackPosition(track->time, track, &next);
            VEC_SUB(&delta, &next, place);
            length = VEC_LENGTH(&delta);
            if (length < distance) {
                distance -= length;
                *place = next;
            } else {
                length = FixedMul(distance, 0x40000000 / length, 18);
                distance = 0;
                VEC_SCALE(&delta, &delta, length, 12);
                VEC_ADD(place, place, &delta);
                step = FixedMul(step, length, 12);
                track->time = old;
                ADVANCE_TRACK(track, step, end);
            }
        }
    } while (distance != 0);
end:
    return distance != whole;
}

#define IS_OUTSIDE(angle, range) ((((s16)(angle) + ((range) >> 1)) & 0xFFF) > (range))

/* Turns an angle to -0x7FF to 0x800, and keeps it within half of the range to either side. */
#define LIMIT_TURN(angle, range)                                              \
    {                                                                         \
        if ((s16)(angle) > 0x800) {                                           \
            (angle) -= 0x1000;                                                \
        }                                                                     \
        if (IS_OUTSIDE(angle, range)) {                                       \
            if ((s16)(angle) < 0) {                                           \
                (angle) = -((range) >> 1);                                    \
            } else {                                                          \
                (angle) = (range) >> 1;                                       \
            }                                                                 \
        }                                                                     \
    }

/* Turns the part of a channel towards the target, or back without one. */
void AimChannelAt(ObjectChannel *channel, Object *target, s32 always)
{
    RotMatrix rotation;
    RotMatrix inverse;
    Vec3 delta;
    Vec3 local;
    RotMatrix saved;
    s32 tilt;
    s32 turn;

    gte_MulMatrix0(&channel->node->rotation, &channel->rotation, &rotation);
    TRANSPOSE_MATRIX(&rotation, &inverse);
    if (target == NULL) {
        tilt = 0;
        turn = 0;
    } else {
        VEC_SUB(&delta, &target->lastPosition, &channel->node->position);
        ROTATE_VECTOR(&inverse, &delta, &local, &saved);
        tilt = ArcSine(-local.y, VEC_LENGTH_LONG(&local));
        turn = VectorAngle(local.z, local.x);
        if (always == 0 &&
            (IS_OUTSIDE(turn, channel->maxTurn) || IS_OUTSIDE(tilt, channel->maxTilt))) {
            tilt = 0;
            turn = 0;
        }
    }
    tilt = StepAngle((s16)tilt, channel->tilt, channel->unk08);
    LIMIT_TURN(tilt, channel->maxTilt);
    turn = StepAngle((s16)turn, channel->turn, channel->unk08);
    LIMIT_TURN(turn, channel->maxTurn);
    channel->tilt = tilt;
    channel->turn = turn;
    if ((s16)turn != 0 || (s16)tilt != 0) {
        gte_MulMatrix0(&inverse, &channel->node->rotation, &inverse);
        MultiplyRotationYX(&saved, &rotation, tilt, turn);
        gte_MulMatrix0(&saved, &inverse, &channel->node->rotation);
    }
}

/* Finds where the animation of an object has put one of its parts, and places the part. */
void PoseNode(Object *object, ObjectNode *parent, ObjectNode *node)
{
    Anim *anim;
    KeyTrack *track;
    MeshPart *part;
    s32 i; /* the track of the part, then the channel, then whether there is a target */
    s32 kind = node->kind;

    if (kind != 2) {
        if (object != NULL && (anim = object->animData) != NULL) {
            Vec3 value;

            i = node->anim.indices[0];
            if (i >= 0) {
                track = &anim->tracks[0][i];
                if (track->flags & 8) {
                    track->flags &= ~8;
                    GetTrackPosition(track->time, track, &node->offset);
                }
            }
            i = node->anim.indices[1];
            if (i >= 0) {
                track = &anim->tracks[1][i];
                if (track->flags & 8) {
                    track->flags &= ~8;
                    GetTrackTurn(track->time, track, (Quaternion *)&node->turn);
                }
            }
            i = node->anim.indices[3];
            if (i >= 0) {
                track = &anim->tracks[3][i];
                if (track->flags & 8) {
                    track->flags &= ~8;
                    GetTrackPosition(track->time, track, &value);
                    if (kind == 3) {
                        VectorNode *v = (VectorNode *)node;

                        v->x = value.x >> 5;
                        v->y = value.y >> 5;
                        v->z = value.z >> 5;
                        v->length = VEC_DOT(&value, &value) < 0
                                        ? SquareRoot12((u32)VEC_DOT(&value, &value) >> 2) >> 4
                                        : SquareRoot12(VEC_DOT(&value, &value)) >> 5;
                    } else if (kind == 4) {
                        SetLightRgb((Light *)node, &value);
                    } else if (kind == 7) {
                        node->unk5C = value.x >> 5;
                        node->unk5E = value.y >> 5;
                    }
                }
            }
            if (!(object->flags & 1)) {
                if (kind == 1) {
                    i = ((MeshNode *)node)->shapeTrack;
                    part = &((MeshNode *)node)->part;
                } else {
                    i = -1;
                    if (kind == 5) {
                        i = (s8)node->unk53;
                        part = (MeshPart *)&node->unk54;
                    }
                }
                if (i >= 0) {
                    track = &anim->tracks[4][i];
                    if (track->flags & 8) {
                        track->flags &= ~8;
                        MorphPart(track->time, track, (Mesh *)object, part);
                    }
                }
            }
        }
        gte_SetRotMatrix(&parent->rotation);
        ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
        VEC_ADD(&node->position, &node->position, &parent->position);
        ApplyTurn((MATRIX *)&node->rotation, &node->turn);
        if (kind == 5) {
            i = node->unk52;
            if (i != 0) {
                ObjectChannel *channel = &object->channels[i - 1];
                Object *target;

                if (object->updateIndex != 6) {
                    i = 0;
                    target = NULL;
                } else {
                    i = GetSlotTarget(*(WeaponSlot **)&object->heading, 1, i, &target);
                }
                AimChannelAt(channel, target, i);
            }
        }
    }
}

/* Moves the animations of an object on by direction frames, or for 0 to where it says it starts. */
void StepObjectAnim(Object *object, s32 direction)
{
    s32 start;
    s8 changed;
    Anim *anim;
    KeyTrack *track;
    s32 count;
    s32 i;

    if (direction == 0) {
        if (object->updateIndex == 5) {
            start = object->timer;
        } else if (object->updateIndex == 7) {
            start = ((Object *)object->velocity.z)->timer;
        } else {
            /* The match needs this loop and the one below: perhaps macros. */
            do {
                start = 0;
            } while (0);
        }
    } else if (object->flags & 0x204) {
        direction = 0;
    }
    changed = direction == 0;
    if (!changed) {
        direction <<= 7;
    }
    anim = object->animData;
    if (anim != NULL) {
        for (i = 0; i < 6; i++) {
            count = anim->counts[i];
            if (count != 0) {
                track = anim->tracks[i];
                if (track->flags & 4) {
                    if (i == 0) {
                        if (direction != 0) {
                            if (MoveAlongTrack(track, &object->offset, direction,
                                              object->animSpeed << 5)) {
                                changed = 1;
                            }
                            goto next;
                        }
                    } else {
                        if (track->time != anim->tracks[0]->time) {
                            track->time = anim->tracks[0]->time;
                            track->flags |= 8;
                            changed = 1;
                        }
                        goto next;
                    }
                }
                do {
                    if (track->keys != NO_TRACK) {
                        if (direction == 0) {
                            u32 length = KEY_TIME(track->length);

                            if (object->flags & 0x204) {
                                if (object->flags & 4) {
                                    track->time = 0;
                                } else if (!(track->flags & 2)) {
                                    track->time = length;
                                } else {
                                    track->time = length - 0x80;
                                }
                            } else if (track->flags & 2) {
                                track->time = (u32)(start << 7) % length;
                            } else if (start < length) {
                                /* The match needs this loop: perhaps a macro. */
                                do {
                                    track->time = start << 7;
                                } while (0);
                            } else {
                                track->time = length;
                            }
                        } else {
                            ADVANCE_TRACK(track, direction, next);
                            changed = 1;
                        }
                        track->flags |= 8;
                    }
next:
                    track++;
                } while (--count != 0);
            }
        }
    }
    if (!changed) {
        object->flags &= ~0x4000;
    } else {
        object->flags &= ~0x204;
    }
    object->nodeFlags |= 0x40;
}

void ScrollNodeTexture(ObjectNode *node)
{
    KeyTrack *track = node->anim.track;
    Vec3 value;
    u32 old;
    u32 end;

    if (track != NO_TRACK) {
        old = track->time;
        end = KEY_TIME(track->length);
        track->time = old + 0x80;
        if (track->time >= end) {
            if (!(track->flags & 2)) {
                if (track->time > end) {
                    track->time = old;
                    if (old == end) {
                        return;
                    }
                    track->time = end;
                }
            } else if ((s32)track->time < 0) {
                track->time += end;
            } else {
                track->time = 0;
            }
        }
        GetTrackPosition(track->time, track, &value);
        node->unk5C = value.x >> 5;
        node->unk5E = value.y >> 5;
    }
}

__inline__ void OrbitView(View *view, s32 distance, s32 flat, s32 rise)
{
    s32 side;

    if (flat == 0x1000) {
        flat = Sine(0x400 - view->unk00) >> 2;
    }
    if (rise == 0x1000) {
        rise = Sine(view->unk00) >> 2;
    }
    side = FixedMul(Sine(view->heading) >> 2, distance, 12);
    side = FixedMul(side, flat, 12);
    view->from.x = view->to.x - side;
    view->from.y = view->to.y + FixedMul(rise, distance, 12);
    side = FixedMul(Sine(0x400 - view->heading) >> 2, distance, 12);
    side = FixedMul(side, flat, 12);
    view->from.z = view->to.z - side;
}

__inline__ s32 MeasureView(View *view)
{
    Vec3 delta;
    s32 length;
    s32 angle;

    delta.x = view->to.x - view->from.x;
    delta.y = view->to.y - view->from.y;
    delta.z = view->to.z - view->from.z;
    length = VEC_LENGTH(&delta);
    angle = VectorAngle(delta.z, delta.x);
    if ((s16)angle != 0x1000) {
        view->heading = angle;
    }
    angle = ArcSine(delta.y, length);
    if ((s16)angle != 0x1000) {
        view->unk00 = -angle & 0xFFF;
    }
    return length;
}

void HandleMapViewInput(s32 side, MapView *view)
{
    s32 pressed = g_playerButtons[side] & ~g_lastPlayerButtons[side];
    s32 goal;
    s32 delta;

    if (pressed & 4) {
        if (view->distanceStep++ == 2) {
            view->distanceStep = 0;
        }
    }
    goal = DistanceGoal(view);
    if (goal != view->distance) {
        delta = goal - view->distance;
        if ((u32)(delta + 0xFFF) < 0x1FFF) {
            view->distance = goal;
        } else {
            view->distance += delta >> 1;
        }
    }
    if (pressed & 1) {
        if (--view->pitchStep < 0) {
            view->pitchStep = 5;
            if (view->pitch < D_800C5DA4[5]) {
                view->pitch += 0x1000;
            }
        }
    } else if (pressed & 2) {
        if (++view->pitchStep == 6) {
            view->pitchStep = 0;
            if (view->pitch > D_800C5DA4[0]) {
                view->pitch -= 0x1000;
            }
        }
    }
    goal = D_800C5DA4[view->pitchStep];
    delta = goal - view->pitch;
    if (delta != 0) {
        if (delta > 0) {
            if (delta < 0x17) {
                view->pitch = goal;
            } else if (delta < 0x45) {
                view->pitch += 0x2D;
            } else {
                view->pitch += 0x44;
            }
        } else if (delta >= -0x16) {
            view->pitch = goal;
        } else if (delta < -0x44) {
            view->pitch -= 0x44;
        } else {
            view->pitch -= 0x2D;
        }
    }
    if (pressed & 8) {
        if (view->heightStep++ == 2) {
            view->heightStep = 0;
        }
    }
    goal = HeightGoal(view);
    if (goal != view->height) {
        delta = goal - view->height;
        if ((u32)(delta + 0x3F) < 0x7F) {
            view->height = goal;
        } else if (delta >= 0x45) {
            view->height += 0x44;
        } else if (delta < -0x44) {
            view->height -= 0x44;
        } else {
            view->height += delta >> 1;
        }
    }
    if (g_flags & 2) {
        if (pressed & 4) {
            QueueBankSfx(g_strategySounds, 1);
        }
        if (pressed & 0xB) {
            QueueBankSfx(g_strategySounds, 0);
        }
    }
}

s32 GetCameraWait(void)
{
    if (g_flags & 0x10) {
        return 1;
    }
    return g_cameraWait[0];
}

void SetCameraWait(s16 value)
{
    g_cameraWait[0] = value;
}

#define SET_ANGLE_CHANGE(change, from, to)                                    \
    {                                                                         \
        change = (to) - (from);                                               \
        if (change < -0x800) {                                                \
            change += 0x1000;                                                 \
        } else if (change > 0x800) {                                          \
            change -= 0x1000;                                                 \
        }                                                                     \
    }

/* Lets a move take no fewer frames than this. */
static __inline__ void AtLeast(s32 frames)
{
    if (g_cameraWait[0] < frames) {
        g_cameraWait[0] = frames;
    }
}
/* Starts to move the camera to a view, in `time` frames or, for 0 or less, in as many as fit the
 * way but at least -time. Without a view, GetCameraWait gives `time` from now on. */
void MoveCameraTo(View *view, s32 time)
{
    Vec3 delta;
    s32 distance;

    if (view == NULL) {
        g_cameraWait[0] = time;
        g_cameraMove.done = 0x1000;
        g_cameraMove.step = 0;
        return;
    }
    if (view->unk00 < 0) {
        distance = MeasureView(view);
    } else {
        distance = view->from.x;
        OrbitView(view, distance, 0x1000, 0x1000);
    }
    if (view->screen == 0) {
        view->screen = GetDefaultScreenDistance(g_cameras);
    }
    g_cameraMove.start = g_cameras[0].view;
    SET_ANGLE_CHANGE(g_cameraMove.change.unk00, g_cameraMove.start.unk00, view->unk00);
    SET_ANGLE_CHANGE(g_cameraMove.change.heading, g_cameraMove.start.heading, view->heading);
    SET_ANGLE_CHANGE(g_cameraMove.change.unk04, g_cameraMove.start.unk04, view->unk04);
    g_cameraMove.change.screen = view->screen - g_cameraMove.start.screen;
    g_cameraMove.change.to.x = view->to.x - g_cameraMove.start.to.x;
    g_cameraMove.change.to.y = view->to.y - g_cameraMove.start.to.y;
    g_cameraMove.change.to.z = view->to.z - g_cameraMove.start.to.z;

    if (time > 0) {
        g_cameraWait[0] = time;
    } else {
        delta.x = view->from.x - g_cameraMove.start.from.x;
        delta.y = view->from.y - g_cameraMove.start.from.y;
        delta.z = view->from.z - g_cameraMove.start.from.z;

        delta.x = VEC_LENGTH_LONG(&delta);
        if (delta.x <= 20 << 12) {
            g_cameraWait[0] = time != 0 ? -time : 10;
        } else {
            if (delta.x > 0x63FFF) {
                g_cameraWait[0] = 45;
            } else {
                s32 way = delta.x - (20 << 12);

                g_cameraWait[0] = (FixedMul(way, 0xCCC, 18) * 35 >> 12) + 10;
            }
            if (time != 0 && g_cameraWait[0] < -time) {
                g_cameraWait[0] = -time;
            }
        }
        delta.x = g_cameraMove.change.heading;
        if (delta.x < 0) {
            delta.x = -delta.x;
        }
        delta.x >>= 6;
        AtLeast(delta.x);
    }
    delta.x = g_cameraMove.start.to.x - g_cameraMove.start.from.x;
    delta.y = g_cameraMove.start.to.y - g_cameraMove.start.from.y;
    delta.z = g_cameraMove.start.to.z - g_cameraMove.start.from.z;
    g_cameraMove.start.from.x = VEC_LENGTH_LONG(&delta);
    g_cameraMove.step = 0x1000000 / (g_cameraWait[0] << 12);
    g_cameraMove.done = 0;
    g_cameraMove.change.from.x = distance - g_cameraMove.start.from.x;
}


#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/camera", StepCameraMove);
#else
/* What is left: the eased part is in $v1, not $s0, just before it is taken from 0x1000 (4
 * words). The loops around slope are a trick, which gives it the right register. */
/* Moves the view on by one frame, slowly at the start and at the end. */
void StepCameraMove(View *view)
{
    Vec3 step;
    s32 done;

    if (g_cameraMove.done < 0x1000) {
        g_cameraMove.done += g_cameraMove.step;
        if (g_cameraMove.done >= 0x1000) {
            g_cameraMove.step = 0;
            g_cameraMove.done = 0x1000;
        }
        done = g_cameraMove.done;
        if (done < 0x800) {
            s32 slope;
            s32 square;

            do {
                slope = 0x40000000 / 0x800;
            } while (0);
            square = FixedMul(done, done, 12);
            done = FixedMul(square, slope, 18);
        } else {
            s32 slope;
            s32 square;

            done = 0x1000 - done;
            do {
                slope = 0x40000000 / 0x800;
            } while (0);
            square = FixedMul(done, done, 12);
            done = FixedMul(square, slope, 18);
            done = 0x1000 - done;
        }
        view->unk00 =
            (g_cameraMove.start.unk00 + FixedMul(g_cameraMove.change.unk00, done, 12)) & 0xFFF;
        view->heading =
            (g_cameraMove.start.heading + FixedMul(g_cameraMove.change.heading, done, 12)) & 0xFFF;
        view->unk04 =
            (g_cameraMove.start.unk04 + FixedMul(g_cameraMove.change.unk04, done, 12)) & 0xFFF;
        {
            s32 screen = g_cameraMove.start.screen + FixedMul(g_cameraMove.change.screen, done, 12);

            if (view == &g_cameras[0].view) {
                SetCameraScreenDistance((Camera *)((u8 *)view - 4), screen);
            } else {
                view->screen = screen;
            }
        }
        VEC_SCALE(&step, &g_cameraMove.change.to, done, 12);
        VEC_ADD(&view->to, &g_cameraMove.start.to, &step);
        /* The distance. */
        step.x = g_cameraMove.start.from.x + FixedMul(g_cameraMove.change.from.x, done, 12);
        OrbitView(view, step.x, 0x1000, 0x1000);
        g_cameras[0].flags |= 1;
    }
}
#endif

/* The short way round for the difference of two angles. */
#define SHORT_TURN(turn, difference)                                          \
    {                                                                         \
        s16 difference_ = difference;                                         \
                                                                              \
        turn = difference_;                                                   \
        if (difference_ > 0x800) {                                            \
            /* BUG: should be difference_ - 0x1000. */                        \
            turn = 0x800 - difference_;                                       \
        } else if (difference_ < -0x800) {                                    \
            turn = difference_ + 0x1000;                                      \
        }                                                                     \
    }

/* Turns the camera around what it looks at, by part of the way to the direction and the distance
 * that `to` has from `from`. */
void TurnCameraTowards(Vec3 *from, Vec3 *to, s32 part)
{
    Vec3 delta;
    s32 distance;
    s32 goal;
    s32 flat;
    s32 heading;
    s32 pitch;
    s16 turn;

    delta.x = g_cameras[0].view.to.x - g_cameras[0].view.from.x;
    delta.y = g_cameras[0].view.to.y - g_cameras[0].view.from.y;
    delta.z = g_cameras[0].view.to.z - g_cameras[0].view.from.z;

    distance = VEC_LENGTH_LONG(&delta);
    heading = VectorAngle(delta.z, delta.x);
    pitch = -ArcSine(delta.y, distance) & 0xFFF;
    delta.y = 0;
    flat = VEC_LENGTH_LONG(&delta);
    delta.x = to->x - from->x;
    delta.y = to->y - from->y;
    delta.z = to->z - from->z;

    goal = VEC_LENGTH_LONG(&delta);
    SHORT_TURN(turn, VectorAngle(delta.z, delta.x) - heading);
    heading = (heading + FixedMul(turn, part, 12)) & 0xFFF;
    SHORT_TURN(turn, (-ArcSine(delta.y, goal) & 0xFFF) - pitch);
    pitch += FixedMul(turn, part, 12);
    delta.y = 0;
    flat += FixedMul(VEC_LENGTH_LONG(&delta) - flat, part, 12);
    delta.x = FixedMul(Sine(heading) >> 2, flat, 12);
    delta.z = FixedMul(Sine(0x400 - heading) >> 2, flat, 12);
    distance += FixedMul(goal - distance, part, 12);
    delta.y = -FixedMul(Sine(pitch) >> 2, distance, 12);
    g_cameras[0].view.from.x = g_cameras[0].view.to.x - delta.x;
    g_cameras[0].view.from.y = g_cameras[0].view.to.y - delta.y;
    g_cameras[0].view.from.z = g_cameras[0].view.to.z - delta.z;

    g_cameras[0].flags &= ~1;
}

void ShakeCamera(s16 value)
{
    g_shakeFrames = 10;
    g_shakeStrength = value;
}

#define RAISE_VIEW(view, by)                                                  \
    do {                                                                      \
        s32 by_ = (by);                                                       \
                                                                              \
        (view)->to.y += by_;                                                  \
        (view)->from.y += by_;                                                \
    } while (0)

/* Moves a view by the next step of a shake. */
#define SHAKE_VIEW(view)                                                      \
    if (g_shakeFrames != 0) {                                                    \
        g_shakeFrames--;                                                         \
        RAISE_VIEW(view, FixedMul(g_shakeCurve[g_shakeFrames], g_shakeStrength, 12));   \
    }

/* Puts a view in place, looking down 45 degrees. */
#define PLACE_CAMERA(view, side, forward, distance)                           \
    {                                                                         \
        (view)->from.x = (view)->to.x - FixedMul(side, distance, 12);         \
        (view)->from.y = (view)->to.y + FixedMul(0xB50, distance, 12);        \
        (view)->from.z = (view)->to.z - FixedMul(forward, distance, 12);      \
    }

/* Lets a place move by no more than ten units (0xA000) from the old one. */
#define LIMIT_STEP(place, old)                                                \
    {                                                                         \
        delta.x = (place)->x - (old)->x;                                      \
        delta.y = (place)->y - (old)->y;                                      \
        delta.z = (place)->z - (old)->z;                                      \
        length = VEC_LENGTH_LONG(&delta);                                     \
        max = 0xA000;                                                         \
        if (length > max) {                                                   \
            VEC_SET_LENGTH(&delta, max);                                      \
            VEC_ADD(place, old, &delta);                                      \
            g_cameras[0].flags &= ~1;                                        \
        }                                                                     \
    }

/* Turns the view of a fight so that both fighters are seen, and goes as far back as that takes. */
void FrameFighters(Object **fighters, View *view, s8 start)
{
    SVECTOR normals[PLANE_COUNT];
    Vec3 delta;
    s32 across[2];
    s32 along[2];
    s32 acrossPlane[2];
    s32 alongPlane[2];
    Vec3 oldFrom;
    Vec3 oldTo;
    RotMatrix rotation;
    s32 i;
    s32 side;
    s32 forward;
    s32 distance; /* of the view, and also of a fighter from a plane */
    s32 most;
    s32 max;
    s32 length;

    if (!(g_flags & 0x2000)) {
        oldFrom = view->from;
        oldTo = view->to;
    }
    view->to.x = (fighters[0]->position.x + fighters[1]->position.x) >> 1;
    view->to.y = (fighters[0]->position.y + fighters[1]->position.y) >> 1;
    view->to.z = (fighters[0]->position.z + fighters[1]->position.z) >> 1;
    delta.x = fighters[1]->position.x - fighters[0]->position.x;
    delta.y = fighters[1]->position.y - fighters[0]->position.y;
    delta.z = fighters[1]->position.z - fighters[0]->position.z;
    view->unk00 = 0x200;
    if (start || g_flags & 0x2000) {
        if (g_flags & 0x40000) {
            view->heading = (VectorAngle(delta.z, delta.x) + 0x400) & 0xFFF;
        } else {
            s32 heading = VectorAngle(delta.z, delta.x);

            if ((s16)heading == 0x1000) {
                view->heading = g_cameras[0].view.heading;
            } else {
                s16 turn;

                s16 ahead = g_cameras[0].view.heading - 0x400;
                s16 change = heading - ahead;

                turn = change;
                if (change < -0x800) {
                    turn = change + 0x1000;
                } else if (change > 0x800) {
                    turn = change - 0x1000;
                }
                if (turn >= -0x400 && turn <= 0x400) {
                    view->heading = (heading + 0x400) & 0xFFF;
                } else {
                    view->heading = (heading - 0x400) & 0xFFF;
                }
            }
        }
    } else {
        view->heading = (view->heading + (g_sideCount - 1)) & 0xFFF;
    }
    /* The match needs this loop: perhaps a macro. */
    do {
        gte_SetRotMatrix(&g_world->rotation);
    } while (0);
    TurnLoadedMatrixXYZ(&rotation, -view->unk00, -view->heading, -view->unk04 + 0x800);
    TRANSPOSE_MATRIX(&rotation, &rotation);
    gte_SetRotMatrix(&rotation);
    for (i = 0; i < PLANE_COUNT; i++) {
        gte_ldv0(&g_lowerViewNormals[i]);
        gte_rtv0();
        gte_stsv(&normals[i]);
    }
    side = FixedMul(Sine(view->heading) >> 2, 0xB50, 12);
    forward = FixedMul(Sine(0x400 - view->heading) >> 2, 0xB50, 12);
    distance = 0x1F4000;
    PLACE_CAMERA(view, side, forward, distance);
    for (i = 0; i < 2; i++) {
        delta.x = fighters[i]->position.x - view->from.x;
        delta.y = fighters[i]->position.y - view->from.y;
        delta.z = fighters[i]->position.z - view->from.z;
        delta.y += 0x4000;
        across[i] = VEC_DOT_SV(&delta, &normals[PLANE_LEFT]);
        distance = VEC_DOT_SV(&delta, &normals[PLANE_RIGHT]);
        if (distance >= across[i]) {
            acrossPlane[i] = PLANE_LEFT;
        } else {
            across[i] = distance;
            acrossPlane[i] = PLANE_RIGHT;
        }
        across[i] -= 0x4000;
        along[i] = VEC_DOT_SV(&delta, &normals[PLANE_TOP]);
        distance = VEC_DOT_SV(&delta, &normals[PLANE_BOTTOM]);
        if (distance >= along[i]) {
            alongPlane[i] = PLANE_TOP;
        } else {
            along[i] = distance;
            alongPlane[i] = PLANE_BOTTOM;
        }
        along[i] -= 0x6000;
    }
    distance = 0x14000;
    PLACE_CAMERA(view, side, forward, distance);
    most = 0;
    for (i = 0; i < 2; i++) {
        delta.x = fighters[i]->position.x - view->from.x;
        delta.y = fighters[i]->position.y - view->from.y;
        delta.z = fighters[i]->position.z - view->from.z;
        delta.y += 0x4000;
        if (across[i] > 0) {
            distance = VEC_DOT_SV(&delta, &normals[acrossPlane[i]]) - 0x4000;
            if (distance < 0) {
                distance = FixedMul(distance, 0x40000000 / (distance - across[i]), 18);
                if (distance > most) {
                    most = distance;
                }
            }
        }
        if (along[i] > 0) {
            distance = VEC_DOT_SV(&delta, &normals[alongPlane[i]]) - 0x6000;
            if (distance < 0) {
                distance = FixedMul(distance, 0x40000000 / (distance - along[i]), 18);
                if (distance > most) {
                    most = distance;
                }
            }
        }
    }
    if (most != 0) {
        distance = FixedMul(0x1F4000 - 0x14000, most, 12) + 0x14000;
        PLACE_CAMERA(view, side, forward, distance);
    }
    SHAKE_VIEW(view);
    if (!(g_flags & 0x2000)) {
        LIMIT_STEP(&view->from, &oldFrom);
        LIMIT_STEP(&view->to, &oldTo);
    }
}

/* The camera, once a frame: stays, moves to another view, or follows the map or the fight. */
void UpdateCamera(void)
{
    View moving;
    Object *fighters[2];
    View *view;
    s32 distance; /* also what func_800582E4 returns */
    s8 start;
    s8 moved;

    if (g_cameraWait[0] < 0) {
        g_cameras[0].flags |= 1;
        return;
    }
    start = 0;
    if (g_flags & 0x1000) {
        if (!(g_flags & 0x2000)) {
            if (g_flags & 0x40000) {
                g_flags &= ~0x1000;
                start = 1;
                goto follow;
            }
            g_flags |= 0x2000;
            if (g_flags & 0x40002) {
                g_flags &= ~0x1000;
            }
        } else {
            g_cameras[0].view.heading = (g_cameras[0].view.heading + (g_sideCount - 1)) & 0xFFF;
        }
        if (!(g_flags & 0x40002)) {
            distance = 0x96000;
            if (g_sideCount == 1) {
                distance = 0x64000;
            }
            g_cameras[0].view.unk00 = 0x200;
            g_cameras[0].view.to.x = g_cameras[0].view.to.y = g_cameras[0].view.to.z = 0;
            OrbitView(&g_cameras[0].view, distance, 0xB50, 0xB50);
            g_cameras[0].flags |= 1;
        }
        return;
    }
follow:
    if (!(g_flags & 0x2000)) {
        view = &g_cameras[0].view;
    } else {
        view = &moving;
        moving.unk04 = 0;
        moving.screen = 0;
    }
    if (g_cameraWait[0] != 0) {
        g_cameraWait[0]--;
        g_flags |= 0x4000;
        StepCameraMove(view);
        return;
    }
    if (g_flags & 0x10) {
        g_flags |= 0x4000;
        if (g_shownView.from == NULL || g_shownView.to == NULL) {
            g_cameras[0].flags |= 1;
            if (!(g_flags & 0x8000) && !(g_flags2 & 0x20000)) {
                g_flags &= ~0x10;
            }
        } else {
            g_cameras[0].flags &= ~1;
            view->to = g_shownView.to->position;
            view->from = g_shownView.from->position;
            view->unk04 = g_shownView.from->unk54.half[0];
            SetCameraScreenDistance(
                g_cameras, GetScreenDistanceForAngle(g_cameras, g_shownView.from->unk54.half[1]));
        }
        g_shownView.from = NULL;
        g_shownView.to = NULL;
        return;
    }
    g_flags &= ~0x4000;
    g_cameras[0].flags |= 1;
    if (g_sideCount == 1) {
        MapView *map;

        moved = !(g_flags & 0x20002000);
        if (g_flags & 2) {
            if (!(s8)GetFocusPosition(&view->to)) {
                view->to = GetSideObject(D_800DE94C)->position;
            }
            if ((s8)IsMapBusy()) {
                moved = 0;
            }
        } else if (GetSideObject(D_800DE94C) != NULL) {
            view->to = GetSideObject(D_800DE94C)->position;
        }
        map = (MapView *)func_8003C714(D_800DE94C);
        if (moved) {
            HandleMapViewInput(D_800DE94C, map);
        }
        if (start || g_flags & 0x2000) {
            distance = g_flags & 2 ? map->distanceStep * (20 << 12) + (40 << 12)
                                   : map->distanceStep * (20 << 12) + (20 << 12);
            view->heading = D_800C5DA4[map->pitchStep] & 0xFFF;
            view->unk00 = map->heightStep == 2 ? 0x400 : map->heightStep == 1 ? 0x200 : 0x155;
            map->distance = distance;
            map->pitch = view->heading;
            map->height = view->unk00;
        } else {
            distance = map->distance;
            view->heading = map->pitch & 0xFFF;
            view->unk00 = map->height & 0xFFF;
        }
        OrbitView(view, distance, 0x1000, 0x1000);
    } else {
        distance = func_800582E4(fighters, (s32)view);
        if (distance != 0) {
            view->heading = (view->heading + (g_sideCount - 1)) & 0xFFF;
            if (distance == -1) {
                if (D_800DE720 == -1) {
                    Vec3 delta;

                    delta.x = view->from.x - view->to.x;
                    delta.y = view->from.y - view->to.y;
                    delta.z = view->from.z - view->to.z;
                    D_800DE720 = VEC_LENGTH(&delta);
                }
                OrbitView(view, D_800DE720, 0x1000, 0x1000);
            }
            SHAKE_VIEW(view);
            return;
        }
        D_800DE720 = -1;
        FrameFighters(fighters, view, start);
    }
    if (g_flags & 0x2000) {
        g_flags = (g_flags & ~0x2000) | 0x4000;
        view->unk00 = -1;
        MoveCameraTo(view, 0);
    }
}
