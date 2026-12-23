#include "common.h"
#include "gte.h"
#include "u_80021CC8.h"
#include "u_80022C9C.h"
#include "u_8002B57C.h"
#include "u_800539F8.h"
#include "u_8009D838.h"

s32 D_800DE718; /* how many edges the way has that func_80024D58 follows */
PathStep *D_800DE710; /* where func_8002669C puts the way, or NULL */
s32 D_800DE714; /* how long the way is that func_80025B78 found */

/* The direction to the left of an edge, seen by one who comes through it. */
#define EDGE_NORMAL(to, edge)                                                 \
    (to)->x = (edge).left->z - (edge).right->z;                               \
    (to)->y = 0;                                                              \
    (to)->z = (edge).right->x - (edge).left->x

/* Whether an edge doesn't lie behind the one before it. */
#define COMPARE_EDGES()                                                       \
    VEC_SUB_PLAIN(&right, D_800DF010[i - 1].right, D_800DF010[i - 1].left);   \
    VEC_SUB_PLAIN(&normal, D_800DF010[i].left, D_800DF010[i - 1].left)

#define SET_STEPS(value) tracer->step = tracer->leftStep = tracer->rightStep = (value)

/* Goes on with the way in D_800DF7E4, which starts as a copy of D_800DF7E0, from the edge
 * D_800DF7E8. It narrows the two directions at each edge, and adds a step to the way when nothing
 * is left between them. D_800DF7EC becomes 1 if it comes to the last edge, or else 0, or -1 if the
 * way is stopped. */
