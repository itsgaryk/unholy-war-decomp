#include "common.h"
#include "u_8005BAE0.h"
#include "u_80040340.h"
#include "font.h"
#include "u_800451F4.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_8005C068.h"
#include "u_8009CAB8.h"
#include "u_8009CC78.h"
#include "gte.h"
#include "strategy.h"
#include "u_8004D55C.h"

void func_80040340(void)
{
}

/* Swaps the bits of field between the first and the last corner, and gives their distance.
 * The do-while is needed to match: it was probably part of the original macro. */
#define MIRROR(uv0, uv1, last, size, field, one)                                        \
    {                                                                                   \
        u32 first_;                                                                     \
        u32 mask_;                                                                      \
                                                                                        \
        last = uv1 & (field);                                                           \
        mask_ = ~(field);                                                               \
        first_ = uv0 & (field);                                                         \
        do {                                                                            \
            uv0 = (uv0 & mask_) | last;                                                 \
            uv1 = (uv1 & mask_) | first_;                                               \
        } while (0);                                                                    \
        size = last - first_ + (one);                                                   \
    }

/* Turns the frame of an image (its first and last corner, the page and the palette) into a sprite:
 * a corner with the palette, the opposite one with the page, and the width and the height. */
__inline__ void func_80040348(BankImage *image)
{
    /* Nothing uses it, but the function needs its place on the stack to match. */
    s32 unused[8];
    Sprite *sprite = (Sprite *)image;
    s32 flags = sprite->flags; /* later the page and the palette */
    u32 uv0;
    u32 uv1;
    s32 width;
    s32 height;
    u32 uv2;
    u32 uv3; /* before that, the last corner in MIRROR */

    if (!(flags & 0x1F400)) {
        uv0 = sprite->uv0;
        uv1 = uv0 >> 16;
        if (flags & 8) {
            MIRROR(uv0, uv1, uv3, width, 0xFF, 1);
        } else {
            width = (uv1 & 0xFF) - (uv0 & 0xFF) + 1;
        }
        if (flags & 0x10) {
            MIRROR(uv0, uv1, uv3, height, 0xFF00, 0x100);
        } else {
            height = (uv1 & 0xFF00) - (uv0 & 0xFF00) + 0x100;
        }
        uv2 = (uv0 & 0xFF00) | (uv1 & 0xFF);
        uv3 = (uv1 & 0xFF00) | (uv0 & 0xFF);
        uv2 |= (flags & 0x60) << 16;
        flags = sprite->uv1;
        uv0 = (uv0 & 0xFFFF) | (flags & 0xFFFF0000);
        sprite->uv2 = uv1 | (width << 16);
        sprite->uv3 = uv3 | (height << 8);
        sprite->uv0 = uv0;
        sprite->uv1 = uv2 | (flags << 16);
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_8004045C);
#else
/* What is left: 11 of 210 words, 9 with ? : in ShowFrame. $t3 and $t4 are swapped (0x1F400 and the
 * mask ~0xFF): 0x1F400 comes second by a priority of 2545 to 4657, or to 2671 without the loop in
 * MIRROR, which func_80040348 needs. */
static inline s8 ShowFrame(SheetRef *sheet, DrawnImage **image, BankPart *part, s32 index)
{
    BankFrame *frames;

    GetFont(sheet, image, &frames);
    if (((BankFrames *)part->data)->last < index) {
        do {
            (*image)->at.frame = frames[0];
            func_80040348((BankImage *)*image);
        } while (0);
        return 0;
    }
    do {
        (*image)->at.frame = frames[index];
        func_80040348((BankImage *)*image);
    } while (0);
    return 1;
}

/* Finds the image that a sheet draws with. If a part of the sheet has frames, the image is set to
 * the one with this index, or to the first one if there is none (and the answer is 0). */
s32 func_8004045C(SheetRef *sheet, s32 index, DrawnImage **image)
{
    s32 *id = sheet->parts;
    s32 count;
    BankPart *part;

    if (id != NULL) {
        count = *(u8 *)&id[-1];
        do {
            if (*id != -1) {
                part = (BankPart *)&D_8011DDB4[*id & 7]->entries[(*id >> 3) & 0x1FF];
                if (part->kind == PART_FRAMES) {
                    return ShowFrame(sheet, image, part, index);
                }
            }
            id++;
        } while (--count != 0);
    }
    *image = (DrawnImage *)sheet->id;
    return 1;
}
#endif

s32 func_800407A4(Object *owner, Attack *attack, Object *target)
{
    s32 other;

    switch (target->kind) {
    case OBJECT_WARRIOR: {
        WarriorData *data = target->data;

        if (data->mover.unk10 == 0 && data->mover.totals[10] == 0 && data->unk3F8 != 2 && data->unk3F8 != 3) {
            other = owner != target;
            if (!((attack->unk04 >> other) & 1) || (other == 1 && (data->flags & 0x40000))) {
                return ((attack->unk06 >> other) & 1) ? 1 : -1;
            }
        }
        return 0;
    }
    case OBJECT_PROJECTILE: {
        ProjectileData *data = target->data;
        Attack *shot = PROJECTILE_ATTACK(data);

        other = 0;
        if (owner->unk50 != data->owner->unk50
            || (owner != data->owner && (owner->unk50 != 1 || *(s32 *)&owner->unkB8 != *(s32 *)&data->owner->unkB8))) {
            other = 1;
        }
        if (attack->unk04 & (4 << other)) {
            return 0;
        }
        if (other != 1 && (attack->unk04 & 0x10) && attack == shot) {
            return 0;
        }
        if ((attack->unk06 & (4 << other)) && !shot->unk00_20) {
            return 1;
        }
        return -1;
    }
    case OBJECT_SUMMONED: {
        
        s32 result;

        target = func_80046A7C(target);
        if (target == NULL) {
            other = 2;
        } else {
            other = owner != target;
        }
        if (attack->unk04 & (0x20 << other)) {
            return 0;
        }
        result = -1;
        if (attack->unk06 & (0x20 << other)) {
            result = 1;
        }
        return result;
    }
    case 5:
        if (attack->unk04 & 0x100) {
            return 0;
        }
        return (attack->unk06 & 0x100) ? 1 : -1;
    }
    return 0;
}

s32 func_80040A04(Object *projectile, Object *target)
{
    ProjectileData *data = projectile->data;

    return func_800407A4(data->owner, PROJECTILE_ATTACK(data), target);
}

s32 func_80040A50(Object *projectile, Object *target)
{
    ProjectileData *data = projectile->data;
    s32 i = data->hitCount;

    while (i--) {
        if (projectile->unkA2 >= data->hitTimes[i] && data->hits[i] == target) {
            return 1;
        }
    }
    return 0;
}

s32 func_80040AC4(Object *projectile, Object *target, s32 when)
{
    s32 hit;
    ProjectileData *data;
    ProjectileData *first;

    if (target->kind == OBJECT_PROJECTILE && ((ProjectileData *)projectile->data)->owner == ((ProjectileData *)target->data)->owner) {
        return -2;
    }
    first = projectile->data;
    hit = func_800407A4(first->owner, PROJECTILE_ATTACK(first), target);
    if (hit != 0) {
        data = projectile->data;
        if (hit > 0 && (data->unk22 & 2)) {
            if (PROJECTILE_ATTACK(data)->unk0C != 0 || PROJECTILE_ATTACK(data)->unk00_3) {
                func_80043ABC(&data->slot, 1, projectile, target);
                if (data->slot.target != NULL) {
                    data->unk22 |= 4;
                }
            }
        }
        if (data->unk20 != 0) {
            return 0;
        }
        if (target->kind == OBJECT_WARRIOR || target->kind == OBJECT_SUMMONED) {
            if (func_8004349C(projectile, NULL) <= 0) {
                return -1;
            }
            if (!(s8)func_8004DEB4(((MoverData *)target->data)->contacts, projectile, ((ProjectileData *)projectile->data)->firedTime)) {
                return 0;
            }
        }
        return -1;
    }
    return 0;
}

static __inline__ s32 IsNewContact(ShotContact *contacts, Object *target, u32 fired)
{
    s32 i;

    for (i = 0; i < 8; i++, contacts++) {
        /* BUG: the time is that of the target both times, not that of the contact. */
        if (contacts->object == target && ((ProjectileData *)target->data)->firedTime == fired) {
            if (contacts->time != g_time) {
                return g_time >= contacts->until;
            }
            break;
        }
    }
    return 1;
}

static __inline__ s32 AddContact(ShotContact *contacts, Object *target)
{
    s32 i;

    if (!IsNewContact(contacts, target, ((ProjectileData *)target->data)->firedTime)) {
        return 0;
    }
    for (i = 0; i < 8; i++, contacts++) {
        if (contacts->until < g_time) {
            contacts->object = target;
            contacts->time = g_time;
            contacts->until = g_time + PROJECTILE_ATTACK((ProjectileData *)target->data)->unk32;
            break;
        }
    }
    return 1;
}

/* What a hit on a sound does: -1 stops the projectile. The match needs the 0 to go through kind. */
static __inline__ s32 KindResult(s8 kind)
{
    if (kind == 0x14) {
        return -1;
    }
    if (kind >= 0 && kind < 12) {
        return -1;
    }
    kind = 0;
    return kind;
}

#define PUSH_IF(attack, result, push)                                         \
    do {                                                                      \
        if ((attack)->unk00_19) {                                             \
            (result) = 0;                                                     \
            (push) = 1;                                                       \
        }                                                                     \
    } while (0)

s32 func_80040C5C(Object *projectile, Object *target, s32 when)
{
    if (when == -2) {
        return func_80040AC4(projectile, target, -2);
    }
    if (when == -1) {
        if (target->unk50 == 3 && ((ProjectileData *)projectile->data)->unk20 == 0) {
            return KindResult((s8)target->unk53);
        }
        return 0;
    }
    switch (target->unk50) {
    case 1:
    case 2:
        if (!(target->flags & 0x80) || !(projectile->flags & 0x800)) {
            s32 length;

            if (func_800437C4(projectile)) {
                func_80041238(projectile, target, (SVECTOR *)when);
            }
            length = VEC_LENGTH(&projectile->velocity);
            if (length != 0) {
                projectile->unkA2 -= FixedMul(projectile->unk7A << 4, 0x40000000 / length, 18);
                if (projectile->unkA2 < 0) {
                    projectile->unkA2 = 0;
                }
            }
        }
        return 0;
    case 3:
        when >>= 3;
        if (target->unk53 < 12) {
            func_8005A74C((SoundEmitter *)target, when);
            return 0;
        }
        return 1;
    case 0: {
        Object *other = target;
        ProjectileData *data = projectile->data;
        Attack *attack = PROJECTILE_ATTACK(data);
        s8 result = 1;
        s8 push = 0;

        if (other->kind == OBJECT_PROJECTILE) {
            Attack *shot = PROJECTILE_ATTACK((ProjectileData *)other->data);

            if ((*(s32 *)attack & 0x800000) && !(*(s32 *)shot & 0x104)) {
                result = 0;
                push = 1;
            } else {
                if (!attack->unk00_19) {
                    if ((*(s32 *)shot & 0x800000) && !(*(s32 *)attack & 0x104)) {
                        data->unkFC = 1;
                        goto hit;
                    }
                    if (!AddContact(data->contacts, other)) {
                        return 0;
                    }
                }
                result = 0;
            }
        } else if (other->kind == OBJECT_WARRIOR) {
            if (((WarriorData *)other->data)->flags & 0x40000) {
                if (attack->unk3A == 0 && attack->unk00_19) {
                    break;
                }
            } else {
                if (attack->damage == 0) {
                    break;
                }
                PUSH_IF(attack, result, push);
            }
        } else if (other->kind == OBJECT_SUMMONED) {
            PUSH_IF(attack, result, push);
        } else if (other->kind == 5) {
            result = 0;
            push = 1;
        }
hit:
        if (data->hitCount < 6) {
            Vec3 place;

            data->hits[data->hitCount] = target;
            data->hitTimes[data->hitCount] = when;
            if (push) {
                func_800490B0(other, when, &data->pushes[data->hitCount], &place);
            }
            data->hitCount++;
        }
        return -result;
    }
    }
    return 0;
}

void func_80041238(Object *projectile, Object *target, SVECTOR *direction)
{
    struct {
        s32 pad[4];
        RotMatrix saved;
    } s;

    gte_ReadRotMatrix(&s.saved);
    gte_SetRotMatrix(&target->rotation);
    gte_ldv0(direction);
    gte_rtv0();
    gte_stsv(((ProjectileData *)projectile->data)->unkF6);
    gte_SetRotMatrix(&s.saved);
    ((ProjectileData *)projectile->data)->unkFC = 1;
}

/* Turns a shot, or for 0 only the way that it moves in this frame, back from what it hit. */
void func_8004130C(Object *projectile, s8 bounce)
{
    ProjectileData *data = projectile->data;
    Attack *attack = PROJECTILE_ATTACK(data);
    Vec3 step; /* first how the surface lies */
    s32 angle; /* also the length of the velocity, before the turn is known */

    projectile->flags |= 0x20;
    step.x = ((ProjectileData *)projectile->data)->unkF6[0];
    step.y = ((ProjectileData *)projectile->data)->unkF6[1];
    step.z = ((ProjectileData *)projectile->data)->unkF6[2];
    angle = -(VEC_DOT(&projectile->velocity, &step) * 2);
    VEC_SCALE(&step, &step, angle, 12);
    if (bounce) {
        s32 rise = projectile->velocity.y;

        VEC_ADD(&projectile->velocity, &projectile->velocity, &step);
        if (((ProjectileData *)projectile->data)->unk22 & 1) {
            s32 speed = attack->unk14;

            angle = VEC_LENGTH_LONG(&projectile->velocity);
            if (speed < angle) {
                speed = FixedMul(speed, 0x40000000 / angle, 18);
                VEC_SCALE(&projectile->velocity, &projectile->velocity, speed, 12);
            }
        }
        if (rise < 0) {
            rise = -rise;
        }
        if (projectile->velocity.y < 0) {
            if (rise < -projectile->velocity.y) {
                projectile->velocity.y = -rise;
            }
        } else if (rise < projectile->velocity.y) {
            projectile->velocity.y = rise;
        }
        projectile->velocity.y = FixedMul(projectile->velocity.y, attack->bounce, 12);
        step = projectile->velocity;
    } else {
        VEC_ADD(&step, &projectile->velocity, &step);
        if (projectile->unkA2 > 0) {
            VEC_SCALE(&step, &step, 0x1000 - projectile->unkA2, 12);
        }
        projectile->unk40 = step;
    }
    angle = (s16)func_8005BD64(-step.z, -step.x);
    if (angle != 0x1000) {
        projectile->heading = angle;
    }
    angle = (s16)func_8005BE40(-step.y, VEC_LENGTH(&step));
    if (angle != 0x1000) {
        projectile->unkB8 = -angle & 0xFFF;
    }
    func_8009ED08(&projectile->rotation, !attack->unk00_18 ? -projectile->unkB8 : 0,
                  projectile->heading + 0x800);
    projectile->targetHeading = projectile->heading;
}

void func_800419E4(Weapon *weapon, s8 level)
{
    weapon->level = level;
}

void func_800419EC(Weapon *weapon, s16 damage)
{
    weapon->attacks[weapon->level].damage = damage;
}

void func_80041A0C(Weapon *weapon, s16 cost)
{
    weapon->attacks[weapon->level].cost = cost;
}

/* Sends a projectile off the way it is turned, and turns its model. */
void func_80041A2C(Object *object, Attack *attack)
{
    ProjectileData *data = object->data;
    s32 speed = !(data->unk22 & 8) ? attack->unk14 : attack->unk18;

    if (object->heading == 0x1000) {
        object->velocity.x = object->velocity.z = 0;
        object->velocity.y = FixedMul(speed, func_8005BC24(object->unkB8) >> 2, 12);
        func_8009EAA4(&object->rotation, !attack->unk00_18 ? -object->unkB8 : 0);
    } else if (!attack->unk00_5 && !(data->unk22 & 0x10)) {
        object->velocity.x = -FixedMul(speed, func_8005BC24(object->heading) >> 2, 12);
        object->velocity.z = -FixedMul(speed, func_8005BC24(0x400 - object->heading) >> 2, 12);
        func_8009ED08(&object->rotation, !attack->unk00_18 ? -object->unkB8 : 0,
                      object->heading + 0x800);
    } else {
        object->velocity.x = FixedMul(-FixedMul(speed, func_8005BC24(object->heading) >> 2, 12),
                                      func_8005BC24(0x400 - object->unkB8) >> 2, 12);
        object->velocity.y = FixedMul(speed, func_8005BC24(object->unkB8) >> 2, 12);
        object->velocity.z = FixedMul(-FixedMul(speed,
                                               func_8005BC24(0x400 - object->heading) >> 2, 12),
                                      func_8005BC24(0x400 - object->unkB8) >> 2, 12);
        func_8009ED08(&object->rotation, !attack->unk00_18 ? -object->unkB8 : 0,
                      object->heading + 0x800);
    }
}

void func_80041D00(Object *object, Attack *attack, s16 maxTurn)
{
    ProjectileData *data = object->data;
    Vec3 distance;
    s16 angle;

    if (data->unk22 & 4) {
        Object *target = data->slot.target;

        VEC_SUB(&distance, &object->position, &target->lastPosition);
        angle = func_8005BD64(distance.z, distance.x);
        if (angle != 0x1000) {
            object->heading = func_800524D0(angle, object->heading, maxTurn);
        }
        if (*(s32 *)attack & 0x28) {
            angle = func_8005BE40(-distance.y, VEC_LENGTH(&distance));
            if (angle != 0x1000) {
                object->unkB8 = func_800524D0(angle, object->unkB8, maxTurn);
            }
        }
    }
}

/* How many attacks a shot has left, in ProjectileData.unk1C. */
#define SET_SHOT_COUNT(projectile, count)                                                          \
    do {                                                                                           \
        ((ProjectileData *)(projectile)->data)->unk1C &= ~0x3F0;                                   \
        ((ProjectileData *)(projectile)->data)->unk1C |= (count) << 4;                             \
    } while (0)

/* Turns a shot a little to one side by chance. */
#define SCATTER_SHOT(projectile, attack)                                                           \
    do {                                                                                           \
        (projectile)->heading = ((projectile)->heading + ((attack)->scatter >> 1) -                \
                                 func_8005BAE0() % (attack)->scatter) &                            \
                                0xFFF;                                                             \
    } while (0)

/* The square root of a number that may be too large for a signed one. */
#define SQUARE_ROOT_LONG(value)                                               \
    ((value) < 0 ? SquareRoot12((u32)(value) >> 2) << 1 : SquareRoot12(value))

/* Points a shot the way it starts. */
void func_80041EF4(Object *projectile, Attack *attack)
{
    ProjectileData *data;
    Object *owner;
    Vec3 delta;
    s16 angle;

    projectile->heading = (projectile->heading + attack->turn) & 0xFFF;
    projectile->unkB8 = (projectile->unkB8 + attack->tilt) & 0xFFF;
    if (attack->maxTurn > 0) {
        func_80041D00(projectile, attack, attack->maxTurn);
    }
    data = projectile->data;
    owner = data->owner;
    if (owner != NULL && owner->unk50 == 1) {
        /* The match needs this loop: perhaps a macro. */
        do {
            delta.x = owner->rotation.m[0][1];
            delta.y = owner->rotation.m[1][1];
            delta.z = owner->rotation.m[2][1];
        } while (0);
        projectile->unkB8 = func_8005BE40(delta.y, 0x1000) & 0xFFF;
    } else {
        angle = attack->pitch;
        if (angle != 0) {
            if (angle < 0) {
                angle = -angle;
                if (angle != 0 && (data->unk22 & 4)) {
                    Object *target = data->slot.target;
                    s32 height;
                    s32 distance;

                    delta.x = target->position.x - projectile->position.x;
                    delta.y = target->position.y - projectile->position.y;
                    delta.z = target->position.z - projectile->position.z;
                    height = delta.y + (target->unk76 << 5);
                    delta.y = 0;
                    distance = VEC_LENGTH_LONG(&delta) >> 12;
                    height >>= 12;
                    if (height != 0 || distance != 0) {
                        s32 speed = attack->unk14;
                        s32 gravity = attack->gravity;
                        s32 square = distance * distance;
                        s32 b = (((gravity * height) >> 12) - ((speed * speed) >> 24)) * square;
                        s32 a = (gravity * square) >> 12;
                        s32 c;
                        s32 root;
                        s32 inverse;

                        a = a * a;
                        c = height * height + square;
                        root = (b >> 6) * (b >> 6) - (a >> 6) * (c >> 6);
                        /* The match needs this test of the sign, not a comparison. */
                        if (!(root & 0x80000000)) {
                            root = SQUARE_ROOT_LONG(root);
                            inverse = 0x40000000 / (c << 1);
                            angle = func_8005BED8(
                                SQUARE_ROOT_LONG(FixedMul(-b + root, inverse, 18)), speed);
                        }
                    }
                }
            }
            projectile->unkB8 = angle & 0xFFF;
        }
    }
    if (attack->scatter != 0) {
        /* Not SCATTER_SHOT: the match needs it without a loop. */
        projectile->heading =
            (projectile->heading + (attack->scatter >> 1) - func_8005BAE0() % attack->scatter) &
            0xFFF;
    }
    func_8009ED08(&projectile->rotation, !attack->unk00_18 ? -projectile->unkB8 : 0,
                  projectile->heading + 0x800);
}

/* Lets the player of its owner steer a shot. */
s8 func_800423F4(Object *projectile)
{
    ProjectileData *data = projectile->data;
    Vec3 push; /* first the shot, for the function of the character to replace */
    Attack *attack;
    s32 length;
    s16 pitch;
    s16 turn;

    push.x = (s32)projectile;
    if (D_800C9170[((WarriorData *)data->owner->data)->side->character](data->owner, 0xD,
                                                                        (s32)&push) == -1) {
        if (data->unk22 & 4) {
            func_80041D00(projectile, PROJECTILE_ATTACK((ProjectileData *)projectile->data),
                          0x1000);
            data->unk22 |= 1;
        }
        data->unk22 &= ~8;
        return 0;
    }
    attack = PROJECTILE_ATTACK((ProjectileData *)projectile->data);
    VEC_SCALE(&push, &push, attack->push, 12);
    VEC_ADD(&projectile->velocity, &projectile->velocity, &push);
    push.x = projectile->velocity.x;
    push.z = projectile->velocity.z;
    length = VEC_LENGTH(&push);
    if (attack->unk14 < length) {
        length = FixedMul(attack->unk14, 0x40000000 / length, 18);
        VEC_SCALE(&push, &push, length, 12);
        projectile->velocity.x = push.x;
        projectile->velocity.z = push.z;
        length = attack->unk14;
    }
    pitch = (u16)projectile->unkB8;
    func_80041D00(projectile, attack, 0x400);
    projectile->heading = func_8005BD64(-projectile->velocity.z, -projectile->velocity.x);
    turn = (pitch - projectile->unkB8) & 0xFFF;
    if (turn != 0) {
        if (turn <= 0x800) {
            projectile->velocity.y -= attack->push;
            pitch =
                func_8005BE40(projectile->velocity.y, VEC_LENGTH(&projectile->velocity)) & 0xFFF;
            if (((pitch - projectile->unkB8) & 0xFFF) > 0x800) {
                s32 inverse = 0x40000000 / (func_8005BC24(0x400 - projectile->unkB8) >> 2);

                projectile->velocity.y = FixedMul(
                    FixedMul(func_8005BC24(projectile->unkB8) >> 2, length, 12), inverse, 18);
            } else {
                projectile->unkB8 = pitch;
            }
        } else {
            projectile->velocity.y += attack->push;
            pitch =
                func_8005BE40(projectile->velocity.y, VEC_LENGTH(&projectile->velocity)) & 0xFFF;
            if (((pitch - projectile->unkB8) & 0xFFF) > 0x800) {
                projectile->unkB8 = pitch;
            } else {
                s32 inverse = 0x40000000 / (func_8005BC24(0x400 - projectile->unkB8) >> 2);

                projectile->velocity.y = FixedMul(
                    FixedMul(func_8005BC24(projectile->unkB8) >> 2, length, 12), inverse, 18);
            }
        }
    }
    return 1;
}

/* Moves the timing and the way of a shot on by one frame. */
void func_80042B1C(Object *projectile)
{
    ProjectileData *data;
    Weapon *weapon;
    Attack *attack;
    s8 straight = 0;

    ((ProjectileData *)projectile->data)->hitCount = 0;
    weapon = ((ProjectileData *)projectile->data)->slot.weapon;
    attack = PROJECTILE_ATTACK((ProjectileData *)projectile->data);
    data = projectile->data;
    if (attack->unk00_6 && data->unkFC != 0) {
        data->unkFC = 0;
        func_8004130C(projectile, 1);
        straight = 1;
        data->unk22 &= ~0x11;
    } else if (!(projectile->flags & 4)) {
        s32 count = (((ProjectileData *)projectile->data)->unk1C & 0x3F0) >> 4;

        if (count != 0) {
            count--;
            if (count == 0) {
                /* The same variable is now the attack that comes next, and below its count. */
                count = ((ProjectileData *)projectile->data)->unk1C & 0xF;

                if (weapon->chances[count] != 0 || weapon->chances[++count] != 0) {
                    s32 chance = (func_8005BAE0() & 0x7F) + 1;

                    for (count = 0; count < 7; count++) {
                        if (weapon->chances[count] >= chance) {
                            break;
                        }
                    }
                }
                ((ProjectileData *)projectile->data)->unk1C &= ~0xF;
                attack = &weapon->attacks[count];
                ((ProjectileData *)projectile->data)->unk1C |= count;
                if (attack->spread != 0) {
                    count = attack->minCount + func_8005BAE0() % attack->spread + 1;
                } else {
                    count = attack->minCount;
                }
                if (attack->scatter != 0) {
                    SCATTER_SHOT(projectile, attack);
                }
                data->unk22 |= 0x11;
            }
            SET_SHOT_COUNT(projectile, count);
        }
        if (attack->unk00_2) {
            if (attack->unk42 != 0 && (data->unk22 & 4) && data->owner != NULL &&
                data->owner->unk50 == 0 && (data->owner->flags & 0x10)) {
                Vec3 delta;

                VEC_SUB(&delta, &data->owner->position, &data->slot.target->position);
                data->owner->targetHeading = func_8005BD64(delta.z, delta.x);
            }
        } else {
            straight = (data->unk22 & 0x11) == 0;
            if ((data->unk22 & 0x19) != 8 || !func_800423F4(projectile)) {
                if (attack->unk0C != 0 && (data->unk22 & 4)) {
                    func_80041D00(projectile, attack, attack->unk0C);
                    data->unk22 |= 1;
                }
                if (data->unk22 & 0x11) {
                    func_80041A2C(projectile, attack);
                    data->unk22 &= ~0x11;
                }
            }
        }
    }
    if (straight && attack->unk00_4) {
        s32 pitch;

        projectile->velocity.y -= attack->gravity;
        pitch = (s16)func_8005BE40(-projectile->velocity.y, VEC_LENGTH(&projectile->velocity));
        if (pitch != 0x1000) {
            projectile->unkB8 = -pitch & 0xFFF;
        }
        func_8009ED08(&projectile->rotation, !attack->unk00_18 ? -projectile->unkB8 : 0,
                      projectile->heading + 0x800);
    }
    projectile->targetHeading = projectile->heading;
    ((ProjectileData *)projectile->data)->unkFE = ((ProjectileData *)projectile->data)->unk100;
    if (*(s32 *)attack & 0x20000 || ((*(s32 *)attack & 0x10000) && !(data->unk22 & 4))) {
        data->slot.unk06 = 0;
        func_800438DC(&data->slot, 1, -1);
        data->unk22 = (data->unk22 | 2) & ~4;
    }
}

Weapon *func_800430F4(s32 side, s32 kind)
{
    Weapon *weapon;
    Object *object;
    s32 i;

    if (func_8009CEB8(D_800DE91C) <= 0) {
        D_800DE91C += 2;
        return NULL;
    }
    weapon = (Weapon *)(D_800DE944 + func_8009CED0(D_800DE91C));
    if (func_8009CEB8(D_800DE91C + 1) > 0) {
        weapon->sounds = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C + 1)));
    } else {
        weapon->sounds = NULL;
    }
    weapon->unk05 = kind;
    weapon->side = side;
    D_800DE91C += 2;
    for (i = 0; i < 4; i++) {
        if (weapon->models[i] != NULL) {
            object = func_8009CBC0();
            if (object != NULL) {
                if (object->unkC8 != NULL) {
                    object->unkC8->unk5C = weapon->unk10;
                    object->unkC8->unk5E = weapon->unk12;
                    object->unkC8->unk54.word = D_8011D62C[weapon->sheet].id;
                }
                ((ProjectileData *)object->data)->slot.weapon = weapon;
                if (i == 3) {
                    object->flags |= 0x2000000;
                }
            }
            weapon->models[i] = object;
        }
    }
    for (i = 0; i < 3; i++) {
        if ((weapon->unk00 >> i) & 1) {
            weapon->parts[i] = func_80048090(side, (s32)weapon->parts[i]);
        } else if (weapon->unk00 & (8 << i)) {
            weapon->parts[i] = func_800430F4(side, (s32)weapon->parts[i]);
        }
    }
    return weapon;
}

