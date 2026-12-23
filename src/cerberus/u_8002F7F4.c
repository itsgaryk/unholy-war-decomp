#include "common.h"
#include "fixed.h"
#include "sdk.h"
#include "u_8002F7F4.h"
#include "u_8002B57C.h"
#include "u_8009D838.h"
#include "u_8005BAE0.h"
#include "u_8005C068.h"
#include "u_8005CCB0.h"
#include "u_8003A648.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002F7F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002FBD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_800303A8);

/* Moves the animations of an object on by direction frames, or for 0 to where it says it starts. */
void func_8003083C(Object *object, s32 direction)
{
    s32 start;
    s8 changed;
    Anim *anim;
    KeyTrack *track;
    s32 count;
    s32 i;

    if (direction == 0) {
        if (object->unk91 == 5) {
            start = object->timer;
        } else if (object->unk91 == 7) {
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
    anim = object->unk7C;
    if (anim != NULL) {
        for (i = 0; i < 6; i++) {
            count = anim->counts[i];
            if (count != 0) {
                track = anim->tracks[i];
                if (track->flags & 4) {
                    if (i == 0) {
                        if (direction != 0) {
                            if (func_8002F7F4(track, object->unk0C, direction,
                                              object->unk84 << 5)) {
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
                                do {
                                    track->time = start << 7;
                                } while (0);
                            } else {
                                track->time = length;
                            }
                        } else {
                            u32 time = track->time + direction;
                            u32 length = KEY_TIME(track->length);

                            track->time = time;
                            if (time >= length) {
                                if (!(track->flags & 2)) {
                                    if (time > length) {
                                        track->time -= direction;
                                        if (direction < 0) {
                                            if (track->time == 0) {
                                                goto next;
                                            }
                                            track->time = 0;
                                        } else {
                                            if (track->time == length) {
                                                goto next;
                                            }
                                            track->time = length;
                                        }
                                    }
                                } else if ((s32)track->time < 0) {
                                    track->time += length;
                                } else {
                                    track->time = 0;
                                }
                            }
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

void func_80030B44(ObjectNode *node)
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
        func_8002D78C(track->time, track, &value);
        node->unk5C = value.x >> 5;
        node->unk5E = value.y >> 5;
    }
}

void func_80030C04(Orbit *orbit, s32 distance, s32 flat, s32 rise)
{
    s32 side;

    if (flat == 0x1000) {
        flat = func_8005BC24(0x400 - orbit->pitch) >> 2;
    }
    if (rise == 0x1000) {
        rise = func_8005BC24(orbit->pitch) >> 2;
    }
    side = FixedMul(func_8005BC24(orbit->yaw) >> 2, distance, 12);
    side = FixedMul(side, flat, 12);
    orbit->eye.x = orbit->target.x - side;
    orbit->eye.y = orbit->target.y + FixedMul(rise, distance, 12);
    side = FixedMul(func_8005BC24(0x400 - orbit->yaw) >> 2, distance, 12);
    side = FixedMul(side, flat, 12);
    orbit->eye.z = orbit->target.z - side;
}

s32 func_80030D60(Orbit *orbit)
{
    Vec3 delta;
    s32 length;
    s32 angle;

    delta.x = orbit->target.x - orbit->eye.x;
    delta.y = orbit->target.y - orbit->eye.y;
    delta.z = orbit->target.z - orbit->eye.z;
    length = VEC_LENGTH(&delta);
    angle = func_8005BD64(delta.z, delta.x);
    if ((s16)angle != 0x1000) {
        orbit->yaw = angle;
    }
    angle = func_8005BE40(delta.y, length);
    if ((s16)angle != 0x1000) {
        orbit->pitch = -angle & 0xFFF;
    }
    return length;
}

void func_80030EF0(s32 side, MapView *view)
{
    s32 pressed = D_800DDD00[side] & ~D_800DDD08[side];
    s32 goal;
    s32 delta;

    if (pressed & 4) {
        if (view->distanceStep++ == 2) {
            view->distanceStep = 0;
        }
    }
    if (g_flags & 2) {
        goal = view->distanceStep * (20 << 12) + (40 << 12);
    } else {
        goal = view->distanceStep * (20 << 12) + (20 << 12);
    }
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
    if (view->heightStep != 2) {
        goal = view->heightStep == 1 ? 0x200 : 0x155;
    } else {
        goal = 0x400;
    }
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
            func_8005CBDC(D_800DE9B0, 1);
        }
        if (pressed & 0xB) {
            func_8005CBDC(D_800DE9B0, 0);
        }
    }
}

s32 func_800311E8(void)
{
    if (g_flags & 0x10) {
        return 1;
    }
    return D_800DFE58;
}

void func_80031210(s16 value)
{
    D_800DFE58 = value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031220);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031B8C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031F98);