void func_80022C9C(void)
{
    Vec3 normal;
    Vec3 left;
    Vec3 right;
    Vec3 delta;
    PathTracer *tracer = D_800DF7E4;
    u32 i;
    s32 reach;
    s32 sideLeft;
    s32 sideRight;
    s32 turnLeft;  /* less than 0 unless the way runs along the left direction */
    s32 turnRight; /* the same for the right one */
    s32 flags;
    s32 cross;
    s32 before; /* a side again, before it is worked out anew; needed to match */
    s32 step;

    *tracer = *D_800DF7E0;
    i = D_800DF7E8;
    reach = D_800DF7EC[0];
    do {
        if (D_800DF010[i].kind == 0 && tracer->step < i && D_800DF010[i].passage != NULL &&
            D_800DF010[i].passage->left == D_800DF010[i - 1].back->right) {
            D_800DF010[i].leftFlags = D_800DF010[i - 1].leftFlags;
        } else if ((D_800DF010[i].leftFlags & 7) || D_800DF010[i].kind != 0) {
            D_800DF010[i].leftFlags |= 8;
        } else {
            D_800DF010[i].leftFlags &= ~8;
        }
        if (D_800DF010[i].kind == 0 && tracer->step < i && D_800DF010[i].passage != NULL &&
            D_800DF010[i].passage->right == D_800DF010[i - 1].back->left) {
            D_800DF010[i].rightFlags = D_800DF010[i - 1].rightFlags;
        } else if ((D_800DF010[i].rightFlags & 7) || D_800DF010[i].kind != 0) {
            D_800DF010[i].rightFlags |= 8;
        } else {
            D_800DF010[i].rightFlags &= ~8;
        }
        VEC_SUB_PLAIN(&left, D_800DF010[i].left, &tracer->position);
        VEC_SUB_PLAIN(&right, D_800DF010[i].right, &tracer->position);
        if (i == tracer->step) {
            tracer->leftStep = i;
            tracer->left = left;
            tracer->rightStep = i;
            tracer->right = right;
        }
        if (CROSS_XZ(&right, &left) >= 0) {
            sideLeft = CROSS_XZ(&right, &tracer->left);
            sideRight = CROSS_XZ(&tracer->right, &left);
        } else {
            if (tracer->step < i && D_800DF010[i].passage != NULL &&
                D_800DF010[i].passage == D_800DF010[i - 1].back) {
                if (D_800DF010[i].kind == 0) {
                    i--;
                }
                EDGE_NORMAL(&normal, D_800DF010[i - 1]);
                if (CROSS_XZ(&normal, &tracer->left) <= 0) {
                    func_800221E0(tracer, i, &tracer->left, STEP_LAST);
                } else if (CROSS_XZ(&tracer->right, &normal) <= 0) {
                    func_800221E0(tracer, i, &tracer->right, STEP_LAST);
                } else {
                    func_800221E0(tracer, i, &normal, STEP_LAST);
                }
                SET_STEPS(i + 1);
                continue;
            }
            sideLeft = CROSS_XZ(&left, &tracer->left);
            sideRight = CROSS_XZ(&tracer->right, &right);
            if ((sideLeft ^ sideRight) < 0) {
                if (sideLeft < sideRight) {
                    sideLeft = 1;
                    goto left;
                }
                sideRight = 1;
                goto right;
            }
            if (sideLeft == 0 && sideRight == 0) {
                VEC_SUB_PLAIN(&right, &right, &left);
                normal.x = right.z;
                normal.y = 0;
                normal.z = -right.x;
                VEC_NORMALIZE(&normal);
                sideLeft = CROSS_XZ(&left, &normal);
                if (sideLeft >= -0x800 && sideLeft <= CROSS_XZ(&normal, &right) + 0x800) {
                    SET_STEPS(i + 1);
                    continue;
                }
                left = tracer->left;
                right = tracer->right;
                sideLeft = SQUARE_XZ(&left);
                sideRight = SQUARE_XZ(&right);
            } else {
                sideLeft = CROSS_XZ(&left, &tracer->right);
                sideRight = CROSS_XZ(&tracer->left, &right);
                if (sideLeft > 0 || sideRight > 0) {
                    if (sideLeft > 0 && sideRight > 0) {
                        tracer->step = i;
                        D_800DF7EC[0] = 0;
                        return;
                    }
                } else {
                    VEC_SUB_PLAIN(&normal, D_800DF010[i].left, D_800DF010[i - 1].left);
                    sideLeft = SQUARE_XZ(&normal);
                    VEC_SUB_PLAIN(&normal, D_800DF010[i].right, D_800DF010[i - 1].right);
                    sideRight = SQUARE_XZ(&normal);
                }
            }
            if (sideLeft < sideRight) {
                if (!(D_800DF010[i].leftFlags & 8)) {
                    if (sideLeft < 0) {
                        tracer->step = i;
                        D_800DF7EC[0] = 0;
                        return;
                    }
                    tracer->leftStep = i;
                    tracer->left = right;
                    tracer->rightStep = i;
                    tracer->right = right;
                    continue;
                }
                tracer->leftStep = i;
                tracer->left = left;
                sideLeft = 1;
                goto left;
            }
            if (!(D_800DF010[i].rightFlags & 8)) {
                if (sideRight >= 0) {
                    tracer->leftStep = i;
                    tracer->left = left;
                    tracer->rightStep = i;
                    tracer->right = left;
                    continue;
                }
                tracer->step = i;
                D_800DF7EC[0] = 0;
                return;
            }
            tracer->rightStep = i;
            tracer->right = right;
            sideRight = 1;
            goto right;
        }
        if (sideLeft < 0) {
            if (sideRight < 0) {
            both:
                normal.x = D_800DF010[i - 1].left->z - D_800DF010[i - 1].right->z;
                normal.z = D_800DF010[i - 1].right->x - D_800DF010[i - 1].left->x;
                VEC_SUB_PLAIN(&left, D_800DF010[i - 1].left, D_800DF010[i].left);
                sideLeft = CROSS_XZ(&left, &normal);
                VEC_SUB_PLAIN(&right, D_800DF010[i - 1].right, D_800DF010[i].left);
                sideRight = CROSS_XZ(&right, &normal);
                if (sideLeft >= 0) {
                    sideLeft = 1;
                    goto left;
                }
                if (sideRight <= 0) {
                    sideRight = 1;
                    goto right;
                }
                VEC_SUB_PLAIN(&left, D_800DF010[i - 1].right, D_800DF010[i - 1].left);
                sideLeft = FixedMul(sideLeft, 0x40000000 / (sideLeft - sideRight), 18);
                VEC_SCALE(&left, &left, sideLeft, 12);
                VEC_ADD(&left, &left, D_800DF010[i - 1].left);
                VEC_SUB_PLAIN(&left, &left, &tracer->position);
                sideLeft = CROSS_XZ(&left, &tracer->left);
                if (sideLeft < 0) {
                    goto left;
                }
                sideRight = CROSS_XZ(&tracer->right, &left);
                if (sideRight < 0) {
                    goto right;
                }
                func_800221E0(tracer, i, &left, 0);
                tracer->step = i;
                D_800DF7EC[0] = -1;
                return;
            }
            if (!reach) {
                COMPARE_EDGES();
                if (CROSS_XZ(&normal, &right) > 0) {
                    goto both;
                }
            }
        left:
            if (sideLeft != 0) {
                step = tracer->leftStep;
                if (!(D_800DF010[step].leftFlags & 8)) {
                    if (!reach) {
                        func_800221E0(tracer, i, &tracer->left, 0);
                        tracer->step = i;
                        D_800DF7EC[0] = -1;
                        return;
                    }
                    tracer->step = step + 1;
                    D_800DF7EC[0] = 0;
                    return;
                }
            }
        turn_left:
            i = tracer->leftStep;
            flags = D_800DF010[i].leftFlags & 7;
            if (flags == 0 || D_800DF010[i].kind != 0) {
                flags = 4;
            }
            func_800221E0(tracer, i, &tracer->left, flags);
            SET_STEPS(i + 1);
        } else if (sideRight < 0) {
            if (!reach) {
                COMPARE_EDGES();
                if (CROSS_XZ(&normal, &right) > 0) {
                    goto both;
                }
            }
        right:
            if (sideRight != 0) {
                step = tracer->rightStep;
                if (!(D_800DF010[step].rightFlags & 8)) {
                    if (!reach) {
                        func_800221E0(tracer, i, &tracer->right, 0);
                        tracer->step = i;
                        D_800DF7EC[0] = -1;
                        return;
                    }
                    tracer->step = step + 1;
                    D_800DF7EC[0] = 0;
                    return;
                }
            }
        turn_right:
            i = tracer->rightStep;
            flags = D_800DF010[i].rightFlags & 7;
            if (flags == 0 || D_800DF010[i].kind != 0) {
                flags = 4;
            }
            func_800221E0(tracer, i, &tracer->right, flags);
            SET_STEPS(i + 1);
        } else {
            turnRight = -1;
            turnLeft = -1;
            sideLeft = CROSS_XZ(&left, &tracer->left);
            if (sideLeft == 0 && (reach || i < D_800DE718)) {
                normal.x = tracer->left.z;
                normal.y = 0;
                normal.z = -tracer->left.x;
                VEC_SUB_PLAIN(&delta, &left, &tracer->left);
                sideLeft = CROSS_XZ(&delta, &normal);
                if (sideLeft > 0 ||
                    (sideLeft == 0 && i == tracer->step &&
                     ((cross = CROSS_XZ(&tracer->right, &tracer->left)) == 0 ||
                      (u32)FixedMul(cross, cross, 12) <
                          (u32)FixedMul(40, SQUARE_XZ(&tracer->left), 12)))) {
                    before = sideLeft;
                    if (before == 0) {
                        sideLeft = CROSS_XZ(&tracer->right, &normal);
                        if (sideLeft >= 0 || SQUARE_XZ(&tracer->left) < 0x100) {
                            sideLeft = 0;
                            tracer->left.x = tracer->left.z = 0;
                        }
                    }
                    turnLeft = sideLeft;
                    if (sideLeft == 0) {
                        goto turn_left;
                    }
                }
                sideLeft = 0;
            }
            sideRight = CROSS_XZ(&tracer->right, &right);
            if (sideRight == 0 && (reach || i < D_800DE718)) {
                normal.x = tracer->right.z;
                normal.y = 0;
                normal.z = -tracer->right.x;
                VEC_SUB_PLAIN(&delta, &right, &tracer->right);
                sideRight = CROSS_XZ(&delta, &normal);
                if (sideRight > 0 ||
                    (sideRight == 0 && i == tracer->step &&
                     ((cross = CROSS_XZ(&tracer->right, &tracer->left)) == 0 ||
                      (u32)FixedMul(cross, cross, 12) <
                          (u32)FixedMul(40, SQUARE_XZ(&tracer->right), 12)))) {
                    before = sideRight;
                    if (before == 0) {
                        sideRight = CROSS_XZ(&tracer->left, &normal);
                        if (sideRight >= 0 || SQUARE_XZ(&tracer->right) < 0x100) {
                            sideRight = 0;
                            tracer->right.x = tracer->right.z = 0;
                        }
                    }
                    turnRight = sideRight;
                    if (sideRight == 0) {
                        goto turn_right;
                    }
                }
                sideRight = 0;
            }
            if (turnLeft >= 0 || turnRight >= 0) {
                if (turnRight < 0) {
                    sideLeft = turnLeft;
                    goto left;
                }
                if (turnLeft < 0) {
                    sideRight = turnRight;
                    goto right;
                }
                VEC_SUB_PLAIN(&left, D_800DF010[i].left, D_800DF010[i - 1].left);
                VEC_SUB_PLAIN(&right, D_800DF010[i].right, D_800DF010[i - 1].right);
                if (SQUARE_XZ(&left) < SQUARE_XZ(&right)) {
                    sideLeft = turnLeft;
                    goto left;
                }
                sideRight = turnRight;
                goto right;
            }
            if (sideLeft >= 0) {
                tracer->leftStep = i;
                tracer->left = left;
            }
            if (sideRight >= 0) {
                tracer->rightStep = i;
                tracer->right = right;
            }
        }
    } while (++i <= D_800DE718);
    D_800DF7EC[0] = 1;
}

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