void func_8004330C(Weapon *weapon)
{
    s32 i;

    if (weapon == NULL) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (weapon->parts[i] != NULL) {
            if ((weapon->unk00 >> i) & 1) {
                func_8004822C(weapon->parts[i]);
            } else {
                func_8004330C(weapon->parts[i]);
            }
        }
    }
    func_8009D514(weapon->sounds);
}

void func_800433AC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (D_800DE904->unk64[i].kind != 0) {
            D_800DE904->unk64[i].weapon = func_800430F4(-1, --D_800DE904->unk64[i].kind);
        }
    }
}

u8 func_80043434(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->slot.weapon->unk05;
}

s32 func_80043450(Weapon *weapon)
{
    return weapon->unk40;
}

s32 func_8004345C(Weapon *weapon)
{
    return WEAPON_ATTACK(weapon)->kind;
}

Object *func_80043488(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->owner;
}

s32 func_8004349C(Object *projectile, s32 *kind)
{
    ProjectileData *data = projectile->data;
    Attack *attack = PROJECTILE_ATTACK(data);

    if (kind != NULL) {
        *kind = attack->kind;
    }
    return attack->damage;
}

s32 func_800434E8(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->slot.weapon->unk0E;
}

s32 func_80043504(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->firedTime;
}

u16 func_80043518(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk32;
}

