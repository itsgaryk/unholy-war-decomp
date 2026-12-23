#include "common.h"
#include "gte.h"
#include "u_80021CC8.h"
#include "u_80022C9C.h"
#include "u_8002B57C.h"
#include "u_800539F8.h"
#include "u_8009D838.h"

s32 D_800DE718; /* how many edges the way has that func_80024D58 follows */
s32 D_800DE714; /* how long the way is that func_80025B78 found */

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_80022C9C);

/* What the character functions answer to event 0x12, 0 for anything without them. */
#define GET_ANSWER(object, answer)                                                       \
    if (!((object)->flags & 0x10)) {                                                     \
        (answer) = 0;                                                                    \
    } else {                                                                             \
        D_800C9170[((WarriorData *)(object)->data)->side->character](object, 0x12,       \
                                                                     (s32)&(answer));    \
    }

/* Whether an object can get to another one, or to a sector. */
s32 func_80024AB8(Object *object, Object *other, s32 targetSector)
{
    s32 answer;
    s32 otherAnswer;
    s32 sector;
    u16 link;

    if (other == NULL) {
        return 0;
    }
    if (object->ground == NULL) {
        return 0;
    }
    sector = OBJECT_SECTOR(object);
    if (sector < 0) {
        return 0;
    }
    if (targetSector < 0) {
        if (other->unk50 != 0) {
            return 0;
        }
        if (other->ground == NULL) {
            return 0;
        }
        targetSector = OBJECT_SECTOR(other);
        if (targetSector < 0) {
            return 0;
        }
    }
    GET_ANSWER(object, answer)
    link = D_800DE988->level->sectors[sector].links[targetSector][answer >> 1];
    if (link != 0) {
        if (link & 0xBFFF) {
            return 1;
        }
        if (!(object->flags & 0x10)) {
            return 1;
        }
        if (((WarriorData *)object->data)->entry.unk06 == 0) {
            return 1;
        }
    }
    if (other->unk50 == 0 && (other->flags & 0x10)) {
        D_800C9170[((WarriorData *)other->data)->side->character](other, 0x12, (s32)&otherAnswer);
        if (otherAnswer != -1) {
            return -1;
        }
    }
    return 0;
}

/* The place of a corner of the ground of a sector. The loops keep the parts apart, which is needed
 * to match. */
#define GET_CORNER(to, sector, index)                                       \
    do {                                                                    \
        if (!((sector)->ground->flags & 0x12)) {                            \
            (to).x = (sector)->ground->vertices[index].x << 5;              \
            (to).y = (sector)->ground->vertices[index].y << 5;              \
            (to).z = (sector)->ground->vertices[index].z << 5;              \
        } else {                                                            \
            do {                                                            \
                gte_ReadRotMatrix(&saved);                                  \
                gte_SetRotMatrix(&(sector)->ground->rotation);              \
                gte_ldv0(&(sector)->ground->vertices[index]);               \
                gte_rtv0();                                                 \
                gte_stlvl(&(to));                                           \
                gte_SetRotMatrix(&saved);                                   \
            } while (0);                                                    \
            do {                                                            \
                (to).x <<= 5;                                               \
                (to).y <<= 5;                                               \
                (to).z <<= 5;                                               \
            } while (0);                                                    \
        }                                                                   \
    } while (0);                                                            \
    (to).x += (sector)->ground->position.x;                                 \
    (to).y += (sector)->ground->position.y;                                 \
    (to).z += (sector)->ground->position.z

#define IS_ZERO_XZ(v) ((v)->x == 0 && (v)->z == 0)

/* Finds a way in a straight line to a place in another sector, through passages that each pass it.
 * Returns its length and puts it into D_800DE9D0, or 0 when that isn't asked for (trace). Returns
 * -1 if there is none. Calls itself for the next sector. */