/* The place of a corner of the ground of a sector, in the ground. The inner loops keep the parts
 * apart, which is needed to match. */
#define GET_LOCAL_CORNER(to, sector, index)                                   \
    do {                                                                      \
        if (!((sector)->ground->flags & 0x12)) {                              \
            (to).x = (sector)->ground->vertices[index].x << 5;                \
            (to).y = (sector)->ground->vertices[index].y << 5;                \
            (to).z = (sector)->ground->vertices[index].z << 5;                \
        } else {                                                              \
            do {                                                              \
                gte_ReadRotMatrix(&saved);                                    \
                gte_SetRotMatrix(&(sector)->ground->rotation);                \
            } while (0);                                                      \
            gte_ldv0(&(sector)->ground->vertices[index]);                     \
            gte_rtv0();                                                       \
            gte_stlvl(&(to));                                                 \
            do {                                                              \
                gte_SetRotMatrix(&saved);                                     \
            } while (0);                                                      \
            do {                                                              \
                (to).x <<= 5;                                                 \
                (to).y <<= 5;                                                 \
                (to).z <<= 5;                                                 \
            } while (0);                                                      \
        }                                                                     \
    } while (0)

/* The same in the level. */
#define GET_CORNER(to, sector, index)                                       \
    GET_LOCAL_CORNER(to, sector, index);                                    \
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
s8 func_80025B78(PathSearch *search, s32 fromSector, s32 answer, s32 toSector, Vec3 *to,
                 s32 targetAnswer)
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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80022C9C", func_8002669C);
#else
/* What is left: the code and all registers are right, but the frame is 8 bytes too small (29 words).
 * The original has room for one more register behind the two that it saves around the calls in the
 * last loop. That is probably the address of D_800DF7EC, in $t9 at first and then replaced by the
 * constant: it needs at least 9 weighted uses, and it has to be live together with nearest.
 * GET_LOCAL_CORNER_2 differs from GET_LOCAL_CORNER only in the scope of saved and in one more loop;
 * the other functions don't match with it. */