__inline__ s32 func_80043548(Weapon *weapon)
{
    s32 i;

    if (weapon->unk0A > 0 && weapon->unk09 >= weapon->unk0A) {
        return 0x1400;
    }
    for (i = 0; i < 3; i++) {
        if (((weapon->unk00 >> i) & 1) && func_80046ABC((Summon *)weapon->parts[i])) {
            return 0x1400;
        }
    }
    return weapon->attacks[weapon->level].cost;
}

Weapon *func_80043604(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return data->slot.weapon;
}

s32 func_80043618(Object *object, Weapon *weapon)
{
    Attack *attack = WEAPON_ATTACK(weapon);

    if (attack->unk00_7) {
        return !(object->flags & 0x20);
    }
    if (attack->unk2E != 0) {
        return (object->flags & 0x20)
               && object->position.y - object->unkC8->position.y >= attack->unk2E << 12;
    }
    return 1;
}

s32 func_800436B0(Weapon *weapon)
{
    return WEAPON_ATTACK(weapon)->unk00_3;
}

s32 func_800436DC(Weapon *weapon)
{
    return WEAPON_ATTACK(weapon)->unk00_3 || WEAPON_ATTACK(weapon)->unk00_30;
}

__inline__ s32 func_8004370C(Weapon *weapon)
{
    Attack *attack = &weapon->attacks[weapon->level];

    if (weapon->unk40 == 0 && attack->unk14 != 0) {
        return 1000 << 12;
    }
    return attack->unk14 * weapon->unk40;
}