s32 func_80024D58(Vec3 *from, s32 fromSector, Vec3 *to, s32 toSector, s32 answer, s8 trace)
{
    Vec3 move;
    Vec3 delta;
    Vec3 left;
    Vec3 right;
    Vec3 backLeft;
    Vec3 backRight;
    RotMatrix saved;
    PathTracer tracer;
    Vec3 unused[2]; /* needed to match: takes room on the stack, purpose unknown */
    Sector *sector;
    Sector *other;
    Passage *passage;
    Passage *back;
    s32 depth;
    s32 level;
    s32 bonus;
    s32 next;
    s32 side;
    s32 otherSide;
    s32 distance;
    s32 i;
    u16 mask;

    VEC_SUB_PLAIN(&move, to, from);
    D_800DF010[D_800DE718].sector = fromSector;
    if (fromSector != toSector) {
        depth = D_800DE718;
        level = answer;
        D_800DF010[depth].left = &left;
        D_800DF010[depth].right = &right;
        sector = &D_800DE988->level->sectors[fromSector];
        sector->visited = 1;
        if (level >= 0) {
            if (level < 6) {
                bonus = (s8)sector->flags >> 3;
                level += bonus;
                if (level < answer) {
                    if (level > 0) {
                        level = answer;
                    } else {
                        level = 0;
                    }
                } else if (level >= 7) {
                    if (bonus < 7 || depth == 0) {
                        level = 6;
                    } else {
                        level = answer;
                    }
                }
            }
        }
        level >>= 1;
        passage = &sector->passages[sector->passageCount - 1];
        mask = 1 << (sector->passageCount - 1);
        do {
            if (sector->links[toSector][answer >> 1] & mask) {
                GET_CORNER(left, sector, passage->left);
                VEC_SUB_PLAIN(&delta, &left, from);
                side = CROSS_XZ(&delta, &move);
                if (side != 0 || !IS_ZERO_XZ(&delta)) {
                    GET_CORNER(right, sector, passage->right);
                    VEC_SUB_PLAIN(&delta, &right, from);
                    otherSide = CROSS_XZ(&move, &delta);
                    if ((otherSide != 0 || !IS_ZERO_XZ(&delta)) && (side > 0 || otherSide > 0)) {
                        continue;
                    }
                }
                for (i = 0; i <= level; i++) {
                    next = passage->sectors[i];
                    if (next == 0xFF) {
                        continue;
                    }
                    other = &D_800DE988->level->sectors[next];
                    if (other->visited) {
                        continue;
                    }
                    back = &other->passages[passage->others[i] >> 2];
                    D_800DF010[D_800DE718].kind = i != 0 ? i : -(passage->others[0] & 3);
                    D_800DF010[D_800DE718].passage = passage;
                    if (sector->unk00 != other->unk00 || passage->left != back->right ||
                        passage->right != back->left) {
                        GET_CORNER(backLeft, other, back->right);
                        VEC_SUB_PLAIN(&delta, &backLeft, from);
                        side = CROSS_XZ(&delta, &move);
                        if (side != 0 || !IS_ZERO_XZ(&delta)) {
                            GET_CORNER(backRight, other, back->left);
                            VEC_SUB_PLAIN(&delta, &backRight, from);
                            otherSide = CROSS_XZ(&move, &delta);
                            if ((otherSide != 0 || !IS_ZERO_XZ(&delta)) &&
                                (side > 0 || otherSide > 0)) {
                                continue;
                            }
                        }
                        D_800DF010[D_800DE718].back = NULL;
                        D_800DE718++;
                        D_800DF010[D_800DE718].sector = next;
                        D_800DF010[D_800DE718].kind = -D_800DF010[D_800DE718 - 1].kind;
                        D_800DF010[D_800DE718].left = &backLeft;
                        D_800DF010[D_800DE718].passage = NULL;
                        D_800DF010[D_800DE718].right = &backRight;
                    }
                    D_800DF010[D_800DE718].back = back;
                    D_800DE718++;
                    side = func_80024D58(from, next, to, toSector, answer, trace);
                    D_800DE718 = depth;
                    if (side >= 0) {
                        sector->visited = 0;
                        return side;
                    }
                }
            }
        } while (mask >>= 1, passage-- != sector->passages);
        sector->visited = 0;
        return -1;
    }
    if (trace) {
        D_800DF010[D_800DE718].left = D_800DF010[D_800DE718].right = to;
        D_800DF010[D_800DE718].passage = D_800DF010[D_800DE718].back = NULL;
        D_800DF010[D_800DE718].kind = 0;
        tracer.step = tracer.count = 0;
        tracer.position = *from;
        tracer.length = 0;
        func_800221E0(&tracer, D_800DE718, &move, STEP_REPEAT);
        D_800DE9D0[0].count = tracer.count;
        return tracer.length;
    }
    return 0;
}