#define GET_LOCAL_CORNER_2(to, sector, index)                                 \
    do {                                                                      \
        do {                                                                  \
            RotMatrix saved;                                                  \
                                                                              \
            if (!((sector)->ground->flags & 0x12)) {                          \
                (to).x = (sector)->ground->vertices[index].x << 5;            \
                (to).y = (sector)->ground->vertices[index].y << 5;            \
                (to).z = (sector)->ground->vertices[index].z << 5;            \
            } else {                                                          \
                do {                                                          \
                    gte_ReadRotMatrix(&saved);                                \
                    gte_SetRotMatrix(&(sector)->ground->rotation);            \
                } while (0);                                                  \
                gte_ldv0(&(sector)->ground->vertices[index]);                 \
                gte_rtv0();                                                   \
                gte_stlvl(&(to));                                             \
                do {                                                          \
                    gte_SetRotMatrix(&saved);                                 \
                } while (0);                                                  \
                do {                                                          \
                    (to).x <<= 5;                                             \
                    (to).y <<= 5;                                             \
                    (to).z <<= 5;                                             \
                } while (0);                                                  \
            }                                                                 \
        } while (0);                                                          \
    } while (0)

/* The same in the level. */
#define GET_CORNER_2(to, sector, index)                                         \
    GET_LOCAL_CORNER_2(to, sector, index);                                      \
    do {                                                                      \
        (to).x += (sector)->ground->position.x;                               \
        (to).y += (sector)->ground->position.y;                               \
        (to).z += (sector)->ground->position.z;                               \
    } while (0)