s32 func_80043764(Weapon *weapon)
{
    return weapon->attacks[weapon->level].unk14;
}

s32 func_80043788(Object *projectile)
{
    Attack *attack = PROJECTILE_ATTACK((ProjectileData *)projectile->data);

    return (attack->unk22 << 16) | (u16)attack->unk20;
}

s32 func_800437C4(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk00_6;
}

s32 func_800437FC(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk00_21;
}

s32 func_80043834(Object *projectile)
{
    ProjectileData *data = projectile->data;

    return PROJECTILE_ATTACK(data)->unk00_22;
}

s32 func_8004386C(Object *object)
{
    if (object->kind == OBJECT_PROJECTILE) {
        ProjectileData *data = object->data;
        Attack *attack = PROJECTILE_ATTACK(data);

        if (attack->unk00_7 && attack->unk14 == 0) {
            return attack->kind;
        }
    }
    return -1;
}

void func_800438DC(WeaponSlot *slots, s32 count, u32 energy)
{
    do {
        if (slots->unk06 != 0) {
            slots->unk06--;
        }
        slots->target = NULL;
        if (slots->weapon == NULL
            || (slots->key == 0 && (slots->unk06 != 0 || energy < func_80043548(slots->weapon)))) {
            slots->unk10 = slots->unk14 = -1;
        } else {
            slots->unk14 = func_8004370C(slots->weapon);
            if (slots->unk14 == 0) {
                slots->unk14 = 0x19000;
            } else {
                slots->unk14 += 0xA000;
            }
            slots->unk10 = slots->unk14;
        }
        slots++;
    } while (--count != 0);
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80040340", func_80043ABC);
#else
/* What is left: the address of the rotation is set in the delay slot of the test of pitch, here one
 * place later. The branch goes to the top of a loop in the original. The code is exact when the test
 * jumps to a label inside a do-while around the second TRANSPOSE, which is no likely source. */
void func_80043ABC(WeaponSlot *slots, s32 count, Object *object, Object *target)
{
    Vec3 delta;
    RotMatrix inverse;
    VECTOR local;
    RotMatrix saved;
    Attack *attack;
    Object *owner;
    Attack *other;

    if (object->unk50 != 1 && object->kind == OBJECT_PROJECTILE) {
        owner = ((ProjectileData *)object->data)->owner;
    } else {
        owner = object;
    }
    do {
        if (slots->weapon != NULL) {
            attack = WEAPON_ATTACK(slots->weapon);
        }
        if (slots->unk14 != -1 &&
            (target->kind != OBJECT_PROJECTILE || slots->target == NULL ||
             (slots->target->kind == OBJECT_PROJECTILE &&
              (!attack->unk00_7 || attack->unk14 != 0 ||
               (other = PROJECTILE_ATTACK((ProjectileData *)target->data),
                other->unk00_7 && other->unk14 == 0)))) &&
            func_800407A4(owner, attack, target) > 0) {
            u32 length;
            s32 range;

            if (slots->unk08 == NULL) {
                delta.x = target->lastPosition.x - object->lastPosition.x;
                delta.y = target->lastPosition.y - object->lastPosition.y;
                delta.z = target->lastPosition.z - object->lastPosition.z;
            } else {
                delta.x = target->lastPosition.x - slots->unk08->position.x;
                delta.y = target->lastPosition.y - slots->unk08->position.y;
                delta.z = target->lastPosition.z - slots->unk08->position.z;
            }
            if (slots->target == NULL || (slots->target->kind == OBJECT_PROJECTILE &&
                                          (target->kind != OBJECT_PROJECTILE ||
                                           (attack->unk00_7 && attack->unk14 == 0 &&
                                            (!other->unk00_7 || other->unk14 != 0))))) {
                range = slots->unk14;
            } else {
                range = slots->unk10;
            }
            length = VEC_DOT(&delta, &delta);
            if (length < (u32)FixedMul(range, range, 12)) {
                s16 maxTurn;
                s16 maxTilt;
                s16 turn;
                s16 tilt;
                s16 angle;

                maxTurn = 0x1000;
                if (attack->unk0C != 0) {
                    maxTilt = 0x1000;
                } else {
                    maxTilt = attack->maxTurn;
                    if (maxTilt < 0) {
                        maxTilt = -maxTilt;
                    }
                    maxTurn = maxTilt + attack->scatter;
                    if (maxTurn > 0x1000) {
                        maxTurn = 0x1000;
                    }
                }
                turn = attack->turn;
                tilt = attack->tilt;
                if (slots->key == 0) {
                    if (attack->pitch > 0) {
                        func_8009E638(&inverse, &object->rotation, -attack->pitch);
                        TRANSPOSE_MATRIX(&inverse, &inverse);
                    } else {
                        TRANSPOSE_MATRIX(&object->rotation, &inverse);
                    }
                } else {
                    ObjectChannel *channel = &object->channels[slots->key - 1];

                    gte_MulMatrix0(&channel->node->rotation, &channel->rotation, &inverse);
                    TRANSPOSE_MATRIX(&inverse, &inverse);
                    maxTurn += channel->maxTurn;
                    maxTilt += channel->maxTilt;
                    turn += channel->turn;
                    tilt += channel->tilt;
                }
                ROTATE_VECTOR(&inverse, &delta, &local, &saved);
                turn = (turn + func_8005BD64(local.vz, local.vx)) & 0xFFF;
                if ((s16)func_800524D0(turn, 0, maxTurn) == turn) {
                    length =
                        (s32)length < 0 ? SquareRoot12(length >> 2) << 1 : SquareRoot12(length);
                    tilt = (tilt + func_8005BE40(-local.vy, length)) & 0xFFF;
                    if ((s16)func_800524D0(tilt, 0, maxTilt) == tilt) {
                        if (turn < 0) {
                            tilt = (0x800 - tilt) & 0xFFF;
                            if ((s16)func_800524D0(tilt, 0, maxTilt) != tilt) {
                                goto next;
                            }
                        }
                        slots->unk10 = length;
                        slots->target = target;
                    }
                }
            }
        }
next:
        slots++;
    } while (--count != 0);
}
#endif

s32 func_80044278(WeaponSlot *slot, s32 count, s32 key, Object **target)
{
    if (key != 0) {
        do {
            if (slot->key == key) {
                Object *found = slot->target;

                *target = found;
                if (found == NULL || found->nodeFlags & 0x21) {
                    *target = NULL;
                }
                break;
            }
            slot++;
            if (--count == 0) {
                key = 0;
                break;
            }
        } while (1);
    }
    return key;
}

void func_800442D8(Object *object, Weapon *weapon)
{
    PlayFirstWeaponSound(object, weapon);
}

void func_800443A4(Object *object, Weapon *weapon)
{
    PlayWeaponSound(object, weapon, 2);
}

static __inline__ void SetShotLevel(Object *projectile, s8 level)
{
    ((ProjectileData *)projectile->data)->unk1C |= level;
}

/* Makes a clone of the model of a weapon into a projectile that has just been fired. */
void func_800444A0(Object *projectile, Weapon *weapon)
{
    ProjectileData *data = projectile->data;
    Attack *attack;
    s32 count;
    s32 ahead;

    ((ProjectileData *)projectile->data)->unk1C &= ~0xF;
    SetShotLevel(projectile, weapon->level);
    attack = WEAPON_ATTACK(weapon);
    count = attack->minCount;
    if (count != 0 || attack->spread != 0) {
        if (attack->spread != 0) {
            count += 1 + func_8005BAE0() % attack->spread;
        }
    }
    SET_SHOT_COUNT(projectile, count);
    if (data->slot.unk08 != 0) {
        projectile->position = ((Object *)data->slot.unk08)->position;
    }
    projectile->kind = OBJECT_PROJECTILE;
    projectile->targetHeading = projectile->heading;
    projectile->timer = weapon->unk40;
    ((ProjectileData *)projectile->data)->hitCount = 0;
    ((ProjectileData *)projectile->data)->unk100 = attack->unk3A;
    ((ProjectileData *)projectile->data)->unkFE = attack->unk3A;
    ((ProjectileData *)projectile->data)->firedTime = g_time;
    projectile->lastPosition = projectile->position;
    projectile->unk74 = projectile->unk76 = projectile->unk78 = projectile->unk7A = 0x180;
    data->unkFC = 0;
    projectile->unkA2 = 0x1000;
    projectile->unk90 = 3;
    projectile->flags |= 0xA00;
    if (attack->unk14 != 0) {
        data->unk22 |= 0x11;
    }
    if (attack->unk00_3) {
        Object *owner = data->owner;

        if (owner != NULL && owner->unk50 == 0 && (owner->flags & 0x10)) {
            data->unk22 |= 8;
        }
    }
    if (attack->unk04 & 0x200) {
        projectile->flags = (projectile->flags & ~0x200) | 0x400;
    }
    if (weapon->unk0C != 0) {
        data->unk1E = 1;
    }
    data->unk20 = attack->unk33;
    data->unk21 = 0;
    projectile->ground = NULL;
    projectile->velocity.x = projectile->velocity.y = projectile->velocity.z = 0;
    projectile->position.y += weapon->unk16 << 5;
    ahead = weapon->unk14 << 5;
    if (ahead != 0) {
        projectile->position.x -= FixedMul(func_8005BC24(projectile->heading) >> 2, ahead, 12);
        projectile->position.z -=
            FixedMul(func_8005BC24(0x400 - projectile->heading) >> 2, ahead, 12);
    }
    if (attack->unk00_30) {
        data->voice = func_8005CF68(weapon->sounds, 0, -1, -1);
    }
    func_80041EF4(projectile, attack);
}

Object *func_80044830(Weapon *weapon, Object *from, Object *owner, s32 index)
{
    Object *object = func_800518CC(weapon->models[index]);

    if (object != NULL) {
        object->unkC2 = index;
        ((ProjectileData *)object->data)->owner = owner;
        object->timer = 0;
        object->unk90 = 0;
        object->kind = 0;
        object->unk91 = 6;
        if (owner->unk50 == 0) {
            object->flags |= owner->flags & 0x8000;
        }
        object->flags |= 0x20;
        if (index != 2) {
            object->flags |= 0x800500;
        } else {
            ((ProjectileData *)object->data)->unk22 = 0;
            if (object->unkC8 != NULL) {
                object->unkC8->flags &= ~NODE_HIDDEN;
            }
        }
        if (from != NULL) {
            object->position = from->position;
            object->unkB8 = 0;
            if (from->unk50 == 1) {
                Vec3 direction;

                object->ground = NULL;
                object->groundIndex = -1;
                /* The match needs this loop: perhaps a macro. */
                do {
                    direction.x = from->rotation.m[0][1];
                    direction.y = from->rotation.m[1][1];
                    direction.z = from->rotation.m[2][1];
                } while (0);
                object->heading = func_8005BC74(-direction.z, -direction.x);
            } else {
                object->ground = from->ground;
                object->groundIndex = from->groundIndex;
                object->heading = from->heading;
            }
        }
    }
    return object;
}