#define NODE(index) (&level->nodes[index])

/* A corner can be passed if the way turns around it: to the side that it is on. */
#define IS_TURN(cross, node) \
    ((cross) == 0 || (side = (node)->count, (cross) >= 0 ? side == 1 : side == 0))

/* Finds the shortest way to a place in another sector, over the ways that the level has between
 * the two. Returns 1 if there is one; the count of D_800DE9D0 is 0 if it is too long. */
s32 func_80025B78(PathSearch *search, s32 fromSector, s32 answer, s32 toSector, Vec3 *to)
{
    Vec3 ahead;
    Vec3 back;
    Level *level;
    s32 distance = func_80024D58(&search->from, fromSector, to, toSector, answer, 1);
    u16 *route;
    u16 *bestFirst;
    u16 *bestLast;
    u16 *start;
    u16 *end; /* then goes back through the way */
    u16 *first;
    u16 *last;
    u16 *node;
    s32 id;
    s32 length; /* first the side that a way turns to, less than 0 for one of the two */
    s32 side;
    s32 i;

    if (distance >= 0) {
        if ((u32)distance < search->distance) {
            i = D_800DE9D0[0].count;
            if (i != 0 && search->steps != NULL) {
                func_80098FE8((u8 *)search->steps, (u8 *)D_800DE9D0, i * sizeof(PathStep));
            }
            D_800DE714 = distance;
        } else {
            D_800DE9D0[0].count = 0;
        }
        return 1;
    }
    id = D_800DE988->level->sectors[fromSector].routes[toSector][answer >> 1];
    if (id == 0xFFFF) {
        return 0;
    }
    level = D_800DE988->level;
    distance = 0x7FFFF000;
    route = level->routes[id];
    i = *route++;
    do {
        start = level->ways[*route];
        end = start + *start;
        start++;
        first = NULL;
        node = start;
        do {
            VEC_SUB_PLAIN(&ahead, node != end ? &NODE(node[1])->position : to,
                          &NODE(*node)->position);
            VEC_SUB_PLAIN(&back, &search->from, &NODE(*node)->position);
            length = CROSS_XZ(&back, &ahead);
            if (IS_TURN(length, NODE(*node)) &&
                func_80024D58(&search->from, fromSector, &NODE(*node)->position,
                              NODE(*node)->sector, answer, 0) >= 0) {
                first = node;
            }
        } while (node++ != end);
        last = NULL;
        if (first != NULL) {
            do {
                VEC_SUB_PLAIN(&ahead, to, &NODE(*end)->position);
                VEC_SUB_PLAIN(&back, end == start ? &search->from : &NODE(end[-1])->position,
                        &NODE(*end)->position);
                length = CROSS_XZ(&back, &ahead);
                if (IS_TURN(length, NODE(*end)) &&
                    func_80024D58(&NODE(*end)->position, NODE(*end)->sector, to, toSector, answer,
                                  0) >= 0) {
                    last = end;
                }
            } while (end-- != first);
            if (last != NULL) {
                VEC_SUB_PLAIN(&back, &search->from, &NODE(*first)->position);
                length = LENGTH_XZ(&back);
                VEC_SUB_PLAIN(&back, to, &NODE(*last)->position);
                length += LENGTH_XZ(&back);
                end = last;
                while (end-- != first) {
                    VEC_SUB_PLAIN(&back, &NODE(end[1])->position, &NODE(*end)->position);
                    length += LENGTH_XZ(&back);
                }
                if (length < distance) {
                    distance = length > 0x1000 ? length - 0x1000 : 0;
                    bestFirst = first;
                    bestLast = last;
                }
            }
        }
        route++;
    } while (--i != 0);
    if (distance < 0x7FFFF000) {
        if (search->distance < (u32)distance) {
            D_800DE9D0[0].count = 0;
            return 1;
        }
        if (func_80024D58(&search->from, fromSector, &NODE(*bestFirst)->position,
                          NODE(*bestFirst)->sector, answer, 1) >= 0) {
            i = D_800DE9D0[0].count;
            if (i != 0) {
                if (search->steps != NULL) {
                    i--;
                    do {
                        D_800DE9D0[i++] = *NODE(*bestFirst);
                    } while (bestFirst++ != bestLast);
                    D_800DE9D0[i].position = *to;
                    D_800DE9D0[i].flags = STEP_REPEAT;
                    D_800DE9D0[i].sector = toSector;
                    i++;
                    D_800DE9D0[0].count = i;
                    func_80098FE8((u8 *)search->steps, (u8 *)D_800DE9D0, i * sizeof(PathStep));
                }
                D_800DE714 = distance;
                return 1;
            }
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_8002669C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_80028B50);

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Whether the way from one object to another one is free for a shot. */
s8 func_8002A2D0(Object *object, Object *target)
{
    Vec3 from;
    Vec3 to;
    s32 sector;
    s32 targetSector;
    s32 deltaX;
    s32 deltaY;
    s32 deltaZ;
    s32 distance; /* along x, and then whether it is further along z */
    s32 alongZ;
    s32 rise;
    PathStep *step;

    if (object->ground == NULL) {
        return 0;
    }
    sector = OBJECT_SECTOR(object);
    if (sector < 0) {
        return 0;
    }
    if (target == NULL) {
        return 0;
    }
    if (target->ground == NULL) {
        return 0;
    }
    targetSector = OBJECT_SECTOR(target);
    if (targetSector < 0) {
        return 0;
    }
    if (func_80024D58(&object->position, sector, &target->position, targetSector, 6, 1) < 0) {
        return 0;
    }
    if (D_800DE9D0[0].count == 0) {
        return 0;
    }
    step = D_800DE9D0;
    func_80028B50(object, step, sector, 6);
    if (D_800DE9D0[0].flags & 7) {
        return 0;
    }
    from = object->position;
    if (object->flags & 0x10) {
        from.y += (object->unk76 + (object->unk76 >> 1)) << 5;
    }
    from.y -= 0x1800;
    to = target->position;
    if (target->unk92 != OBJECT_PROJECTILE) {
        to.y += target->unk76 << 5;
    }
    deltaX = to.x - from.x;
    to.y -= 0x1800;
    distance = ABS(deltaX);
    deltaY = to.y - from.y;
    deltaZ = to.z - from.z;
    distance = deltaZ < 0 ? distance < -deltaZ : distance < deltaZ;
    do {
        if (step->flags & 7) {
            goto blocked;
        }
        if (step->flags & 0x40) {
            if (!distance) {
                s32 scale = 0x40000000 / deltaX;

                rise = FixedMul(FixedMul(step->position.x - from.x, deltaY, 12), scale, 18);
            } else {
                s32 scale = 0x40000000 / deltaZ;

                rise = FixedMul(FixedMul(step->position.z - from.z, deltaY, 12), scale, 18);
            }
            if (step->position.y >= from.y + rise) {
                goto blocked;
            }
        }
    } while (!(step++->flags & 0x80));
    return 1;
blocked:
    return 0;
}

/* Puts a landing into its place in a list, the one with the least distance first. */
#define INSERT_LANDING(list, node)                                            \
    after = NULL;                                                             \
    other = (list);                                                           \
    while (other != NULL && distance >= other->distance) {                    \
        after = other;                                                        \
        other = other->next;                                                  \
    }                                                                         \
    other = (node)->next;                                                     \
    if (after != NULL) {                                                      \
        (node)->next = after->next;                                           \
        after->next = (node);                                                 \
    } else {                                                                  \
        (node)->next = (list);                                                \
        (list) = (node);                                                      \
    }                                                                         \
    (node) = other

/* Looks for the direct way first, once a place is further from the target than the object is. */
#define TRY_DIRECT_WAY(place)                                                 \
    search.distance = best;                                                   \
    if (!done) {                                                              \
        VEC_SUB_PLAIN(&delta, target, &(place)->position);                    \
        if ((u32)SQUARE_XZ(&delta) >= distance) {                             \
            search.from = object->position;                                   \
            search.steps = D_800DF7F0;                                        \
            func_8002669C(&search, sector, answer, targetSector, target, targetAnswer); \
            done = 1;                                                         \
            if (D_800DE9D0[0].count != 0) {                                   \
                best = D_800DE714;                                            \
            }                                                                 \
            search.distance = best;                                           \
        }                                                                     \
    }

/* Finds the way of an object to a place, into D_800DF7F0. The way can lead over landings and jumps
 * if the sector has any that are of use. */
void func_8002A6A4(Object *object, s32 sector, s32 answer, Vec3 *target, s32 targetSector,
                   s32 targetAnswer)
{
    PathSearch search;
    Vec3 unused[2]; /* needed to match: takes room on the stack, purpose unknown */
    Vec3 delta;
    s8 done = 0;
    u32 best = -1;
    u32 distance;
    s32 length; /* of the way from a landing to the target */
    s32 span;   /* of a jump, */
    s32 total;  /* and with the way from there to the target */
    s32 steps;
    s32 count;
    s32 level;
    s32 bonus;
    u16 link;
    u8 flags;
    Landing *landing;
    Landing *start;
    Landing *after;
    Landing *other;
    LinkedNode *jump;
    LinkedNode *partner;

    D_800DF7F0[0].count = 0;
    link = D_800DE988->level->sectors[sector].links[targetSector][answer >> 1];
    if (link & 0xC000) {
        if ((link & 0x4000) &&
            (!(object->flags & 0x10) || ((WarriorData *)object->data)->entry.unk06 == 0)) {
            landing = D_800DE988->level->landings;
            D_800DE988->level->landings = NULL;
            do {
                VEC_SUB_PLAIN(&delta, target, &landing->position);
                landing->distance = distance = SQUARE_XZ(&delta);
                INSERT_LANDING(D_800DE988->level->landings, landing);
            } while (landing != NULL);
            VEC_SUB_PLAIN(&delta, target, &object->position);
            distance = SQUARE_XZ(&delta);
            for (landing = D_800DE988->level->landings; landing != NULL; landing = landing->next) {
                if (landing->sector == sector) {
                    continue;
                }
                TRY_DIRECT_WAY(landing)
                search.from = landing->position;
                search.steps = NULL;
                func_8002669C(&search, landing->sector, answer, targetSector, target, targetAnswer);
                if (D_800DE9D0[0].count == 0) {
                    continue;
                }
                start = landing->starts;
                landing->starts = NULL;
                do {
                    VEC_SUB_PLAIN(&delta, &start->position, &object->position);
                    start->distance = distance = SQUARE_XZ(&delta);
                    INSERT_LANDING(landing->starts, start);
                } while (start != NULL);
                length = D_800DE714;
                search.from = object->position;
                start = landing->starts;
                do {
                    search.distance = best - length;
                    search.steps = D_800DF7F0;
                    func_8002669C(&search, sector, answer, start->sector, &start->position, -1);
                    steps = D_800DE9D0[0].count;
                    if (steps != 0) {
                        best = D_800DE714 + length;
                        if (D_800DE988->level->sectors[sector].unk00 ==
                                D_800DE988->level->sectors[start->sector].unk00 &&
                            (u32)D_800DE714 < 0x5000) {
                            D_800DF7F0[steps - 1].flags |= 0x28;
                        }
                    }
                    start = start->next;
                } while (start != NULL);
            }
        }
        if (D_800DE988->level->sectors[sector].links[targetSector][answer >> 1] & 0x8000) {
            VEC_SUB_PLAIN(&delta, target, &object->position);
            distance = SQUARE_XZ(&delta);
            for (jump = D_800DE988->level->jumps; jump != NULL; jump = jump->next) {
                if (answer < jump->unk5D) {
                    continue;
                }
                partner = jump->partner;
                TRY_DIRECT_WAY(partner)
                VEC_SUB_PLAIN(&delta, &partner->position, &jump->position);
                span = LENGTH_XZ(&delta);
                if ((u32)span < search.distance) {
                    search.distance -= span;
                    search.from = partner->position;
                    search.steps = NULL;
                    func_8002669C(&search, partner->unk5E, answer, targetSector, target,
                                  targetAnswer);
                    if (D_800DE9D0[0].count != 0) {
                        total = D_800DE714 + span;
                        search.from = object->position;
                        search.steps = D_800DF7F0;
                        search.distance = best - total;
                        func_8002669C(&search, sector, answer, jump->unk5E, &jump->position, -1);
                        count = D_800DE9D0[0].count;
                        if (count != 0) {
                            best = D_800DE714 + total;
                            D_800DF7F0[0].count = count + 1;
                            D_800DF7F0[count - 1].flags = 0x64;
                            D_800DF7F0[count].flags = STEP_REPEAT;
                            D_800DF7F0[count].sector = partner->unk5E;
                            D_800DF7F0[count].position = partner->position;
                        }
                    }
                }
            }
        }
    }
    if (!done) {
        search.distance = best;
        search.from = object->position;
        search.steps = D_800DF7F0;
        func_8002669C(&search, sector, answer, targetSector, target, targetAnswer);
    }
    if (D_800DF7F0[0].count != 0) {
        flags = D_800DF7F0[0].flags;
        targetSector = D_800DF7F0[0].sector;
        if (flags & 0x20) {
            level = answer;
            if (answer < 7) {
                bonus = (s8)(D_800DE988->level->sectors + targetSector)->flags >> 3;
                level = answer + bonus;
                if (level >= 7) {
                    if (bonus < 7 || sector == targetSector) {
                        level = 6;
                        if (sector == targetSector) {
                            D_800DF7F0[0].flags = flags | 8;
                        }
                    } else {
                        level = answer;
                    }
                }
            }
            D_800DF7F0[0].position.y += ((level >> 1) + 1) * 0x5000;
            if ((D_800DF7F0[1].flags & 0x40) &&
                D_800DF7F0[0].position.y < D_800DF7F0[1].position.y) {
                D_800DF7F0[0].position.y = D_800DF7F0[1].position.y;
            }
        }
        func_80028B50(object, D_800DF7F0, sector, answer);
        if (answer > 0) {
            if (((D_800DE988->level->sectors + sector)->flags & 6) &&
                object->position.y - object->unkC8->position.y < 0x3000 &&
                (!(object->flags & 0x20) || object->unk40.y < 0)) {
                VEC_SUB_PLAIN(&delta, &D_800DF7F0[0].position, &object->position);
                if (SQUARE_XZ(&delta) <= 0x1000) {
                    D_800DF7F0[0].sector = 0xFF;
                    D_800DF7F0[0].position.y = object->position.y + ((answer >> 1) + 1) * 0x5000;
                } else {
                    func_80098EF0((u8 *)&D_800DF7F0[1], (u8 *)&D_800DF7F0[0],
                                  D_800DF7F0[0].count * sizeof(PathStep));
                    delta.y = 0;
                    VEC_SET_LENGTH(&delta, 0x1000);
                    delta.y += ((answer >> 1) + 1) * 0x5000;
                    VEC_ADD(&D_800DF7F0[0].position, &delta, &object->position);
                    D_800DF7F0[0].flags = 0x20;
                    D_800DF7F0[0].sector = 0xFF;
                    D_800DF7F0[0].count = D_800DF7F0[1].count + 1;
                }
                if (!((D_800DE988->level->sectors + sector)->flags & 2)) {
                    D_800DF7F0[0].sector--;
                }
            } else if ((D_800DE988->level->sectors + targetSector)->flags & 6) {
                D_800DF7F0[0].sector = 0xFF;
                if (!((D_800DE988->level->sectors + targetSector)->flags & 2)) {
                    D_800DF7F0[0].sector = 0xFE;
                }
            }
            if (answer >= 3 && targetAnswer != -1) {
                D_800DF7F0[0].flags |= 0x20;
            }
        }
    }
}