s32 func_8002669C(PathSearch *search, s32 fromSector, s32 answer, s32 toSector, Vec3 *to,
                  s32 targetAnswer)
{
    /* fromSector is reused for a side of the way, as otherSide */
    Vec3 left;
    Vec3 right;
    Vec3 move;
    Vec3 place;
    PathTracer tracer;
    Sector *sector = &D_800DE988->level->sectors[fromSector];
    Sector *other;
    Passage *passage;
    Passage *best;
    Passage *current;
    Passage *before;
    Passage *after;
    Passage *back;
    PathStep *step;
    s32 level;
    s32 depth;
    s32 bonus;
    u32 mode;
    s32 i;
    s32 next;
    s32 otherSide;
    s32 cross;
    s32 nearest;
    s32 result;
    s32 *reach; /* D_800DF7EC */

    if (D_800DE718 == 0) {
        if (toSector >= 0) {
            if (sector->links[toSector][answer >> 1] == 0 && targetAnswer != -1) {
                tracer.length = -1;
                tracer.position = *to;
                ((PathSearch *)&tracer)->steps = NULL;
                func_8002669C((PathSearch *)&tracer, toSector, targetAnswer, fromSector,
                              &search->from, answer);
                tracer.length = search->distance;
                tracer.position = *to;
                if (D_800DE9D0[0].count == 0) {
                    return -1;
                }
                step = D_800DE9D0;
                D_800DE714 = 0;
                i = D_800DE9D0[0].count;
                do {
                    VEC_SUB_PLAIN(&move, to, &step->position);
                    D_800DE714 += LENGTH_XZ(&move);
                    if ((step->flags & 0xC0) == 0x40 &&
                        (sector->links[step->sector][answer >> 1] != 0 ||
                         sector->links[step[1].sector][answer >> 1] != 0)) {
                        break;
                    }
                    to = &step->position;
                    step++;
                } while (--i != 0);
                if ((u32)D_800DE714 < (u32)tracer.length) {
                    tracer.length = D_800DE714;
                }
                if ((u32)tracer.length > 0x28000) {
                    D_800DE9D0[0].count = 0;
                    return -1;
                }
                ((PathSearch *)&tracer)->steps = NULL;
                func_8002669C((PathSearch *)&tracer, toSector, targetAnswer, ~fromSector, &place,
                              answer);
                if (D_800DE9D0[0].count == 0) {
                    return -1;
                }
                to = &place;
                toSector = D_800DE9D0[0].count - 1;
            }
            if (func_80025B78(search, fromSector, answer, toSector, to, targetAnswer)) {
                return -1;
            }
        }
        D_800DE714 = search->distance;
        D_800DE710 = search->steps;
        search->distance = 0;
        ((PathTracer *)search)->leftStep = ((PathTracer *)search)->rightStep =
            ((PathTracer *)search)->step = ((PathTracer *)search)->count = 0;
        D_800DE9D0[0].count = 0;
    }
    depth = D_800DE718;
    level = answer;
    D_800DF7E0 = (PathTracer *)search;
    D_800DF7E4 = &tracer;
    D_800DF7E8 = depth;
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
    D_800DF010[D_800DE718].leftFlags = D_800DF010[D_800DE718].rightFlags = 0;
    D_800DF010[D_800DE718].sector = fromSector;
    D_800DF010[D_800DE718].kind = 0;
    level >>= 1;
    D_800DF010[D_800DE718].passage = D_800DF010[D_800DE718].back = NULL;
    if (toSector < 0) {
        if (D_800DE718 != 0) {
            VEC_SUB_PLAIN(&move, &search->from, D_800DF010[D_800DE718 - 1].left);
            VEC_SUB_PLAIN(&right, D_800DF010[D_800DE718 - 1].right,
                          D_800DF010[D_800DE718 - 1].left);
            cross = CROSS_XZ(&right, &move);
            if (cross >= 0) {
                move.x = right.z;
                move.y = 0;
                move.z = -right.x;
            } else {
                move.x = -right.z;
                move.y = 0;
                move.z = right.x;
            }
            VEC_ADD(&move, &move, &search->from);
            D_800DF010[D_800DE718].left = D_800DF010[D_800DE718].right = &move;
            D_800DF7EC[0] = 0;
            func_80022C9C();
            if (D_800DF7EC[0] == 0) {
                return tracer.step;
            }
            if (tracer.step < D_800DE718) {
                VEC_SUB_PLAIN(&move, &move, &tracer.position);
                func_800221E0(&tracer, D_800DE718, &move, 0);
            }
            if ((u32)tracer.length >= (u32)D_800DE714) {
                return -1;
            }
            if (D_800DE988->level->sectors[~toSector].links[fromSector][targetAnswer >> 1] != 0) {
                D_800DE9D0[0].count = fromSector + 1;
                *to = tracer.position;
                D_800DE714 = tracer.length;
                return -1;
            }
        }
        best = sector->passages;
        passage = best + sector->passageCount;
        mode = 2;
    } else {
        D_800DF010[D_800DE718].left = D_800DF010[D_800DE718].right = to;
        D_800DF7EC[0] = fromSector == toSector;
        func_80022C9C();
        if (D_800DF7EC[0] == 0) {
            return tracer.step;
        }
        VEC_SUB_PLAIN(&move, to, &tracer.position);
        if (fromSector == toSector) {
        finish:
            func_800221E0(&tracer, D_800DE718, &move, STEP_REPEAT);
            if ((u32)tracer.length < (u32)D_800DE714) {
                D_800DE9D0[0].count = tracer.count;
                if (D_800DE710 != NULL) {
                    func_80098FE8((u8 *)D_800DE710, (u8 *)D_800DE9D0,
                                  tracer.count * sizeof(PathStep));
                }
                if (tracer.length == 0) {
                    D_800DE714 = 0;
                    return 0;
                }
                D_800DE714 = tracer.length;
                tracer.step = 0;
            }
            return tracer.step;
        }
        if (tracer.step < D_800DE718) {
            func_800221E0(&tracer, D_800DE718, &move, 0);
            VEC_SUB_PLAIN(&move, to, &tracer.position);
        }
        if (D_800DE714 >= 0 &&
            (tracer.step > ((PathTracer *)search)->step || D_800DE718 == 0)) {
            cross = D_800DE714 - tracer.length;
            if (cross <= 0 || (u32)SQUARE_XZ(&move) >= (u32)FixedMul(cross, cross, 12)) {
                return tracer.step;
            }
        }
        VEC_SUB_PLAIN(&tracer.position, &tracer.position, &sector->ground->position);
        passage = &sector->passages[sector->passageCount];
        GET_LOCAL_CORNER_2(right, sector, passage[-1].right);
        VEC_SUB_PLAIN(&right, &right, &tracer.position);
        nearest = 0x7FFFF000;
        best = NULL;
        do {
            passage--;
            GET_LOCAL_CORNER_2(left, sector, passage->left);
            VEC_SUB_PLAIN(&left, &left, &tracer.position);
            if (CROSS_XZ(&right, &left) < 0) {
                fromSector = otherSide = 0;
            } else {
                fromSector = CROSS_XZ(&move, &left);
                if (fromSector < 0 || (otherSide = CROSS_XZ(&right, &move)) < 0) {
                    right = left;
                    continue;
                }
            }
            VEC_SUB_PLAIN(&right, &right, &left);
            VEC_SUB_PLAIN(&left, &left, &move);
            cross = CROSS_XZ(&right, &left);
            if (cross >= 0 && D_800DF7EC[0] > 0) {
                i = level;
                do {
                    if (passage->sectors[i] == toSector) {
                        D_800DF7EC[0] = 1;
                        func_80022C9C();
                        VEC_SUB_PLAIN(&move, to, &tracer.position);
                        goto finish;
                    }
                } while (i-- != 0);
            }
            do { /* this loop, and the last if written twice, give nearest its register */
                if (cross > 0) {
                    if (cross < nearest) {
                        best = passage;
                        nearest = cross;
                    }
                } else if (fromSector != 0 && otherSide != 0) {
                    best = passage;
                    goto chosen;
                } else {
                    if (cross < nearest) {
                        best = passage;
                        nearest = cross;
                    }
                }
            } while (0);
            VEC_ADD(&right, &left, &move);
        } while (passage != sector->passages);
    chosen:
        passage = best;
        if (best == NULL) {
            best = sector->passages;
            passage = best;
        }
        VEC_SUB_PLAIN(&move, to, &sector->ground->position);
        mode = 1;
    }
    D_800DF010[D_800DE718].left = &left;
    D_800DF010[D_800DE718].right = &right;
    reach = D_800DF7EC;
    *reach = -1;
    do {
        switch (mode) {
        case 2:
            current = best++;
            if (*(s32 *)current->sectors == -1) {
                continue;
            }
            break;
        case 0:
            current = best;
            goto choose;
        case 1:
            current = passage;
        choose:
            before = passage - 1;
            if (before < sector->passages) {
                before += sector->passageCount;
            }
            GET_LOCAL_CORNER_2(left, sector, before->left);
            VEC_SUB_PLAIN(&left, &left, &move);
            fromSector = SQUARE_XZ(&left);
            GET_LOCAL_CORNER_2(right, sector, before->right);
            VEC_SUB_PLAIN(&right, &right, &move);
            otherSide = SQUARE_XZ(&right);
            cross = fromSector;
            if (otherSide < cross) {
                cross = otherSide;
            }
            after = best + 1;
            if (after == &sector->passages[sector->passageCount]) {
                after = sector->passages;
            }
            GET_LOCAL_CORNER_2(left, sector, after->left);
            VEC_SUB_PLAIN(&left, &left, &move);
            fromSector = SQUARE_XZ(&left);
            GET_LOCAL_CORNER_2(right, sector, after->right);
            VEC_SUB_PLAIN(&right, &right, &move);
            otherSide = SQUARE_XZ(&right);
            if (fromSector < cross || otherSide < cross) {
                best = after;
                mode = 0;
            } else {
                passage = before;
                mode = 1;
            }
            if (!((sector->links[toSector][answer >> 1] >> (current - sector->passages)) & 1)) {
                continue;
            }
            break;
        }
        D_800DF010[D_800DE718].passage = current;
        GET_CORNER_2(left, sector, current->left);
        GET_CORNER_2(right, sector, current->right);
        D_800DF010[D_800DE718].leftFlags = current->unk04[0];
        D_800DF010[D_800DE718].rightFlags = current->unk04[1];
        i = level;
        do {
            Vec3 backLeft;
            Vec3 backRight;

            next = current->sectors[i];
            if (next == 0xFF) {
                continue;
            }
            if (D_800DE988->level->sectors[next].visited) {
                continue;
            }
            if (i != 0) {
                D_800DF010[D_800DE718].kind = i;
            } else {
                D_800DF010[D_800DE718].kind = -(current->others[0] & 3);
            }
            other = &D_800DE988->level->sectors[next];
            back = &other->passages[current->others[i] >> 2];
            if (sector->unk00 != other->unk00 || current->left != back->right ||
                current->right != back->left) {
                D_800DF010[D_800DE718].back = NULL;
                D_800DE718++;
                D_800DF010[D_800DE718].sector = next;
                D_800DF010[D_800DE718].kind = -D_800DF010[D_800DE718 - 1].kind;
                D_800DF010[D_800DE718].passage = NULL;
                D_800DF010[D_800DE718].left = &backLeft;
                D_800DF010[D_800DE718].right = &backRight;
                GET_CORNER_2(backLeft, other, back->right);
                GET_CORNER_2(backRight, other, back->left);
                D_800DF010[D_800DE718].leftFlags = back->unk04[1];
                D_800DF010[D_800DE718].rightFlags = back->unk04[0];
                if (D_800DF010[D_800DE718].kind > 0) {
                    D_800DF010[D_800DE718].leftFlags &= ~1;
                    D_800DF010[D_800DE718].rightFlags &= ~1;
                } else if (D_800DF010[D_800DE718].kind < 0) {
                    D_800DF010[D_800DE718].leftFlags &= ~2;
                    D_800DF010[D_800DE718].rightFlags &= ~2;
                }
            }
            D_800DF010[D_800DE718].back = back;
            *reach = -1;
            func_80022C9C();
            if (*reach != 0) {
                D_800DE718++;
                sector->visited = 1;
                result = func_8002669C((PathSearch *)&tracer, next, answer, toSector, to,
                                       targetAnswer);
                sector->visited = 0;
                if ((u32)result <= (u32)depth) {
                    D_800DE718 = depth;
                    return result;
                }
                D_800DF7E4 = &tracer;
                D_800DF7E0 = (PathTracer *)search;
                D_800DF7E8 = depth;
            }
            D_800DE718 = depth;
        } while (--i >= 0);
    } while (passage != best);
    return -1;
}
#endif

/* The place beside a corner or an object that a way has to go around, on the side of the way: at a
 * right angle to it (delta), and as far away as the thing is large. */
#define SET_DETOUR(center, size)                                              \
    if (cross < 0) {                                                          \
        detour.x = delta.z;                                                   \
        detour.z = -delta.x;                                                  \
    } else {                                                                  \
        detour.x = -delta.z;                                                  \
        detour.z = delta.x;                                                   \
    }                                                                         \
    detour.y = 0;                                                             \
    VEC_SCALE(&detour, &detour, size, 12);                                    \
    VEC_ADD(&detour, &detour, center)

/* Makes the way (delta) one unit long, the first time that something is near to it. */
#define NORMALIZE_WAY()                                                       \
    if (!found) {                                                             \
        found = 1;                                                            \
        delta.y = 0;                                                          \
        VEC_NORMALIZE(&delta);                                                \
    }

#define DOT_XZ(a, b) (FixedMul((a)->x, (b)->x, 12) + FixedMul((a)->z, (b)->z, 12))

/* Goes around one end of a passage, if that is closer to the way than what was found before. */
#define AVOID_CORNER(index, bits)                                             \
    if (((bits) & 1) || (answer < 6 && ((bits) & 2) &&                        \
                         (steps->sector != sector || !(steps->flags & 0x60)))) { \
        do { /* needed to match */                                            \
            GET_LOCAL_CORNER(corner, start, index);                           \
        } while (0);                                                          \
        VEC_SUB_PLAIN(&corner, &corner, &place);                              \
        if (DOT_XZ(&corner, &delta) > 0) {                                    \
            near = SQUARE_XZ(&corner);                                        \
            if (near < nearest) {                                             \
                NORMALIZE_WAY()                                               \
                cross = CROSS_XZ(&corner, &delta);                            \
                size = (bits) & 1 ? radius : 0x2000;                          \
                if ((u32)(cross + size) <= size * 2) {                        \
                    nearest = near;                                           \
                    SET_DETOUR(&corner, size);                                \
                }                                                             \
            }                                                                 \
        }                                                                     \
    }

/* The step after the first one, or the one behind it if those two are the ends of a jump. */
#define STEP_AFTER(steps)                                                     \
    (((steps)[1].flags & 0x60) && (((steps)[1].flags ^ (steps)[2].flags) & 0x60) == 0x60 \
         ? &(steps)[2] : &(steps)[1])

/* Makes the first step of a way go around what stands in it: the corners of the sector's passages
 * and other objects. */
void func_80028B50(Object *object, PathStep *steps, s32 sector, s32 answer)
{
    Vec3 delta;
    Vec3 corner; /* and other places that are compared with the way */
    Vec3 detour;
    Vec3 place;
    RotMatrix saved;
    u32 distance;
    u32 nearest;
    s8 found;
    s32 radius;
    u32 near;
    s32 size;
    s32 cross; /* first how far the way is ahead of the object */
    s32 dot;
    s32 ahead;
    s32 mask;
    Sector *start;
    Passage *passage;
    Object *other;

    VEC_SUB_PLAIN(&delta, &steps->position, &object->position);
    if (delta.y < -0xF000 && (object->flags & 0x20) && object->unkC8 != NULL &&
        object->position.y - object->unkC8->position.y > 0xF000) {
        return;
    }
    distance = SQUARE_XZ(&delta);
    found = 0;
    radius = (object->unk7A * 89) >> 2;
    if (radius > 0x6800) {
        radius = 0x6800;
    }
    start = &D_800DE988->level->sectors[sector];
    VEC_SUB_PLAIN(&place, &object->position, &start->ground->position);
    cross = VEC_DOT_SV(&delta, &object->unk98);
    if (cross < 0 && (u32)FixedMul(cross, cross, 12) >= (u32)FixedMul(0x7FF, distance, 12)) {
        radius = object->unk7A << 5;
    }
    nearest = distance;
    passage = start->passages + start->passageCount;
    do {
        passage--;
        AVOID_CORNER(passage->left, passage->unk04[0])
        AVOID_CORNER(passage->right, passage->unk04[1])
    } while (passage != start->passages);
    if (nearest != distance) {
        VEC_SUB_PLAIN(&corner, &steps->position, &object->position);
        dot = VEC_DOT(&corner, &delta);
        if (dot <= 0) {
            detour.y = corner.y;
        } else {
            ahead = VEC_DOT(&detour, &delta);
            detour.y = FixedMul(corner.y, FixedMul(ahead, 0x40000000 / dot, 18), 12);
        }
        func_80098EF0((u8 *)&steps[1], (u8 *)&steps[0], steps->count * sizeof(PathStep));
        steps->flags = 4;
        steps->count = steps[1].count + 1;
        VEC_ADD(&steps->position, &detour, &object->position);
        VEC_SUB_PLAIN(&delta, &steps->position, &object->position);
        distance = SQUARE_XZ(&delta);
        found = 0;
    }
    nearest = distance;
    mask = 0x520;
    other = (Object *)D_800DE988->props;
again: /* a loop with a statement would not match */
    for (; other != NULL; other = other->next) {
        if ((other->flags & mask) != 0x120 || (other->nodeFlags & 0x81)) {
            continue;
        }
        VEC_SUB_PLAIN(&corner, &other->position, &object->position);
        if (DOT_XZ(&corner, &delta) <= 0) {
            continue;
        }
        near = SQUARE_XZ(&corner);
        if (near >= nearest) {
            continue;
        }
        if (other->unk50 == 2) {
            size = ((Prop *)other)->radius;
            if (other->position.y + (size << 5) < object->position.y) {
                continue;
            }
            radius = (size + (object->unk7A >> 1)) << 5;
        } else {
            if (other->lastPosition.y + (other->unk76 << 5) < object->position.y) {
                continue;
            }
            radius = (other->unk7A + (object->unk7A >> 1)) << 5;
        }
        NORMALIZE_WAY()
        cross = CROSS_XZ(&corner, &delta);
        if ((u32)(cross + radius) <= radius * 2) {
            nearest = near;
            SET_DETOUR(&other->position, radius);
        }
    }
    if (mask & 0x400) {
        mask &= ~0x400;
        other = (Object *)D_800DE988->grounds;
        goto again;
    }
    if (nearest != distance) {
        VEC_SUB_PLAIN(&corner, &steps->position, &object->position);
        dot = VEC_DOT(&corner, &delta);
        if (dot <= 0) {
            detour.y = steps->position.y;
        } else {
            VEC_SUB_PLAIN(&corner, &detour, &object->position);
            ahead = VEC_DOT(&corner, &delta);
            detour.y = object->position.y +
                       FixedMul(corner.y, FixedMul(ahead, 0x40000000 / dot, 18), 12);
        }
        func_80098EF0((u8 *)&steps[1], (u8 *)&steps[0], steps->count * sizeof(PathStep));
        steps->flags = 4;
        steps->count = steps[1].count + 1;
        steps->position = detour;
    }
    if ((steps->flags & 1) || ((steps->flags & 2) && answer < 6)) {
        radius = (object->unk7A >> 1) << 5;
        if (radius > 0x4000) {
            radius = 0x4000;
        }
        VEC_SUB_PLAIN(&corner, &steps[1].position, &object->position);
        if (CROSS_XZ(&corner, &delta) < 0) {
            corner.x = delta.z;
            corner.z = -delta.x;
        } else {
            corner.x = -delta.z;
            corner.z = delta.x;
        }
        corner.y = 0;
        if (steps->flags & 1) {
            VEC_SET_LENGTH(&corner, radius);
        } else {
            VEC_SET_LENGTH(&corner, 0x2000);
        }
        VEC_ADD(&steps->position, &steps->position, &corner);
    } else if ((steps->flags & 0x90) == 0x10) {
        radius = 0x2000;
        VEC_SUB_PLAIN(&corner, &steps->position, &STEP_AFTER(steps)->position);
        corner.y = 0;
        VEC_SET_LENGTH(&corner, radius);
        VEC_ADD(&delta, &steps->position, &corner);
        VEC_SUB_PLAIN(&delta, &delta, &object->position);
        if (DOT_XZ(&delta, &corner) > 0 &&
            ((steps->flags & 0x40) || object->position.y < steps[1].position.y)) {
            steps->flags |= 4;
            VEC_ADD(&steps->position, &delta, &object->position);
        }
    }
}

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
