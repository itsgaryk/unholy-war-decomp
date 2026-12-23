#include "common.h"
#include "gte.h"
#include "u_8004D55C.h"
#include "font.h"
#include "u_80034748.h"
#include "u_8007EC44.h"
#include "u_800821EC.h"
#include "u_80098128.h"
#include "u_8009B4E0.h"
#include "u_8009CAB8.h"

void func_80034748(void)
{
}

void func_80034750(void)
{
}

/* Animates the palette of a texture: moves some of its colours round, or without `cycles` takes
 * another palette. */
void func_80034758(Texture *texture, ColorCycle *cycles, s32 time)
{
    u16 buffer[16];
    u16 *copy;
    u16 *colors;
    u16 *start;
    u16 color;
    s32 count;
    s32 frame;
    s32 length;
    s32 size;
    s32 move;

    if (texture->info->flags & 0x200) {
        copy = D_800DFF7C;
    } else {
        copy = buffer;
    }
    count = texture->lastFrame;
    colors = (u16 *)texture->colors;
    if (cycles == NULL) {
        count++;
        if (texture->flags & 2) {
            count = (count - 1) * 2;
        }
        frame = (u32)time % count;
        if (texture->flags & 2) {
            count = texture->lastFrame - frame;
            if (count < 0) {
                frame = texture->lastFrame + count;
            }
        }
        frame <<= texture->info->flags & 0x100 ? 4 : 8;
        texture->colors = (u32 *)((u16 *)texture->colors + frame);
        func_80098128(texture);
        texture->colors = (u32 *)colors;
    } else {
        do {
            frame = FixedMul(time, cycles->speed, 16);
            size = cycles->last - cycles->first;
            if (size > 0) {
                length = size;
            } else {
                length = -size;
            }
            frame %= length + 1;
            move = cycles->position;
            if (move != frame) {
                move -= frame;
                cycles->position = frame;
                if (move == -1 || move == length) {
                    color = colors[cycles->last];
                    if (size > 0) {
                        func_80098EF0((u8 *)&colors[cycles->first + 1],
                                      (u8 *)&colors[cycles->first], length * 2);
                    } else {
                        func_80098EF0((u8 *)&colors[cycles->last], (u8 *)&colors[cycles->last + 1],
                                      length * 2);
                    }
                    colors[cycles->first] = color;
                } else {
                    if (size < 0) {
                        start = &colors[cycles->last];
                    } else {
                        start = &colors[cycles->first];
                        move = -move;
                    }
                    length++;
                    func_80098FE8((u8 *)copy, (u8 *)start, length * 2);
                    if (move > 0) {
                        length -= move;
                        /* As numbers, because that adds them in the order of the original. */
                        func_80098FE8((u8 *)start, (u8 *)(length * 2 + (s32)copy), move * 2);
                        func_80098FE8((u8 *)(move * 2 + (s32)start), (u8 *)copy, length * 2);
                    } else {
                        move = -move;
                        length -= move;
                        func_80098FE8((u8 *)start, (u8 *)(move * 2 + (s32)copy), length * 2);
                        func_80098FE8((u8 *)(length * 2 + (s32)start), (u8 *)copy, move * 2);
                    }
                }
            }
            cycles++;
        } while (--count != 0);
        func_80098128(texture);
    }
}

/* Adds the parts of a sheet to the ones with animated textures. */
void func_80034A40(SheetRef *sheet)
{
    s32 **list;
    s32 left;

    if (sheet->parts != NULL) {
        list = D_800E017C;
        left = 10;
        for (;;) {
            if (*list == NULL) {
                *list = sheet->parts;
                break;
            }
            if (--left == 0) {
                break;
            }
            list++;
        }
    }
}

void func_80034AA4(SheetRef *sheet)
{
    s32 **list;
    s32 left;
    s32 *parts = sheet->parts;

    if (parts != NULL) {
        list = D_800E017C;
        left = 10;
        for (;;) {
            if (*list == parts) {
                *list = NULL;
                break;
            }
            if (--left == 0) {
                break;
            }
            list++;
        }
    }
}

void func_80034AF0(void)
{
    s32 **list;
    s32 *parts;
    s32 left;

    func_80098248();
    list = D_800E017C;
    for (left = 10; left != 0; left--) {
        parts = *list++;
        if (parts != NULL) {
            func_800350F0(parts);
        }
    }
}

/* Moves the animated texture of a part to a time. Returns 0 once one that plays only once is
 * over. */
s8 func_80034B4C(s32 *parts, s32 time)
{
    BankPart *entry;
    void *data;
    s32 index;

    if (*parts == -1) {
        return 1;
    }
    index = ((u32)*parts >> 3) & 0x1FF;
    entry = &((LoadedBank *)D_8011DDB4[*parts & 7])->parts[index];
    data = entry->data;
    switch (entry->kind) {
    case PART_PALETTE:
        func_80034758((Texture *)entry, data, time);
        break;
    case PART_SCROLL: {
        u32 width = IMAGE_WIDTH((DrawnImage *)entry->image);
        u32 height = IMAGE_HEIGHT((DrawnImage *)entry->image);
        u32 offset;

        offset = (u32)((time * ((u8)(entry->image->scroll >> 16) + 1) * 136) >> 12) % (width >> 1);
        entry->image->scroll &= ~0xFF;
        entry->image->scroll |= offset;
        offset = (u32)((time * ((s32)(entry->image->scroll >> 24) + 1) * 136) >> 12) %
                 (height >> 1);
        entry->image->scroll &= ~0xFF00;
        entry->image->scroll |= offset << 8;
        break;
    }
    case PART_FADE: {
        u32 first = ((FadeColor *)data)[0].time;
        u32 total = first + ((FadeColor *)data)[1].time; /* and then the part that is over */
        u8 *color = &entry->image->red;
        FadeColor *from = data;
        FadeColor *to = from + 1;

        if (!(entry->flags & 8)) {
            time = (u32)time % total;
        } else if (entry->flags & 2) {
            s32 left;

            time = (u32)time % (total * 2);
            left = total - time;
            if (left < 0) {
                time = total + left;
            }
        }
        if ((u32)time <= first) {
            color[0] = from->red;
            color[1] = from->green;
            color[2] = from->blue;
        } else if ((u32)time >= total) {
            color[0] = to->red;
            color[1] = to->green;
            color[2] = to->blue;
        } else {
            total = FixedMul((time - first) << 12, 0x40000000 / (to->time << 12), 18);
            color[0] = from->red + (((s32)total * (to->red - from->red)) >> 12);
            color[1] = from->green + (((s32)total * (to->green - from->green)) >> 12);
            color[2] = from->blue + (((s32)total * (to->blue - from->blue)) >> 12);
        }
        break;
    }
    case PART_FRAMES: {
        u32 mode = (u32)*parts >> 28;
        s32 flags = mode & 0xF;
        /* The time that has passed, and then the frame to show. */
        s32 frame = FixedMul(time, ((BankFrames *)data)->speed, 16);
        s32 count = ((BankFrames *)data)->last + 1;
        s32 step;
        s32 random;

        if (mode & 2) {
            count = ((BankFrames *)data)->last * 2;
        }
        if ((mode & 8) && (u32)count < (u32)frame) {
            return 0;
        }
        step = (u32)frame % (u32)count;
        random = 0;
        frame = step;
        if (flags & 1) {
            frame = ((BankFrames *)data)->last - step;
        } else if (flags & 2) {
            s32 left = ((BankFrames *)data)->last - step;

            if (left < 0) {
                frame = ((BankFrames *)data)->last + left;
            }
        } else if (flags & 4) {
            if (step != (((u32)*parts >> 12) & 0xFF)) {
                random = ((u32)*parts >> 20) & 0xFF;
                do {
                    frame = func_8005BAE0() % (u32)count;
                } while (frame == random);
                random = frame;
            }
        }
        if (D_800DE634 != 0) {
            frame = func_800819D0(frame, count, ((BankFrames *)data)->speed,
                                  (BankImage *)entry->image);
            ((DrawnImage *)entry->image)->at.frame = entry->frames[frame];
        } else {
            ((DrawnImage *)entry->image)->at.frame = entry->frames[frame];
        }
        func_80040348(entry->image);
        *parts = (*parts & 7) | (index << 3) | (step << 12) | (random << 20) | (flags << 28);
        break;
    }
    }
    return 1;
}

void func_800350C4(void *model, s32 frame)
{
    if (model != NULL) {
        ((ModelHeader *)model)[-1].time = g_time + frame;
    }
}

s8 func_800350F0(s32 *parts)
{
    if (parts != NULL) {
        ModelHeader header = ((ModelHeader *)parts)[-1];
        s32 time = g_time - header.time;
        s32 count = header.count;

        while (--count != 0) {
            func_80034B4C(parts, time);
            parts++;
        }
        return func_80034B4C(parts, time);
    }
    return 1;
}

void func_8003517C(Object **objects, s32 count, s32 flags)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if ((objects[i] = func_8009CBC0()) != NULL) {
            objects[i]->flags |= flags;
        }
    }
}

void func_800351FC(void)
{
}

/* Clones an object that is only shown. */
Object *func_80035204(Object *source)
{
    Object *object = func_800518CC(source);

    if (object == NULL) {
        return NULL;
    }
    object->flags |= 0x800520;
    object->unk91 = 0;
    object->unk92 = 0;
    return object;
}

/* About the length of a vector. */
s32 func_8003524C(s32 x, s32 y, s32 z)
{
    s32 least;
    s32 middle;
    s32 most;

    if (x < 0) {
        x = -x;
    }
    if (y < 0) {
        y = -y;
    }
    if (z < 0) {
        z = -z;
    }
    if (y < x) {
        least = y;
        most = x;
    } else {
        least = x;
        most = y;
    }
    if (most < z) {
        middle = most;
        most = z;
    } else if (z < least) {
        middle = least;
        least = z;
    } else {
        middle = z;
    }
    if (least != 0) {
        return FixedMul(least, 0x480, 12) + FixedMul(middle, 0x600, 12) + FixedMul(most, 0xF00, 12);
    }
    if (middle != 0) {
        return FixedMul(middle, 0x660, 12) + FixedMul(most, 0xF60, 12);
    }
    return most;
}

/* The square root of a number with 12 fraction bits. */
u32 func_80035368(u32 value)
{
    u32 rest = 0;
    u32 root = 0;
    u32 trial;
    s32 bits = 23;

    do {
        rest = (rest << 2) | (value >> 30);
        value <<= 2;
        root <<= 1;
        trial = (root << 1) + 1;
        if (rest >= trial) {
            rest -= trial;
            root++;
        }
        bits--;
    } while (bits != 0);
    return root;
}

/* The point at `part` of an edge, and how far along the edge something from a to b is 0. */
#define CROSSING_Y(from, to, part) (((from)->y << 5) + ((((to)->y - (from)->y) * (part)) >> 7))
#define CROSSING_X(from, to, part) (((from)->x << 5) + ((((to)->x - (from)->x) * (part)) >> 7))
#define GET_PART(a, b) FixedMul(a, 0x40000000 / ((a) - (b)), 18)

/* Goes over one edge of a face. The line through the position along the x axis meets two of them:
 * the height is between the two crossings. */
#define CROSS_EDGE(last, vertex)                                                                   \
    lastSide = (last)->z - z;                                                                      \
    side = (vertex)->z - z;                                                                        \
    if (lastSide == 0) {                                                                           \
        if ((last)->x == x) {                                                                      \
            y = (last)->y << 5;                                                                    \
            break;                                                                                 \
        }                                                                                          \
        if (side == 0) {                                                                           \
            side = (vertex)->x - x;                                                                \
            if (side == 0) {                                                                       \
                y = (vertex)->y << 5;                                                              \
                break;                                                                             \
            }                                                                                      \
            lastSide = (last)->x - x;                                                              \
            if ((lastSide ^ side) < 0) {                                                           \
                lastSide = GET_PART(lastSide, side);                                               \
                y = CROSSING_Y(last, vertex, lastSide);                                            \
                break;                                                                             \
            }                                                                                      \
            continue;                                                                              \
        }                                                                                          \
    }                                                                                              \
    if ((lastSide ^ side) < 0) {                                                                   \
        lastSide = GET_PART(lastSide, side);                                                       \
        if (--left == 0) {                                                                         \
            second.x = CROSSING_X(last, vertex, lastSide);                                         \
            second.y = CROSSING_Y(last, vertex, lastSide);                                         \
            lastSide = to->x - first.x;                                                            \
            side = to->x - second.x;                                                               \
            y = first.y;                                                                           \
            if (lastSide != side) {                                                                \
                lastSide = GET_PART(lastSide, side);                                               \
                y += FixedMul(second.y - y, lastSide, 12);                                         \
            }                                                                                      \
            break;                                                                                 \
        }                                                                                          \
        first.x = CROSSING_X(last, vertex, lastSide);                                              \
        first.y = CROSSING_Y(last, vertex, lastSide);                                              \
    }

/* Turns a vertex with the matrix that is set. */
#define TURN_VERTEX(out, in)                                                                       \
    do {                                                                                           \
        gte_ldv0(in);                                                                              \
        gte_rtv0();                                                                                \
        gte_stsv(out);                                                                             \
    } while (0)

/* Finds the point of a face that is above or below a position. */
void func_800353B4(Ground *ground, s32 index, Vec3 *position, Vec3 *to)
{
    /* Needed for a match: the original leaves room on its stack for it. Its purpose is unknown. */
    s32 unused[4];
    VECTOR normal;
    GroundFace *face;
    Vec3 *origin;
    s32 y;

    if (ground != NULL) {
        to->x = position->x - ground->position.x;
        to->y = position->y - ground->position.y;
        to->z = position->z - ground->position.z;
        origin = &ground->position;
        face = &ground->faces[index];
        if (!(ground->flags & 0x12)) {
            s32 slope;

            slope = 0x40000000 / -face->normalY;
            y = FixedMul(FixedMul(face->normalX, to->x, 12) + FixedMul(face->normalZ, to->z, 12) +
                             (face->distance >> 4),
                         slope, 18);
        } else {
            s32 slope;

            do { /* a macro of the original: needed to match */
                RotMatrix saved;

                gte_ReadRotMatrix(&saved);
                gte_SetRotMatrix(&ground->rotation);
                gte_ldv0(&face->normalX);
                gte_rtv0();
                gte_stlvl(&normal);
                gte_SetRotMatrix(&saved);
            } while (0);
            slope = 0x40000000 / -normal.vy;
            y = FixedMul(FixedMul(normal.vx, to->x, 12) + FixedMul(normal.vz, to->z, 12) +
                             (face->distance >> 4),
                         slope, 18);
        }
        if ((face->distance & 1) && to->y - y < 0x2000) {
            Vec3 first;
            Vec3 second;
            SVECTOR rotated[2];
            GroundVertex *vertex;
            GroundVertex *last;
            s16 x = to->x >> 5;
            s16 z = to->z >> 5;
            s32 lastSide; /* and then how far along the edge the crossing is */
            s32 side;
            s32 left = 2;
            s32 i;

            if (!(ground->flags & 0x12)) {
                vertex = &ground->vertices[face->vertices[3]];
                for (i = 0; i < 4; i++) {
                    last = vertex;
                    vertex = &ground->vertices[face->vertices[i]];
                    CROSS_EDGE(last, vertex)
                }
            } else {
                gte_SetRotMatrix(&ground->rotation);
                vertex = (GroundVertex *)&rotated[1];
                TURN_VERTEX(vertex, &ground->vertices[face->vertices[3]]);
                for (i = 0; i < 4; i++) {
                    last = vertex;
                    vertex = (GroundVertex *)&rotated[i & 1];
                    TURN_VERTEX(vertex, &ground->vertices[face->vertices[i]]);
                    CROSS_EDGE(last, vertex)
                }
            }
        }
        to->y = y;
        VEC_ADD(to, to, origin);
    }
}

/* Finds a corner of a face, and turns it if the ground is turned. */
#define GET_CORNER(vertex, ground, face, corner, rotated, saved)                                   \
    {                                                                                              \
        vertex = &(ground)->vertices[(face)->vertices[corner]];                                    \
        if ((ground)->flags & 0x12) {                                                              \
            gte_ReadRotMatrix(&(saved));                                                           \
            gte_SetRotMatrix(&(ground)->rotation);                                                 \
            gte_ldv0(vertex);                                                                      \
            gte_rtv0();                                                                            \
            turned = &(rotated);                                                                   \
            gte_stsv(turned);                                                                      \
            gte_SetRotMatrix(&(saved));                                                            \
            vertex = (GroundVertex *)turned;                                                       \
        }                                                                                          \
    }

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035C98);
#else
/* What is left: only registers: fromX should be in a1, face in a0, lastX in s0. The unused array
 * gives the right stack use. The original copies ground and face to other registers first, as for an
 * inline function, but a plain wrapper around one changes nothing. */
/* The edge of a face over which a path leaves it, or -1. */
s32 func_80035C98(Ground *ground, GroundFace *face, SVECTOR *from, SVECTOR *to)
{
    s32 unused[4];
    SVECTOR rotated;
    RotMatrix saved;
    SVECTOR *turned;
    GroundVertex *vertex;
    s32 fromX = from->vx;
    s32 fromZ = from->vz;
    s32 toX = to->vx;
    s32 toZ = to->vz;
    s32 x;
    s32 z;
    s32 lastX;
    s32 lastZ;
    s32 dx;
    s32 dz;
    s32 i;

    GET_CORNER(vertex, ground, face, 3, rotated, saved);
    for (i = 0; i < 4; i++) {
        lastX = vertex->x;
        lastZ = vertex->z;
        GET_CORNER(vertex, ground, face, i, rotated, saved);
        x = vertex->x;
        z = vertex->z;
        dx = toX - fromX;
        dz = toZ - fromZ;
        if ((x - fromX) * dz - (z - fromZ) * dx > 0 &&
            (lastX - fromX) * dz - (lastZ - fromZ) * dx <= 0) {
            dx = lastX - x;
            dz = lastZ - z;
            if ((fromX - x) * dz - (fromZ - z) * dx < 0 && (toX - x) * dz - (toZ - z) * dx >= 0) {
                return (i - 1) & 3;
            }
        }
    }
    return -1;
}
#endif

/* One edge for func_80035F58. A position right on the edge counts as above the face. */
#define COUNT_CROSSING(from, to)                                                                   \
    lastSide = (from)->z - z;                                                                      \
    side = (to)->z - z;                                                                            \
    if (lastSide == 0) {                                                                           \
        if ((from)->x == x) {                                                                      \
            return 1;                                                                              \
        }                                                                                          \
        if (side == 0) {                                                                           \
            side = (to)->x - x;                                                                    \
            if (side == 0) {                                                                       \
                return 1;                                                                          \
            }                                                                                      \
            lastSide = (from)->x - x;                                                              \
            if ((lastSide ^ side) < 0) {                                                           \
                return 1;                                                                          \
            }                                                                                      \
            continue;                                                                              \
        }                                                                                          \
    }                                                                                              \
    if ((lastSide ^ side) < 0) {                                                                   \
        side = (to)->z - (from)->z;                                                                \
        lastSide = ((from)->x - x) * side - lastSide * ((to)->x - (from)->x);                      \
        if (lastSide == 0 || (lastSide ^ side) >= 0) {                                             \
            crossings++;                                                                           \
        }                                                                                          \
    }

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035F58);
#else
/* What is left: 14 words. `last` and the x of the first corner swap registers in the first loop,
 * and the two loops share the code of their `return 1` the other way round. The unused array
 * gives the right stack use. */
/* Tests if a position is above a face, by counting the edges on one side of it. */
s8 func_80035F58(Ground *ground, GroundFace *face, Vec3 *position)
{
    s32 unused[4];
    SVECTOR rotated[2];
    SVECTOR *turned;
    GroundVertex *vertex;
    s16 x;
    s16 z;
    s32 lastSide;
    s32 side;
    s32 i;
    s32 crossings;

    if (FixedMul(face->normalX, ground->rotation.m[1][0], 12) +
            FixedMul(face->normalY, ground->rotation.m[1][1], 12) +
            FixedMul(face->normalZ, ground->rotation.m[1][2], 12) <= 0) {
        return 0;
    }
    crossings = 0;
    x = (position->x - ground->position.x) >> 5;
    z = (position->z - ground->position.z) >> 5;
    if (!(ground->flags & 0x12)) {
        vertex = &ground->vertices[face->vertices[3]];
        for (i = 0; i < 4; i++) {
            GroundVertex *last = vertex;

            vertex = &ground->vertices[face->vertices[i]];
            COUNT_CROSSING(last, vertex)
        }
    } else {
        gte_SetRotMatrix(&ground->rotation);
        do {
        vertex = (GroundVertex *)&rotated[1];
        gte_ldv0(&ground->vertices[face->vertices[3]]);
        gte_rtv0();
        gte_stsv(vertex);
        } while (0);
        for (i = 0; i < 4; i++) {
            GroundVertex *last = vertex;

            turned = rotated;
            vertex = (GroundVertex *)&turned[i & 1];
            do {
                turned = (SVECTOR *)&ground->vertices[face->vertices[i]];
                gte_ldv0(turned);
                gte_rtv0();
                gte_stsv(vertex);
            } while (0);
            COUNT_CROSSING(last, vertex)
        }
    }
    return crossings & 1;
}
#endif

/* The link of a face over one of its edges, 0 if there is no neighbour. */
#define GET_LINK(link, ground, face, edge)                                                         \
    do {                                                                                           \
        FaceLink *links_ = GROUND_LINKS(ground) + ((face) - (ground)->faces);                      \
                                                                                                   \
        link = links_->neighbours[edge];                                                           \
    } while (0)

/* The face that a link leads to, and the edge of that one. */
#define FOLLOW_LINK(link, ground, face, edge)                                                      \
    do {                                                                                           \
        face = &(ground)->faces[((link) >> 3) - 1];                                                \
        edge = (link) & 3;                                                                         \
    } while (0)

/* Goes from a face over one of its edges to the neighbour, and gives the edge of that one. Returns
 * NULL if there is none, or if it is too steep to be walked on. */
static __inline__ GroundFace *StepOverEdge(Ground *ground, GroundFace **face, s32 *edge)
{
    u32 link;

    GET_LINK(link, ground, *face, *edge);
    if (link != 0) {
        FOLLOW_LINK(link, ground, *face, *edge);
        return !((*face)->flags & FACE_ALWAYS_WALKABLE) &&
                       FixedMul((*face)->normalX, ground->rotation.m[1][0], 12) +
                               FixedMul((*face)->normalY, ground->rotation.m[1][1], 12) +
                               FixedMul((*face)->normalZ, ground->rotation.m[1][2], 12) <
                           0xB51
                   ? NULL
                   : *face;
    } else {
        *edge = -1;
        return NULL;
    }
}

/* The same as a function. */
GroundFace *func_800362A8(Ground *ground, GroundFace *face, s32 *edge)
{
    return StepOverEdge(ground, &face, edge);
}

s32 func_800363F8(Ground *ground, s32 index)
{
    FaceLink *link = GROUND_LINKS(ground);

    link += index;
    return link->unk00;
}

/* How far a face looks up: 0x1000 is level ground. */
#define FACE_LEVEL(ground, face)                                                                   \
    (FixedMul((face)->normalX, (ground)->rotation.m[1][0], 12) +                                   \
     FixedMul((face)->normalY, (ground)->rotation.m[1][1], 12) +                                   \
     FixedMul((face)->normalZ, (ground)->rotation.m[1][2], 12))

/* 45 degrees. Steeper faces can't be walked on. */
#define FACE_LEVEL_LEAST 0xB51

/* The middle of a face along one axis. */
#define FACE_MIDDLE(ground, face, axis)                                                            \
    (((ground)->vertices[(face)->vertices[0]].axis +                                               \
      (ground)->vertices[(face)->vertices[1]].axis +                                               \
      (ground)->vertices[(face)->vertices[2]].axis +                                               \
      (ground)->vertices[(face)->vertices[3]].axis) >>                                             \
     2)


/* Where an object that moves over its ground gets to: the face goes to `index`. NULL if it leaves
 * the ground. */
Ground *func_8003642C(Object *object, s16 *index)
{
    Vec3 target;
    SVECTOR from;
    SVECTOR to;
    RotMatrix saved;
    s32 edge;
    Ground *ground;
    GroundFace *face;
    GroundFace *start;
    GroundFace *next;

    ground = object->ground;
    if (ground == NULL) {
        return NULL;
    }
    if (ground->nodeFlags & 0x81) {
        return NULL;
    }
    if (object->flags & 0x2000) {
        target = object->position;
    } else {
        if (!(ground->flags & 0x40)) {
            return NULL;
        }
        VEC_ADD(&target, &object->position, &object->velocity);
    }
    start = &ground->faces[object->groundIndex];
    if (func_80035F58(ground, start, &target)) {
        *index = object->groundIndex;
    } else {
        face = start;
        from.vx = FACE_MIDDLE(ground, face, x);
        from.vy = FACE_MIDDLE(ground, face, y);
        from.vz = FACE_MIDDLE(ground, face, z);
        if (ground->flags & 0x12) {
            gte_ReadRotMatrix(&saved);
            gte_SetRotMatrix(&ground->rotation);
            gte_ldv0(&from);
            gte_rtv0();
            gte_stsv(&to);
            gte_SetRotMatrix(&saved);
            from = to;
        }
        /* The match needs this loop: probably a macro. */
        do {
            target.x -= ground->position.x;
            target.y -= ground->position.y;
            target.z -= ground->position.z;
            to.vx = target.x >> 5;
            to.vy = target.y >> 5;
            to.vz = target.z >> 5;
        } while (0);
        while ((edge = func_80035C98(ground, face, &from, &to)) >= 0) {
            next = func_800362A8(ground, face, &edge);
            if (next == NULL) {
                if (object->flags & 0x2800) {
                    return NULL;
                }
                if (!(ground->flags & 0x40)) {
                    return NULL;
                }
                start = NULL;
                break;
            }
            face = next;
            if ((object->flags & 0x2020) == 0x2000 && FACE_LEVEL(ground, face) < FACE_LEVEL_LEAST &&
                object->unk91 != 9) {
                object->flags |= 0x20;
            }
        }
        if (face == start) {
            return NULL;
        }
        if (!(face->flags & FACE_ALWAYS_WALKABLE)) {
            return NULL;
        }
        if (FACE_LEVEL(ground, face) <= 0) {
            return NULL;
        }
        *index = face - ground->faces;
    }
    return ground;
}

/* Looks for a face of `shape` under the object that is higher than the best one so far. */
#define FIND_HIGHER_FACE(owner, shape)                                                             \
    s32 left_;                                                                                     \
    s32 index_;                                                                                    \
                                                                                                   \
    face = (owner)->faces;                                                                         \
    left_ = (owner)->faceCount;                                                                    \
    do {                                                                                           \
        if ((face->flags & FACE_ALWAYS_WALKABLE) &&                                                \
            func_80035F58(shape, face, &object->position)) {                                       \
            index_ = face - (shape)->faces;                                                        \
            func_800353B4(shape, index_, &object->position, &point);                               \
            if (height < point.y && point.y - 0x555 < object->position.y) {                        \
                ground = (shape);                                                                  \
                index = index_;                                                                    \
                height = point.y;                                                                  \
                break;                                                                             \
            }                                                                                      \
        }                                                                                          \
        face++;                                                                                    \
    } while (--left_ != 0)

/* Finds the ground below an object, and puts the object on it unless it is in the air. */
void func_8003697C(Object *object)
{
    Vec3 point; /* first the way from the thing that is looked at */
    Ground *ground;
    Ground *shape;
    Ground *other; /* a Prop in the first loop */
    GroundFace *face;
    s32 index;
    s32 height;
    s32 distance;

    ground = object->ground;
    if (ground != NULL) {
        index = object->groundIndex;
        func_800353B4(ground, index, &object->position, &point);
        height = point.y;
    } else {
        index = -1;
        height = 0xC0000800;
        if (!(object->flags & 0x20)) {
            object->position.y = 0x3FFFF800;
        }
    }
    for (other = (Ground *)D_800DE988->props; other != NULL; other = other->unk00) {
        if ((other->flags & 0x320) == 0x20 && !(other->nodeFlags & 0x81)) {
            point.x = object->position.x - other->position.x;
            point.y = object->position.y - other->position.y;
            point.z = object->position.z - other->position.z;
            distance = func_8003524C(point.x, 0, point.z) >> 5;
            if (((Prop *)other)->radius >= distance && ((Prop *)other)->radius >= -(point.y >> 5)) {
                shape = other;
                if (other->unk56 <= 0) {
                    shape = ((Prop *)other)->vertices;
                }
                if (shape != ground) {
                    FIND_HIGHER_FACE(other, shape);
                }
            }
        }
    }
    for (other = D_800DE988->grounds; other != NULL; other = other->unk00) {
        if ((other->flags & 0x120) == 0x20 && !(other->nodeFlags & 0x81) &&
            other != ground) {
            point.x = object->position.x - other->center.x;
            point.y = object->position.y - other->center.y;
            point.z = object->position.z - other->center.z;
            distance = func_8003524C(point.x, 0, point.z) >> 5;
            if (other->radius >= distance && other->radius >= -(point.y >> 5)) {
                FIND_HIGHER_FACE(other, other);
            }
        }
    }
    if (index == -1) {
        object->ground = NULL;
    } else {
        object->ground = ground;
        object->groundIndex = index;
        if (!(object->flags & 0x20)) {
            object->position.y = height;
        }
    }
}

/* These two are statements of their own in the original too: the match needs the loops. */
#define GET_FACE_LEVEL(out, ground, face)                                                          \
    do {                                                                                           \
        out = FACE_LEVEL(ground, face);                                                            \
    } while (0)

#define SET_TO_MIDDLE(out, ground, face, axis)                                                     \
    do {                                                                                           \
        out = FACE_MIDDLE(ground, face, axis) << 5;                                                \
    } while (0)

/* Puts an object somewhere on the ground: where `place` says, or else anywhere in the world. */
void func_80036D84(Object *object, void *source, s32 (*place)(void *, Vec3 *, s32))
{
    RotMatrix saved;
    Vec3 *position;
    Ground *ground;
    GroundFace *face;
    s32 level;

    object->unk40.x = object->unk40.y = object->unk40.z = 0;
    object->velocity.x = object->velocity.y = object->velocity.z = 0;
    if (D_800DE988->least.x > D_800DE988->most.x) {
        object->ground = NULL;
        return;
    }
    position = &object->position;
again:
    object->ground = NULL;
    if (place == NULL || !(s8)place(source, &object->position, 0)) {
        object->position.x = D_800DE988->least.x +
                             func_8005BAE0() % (D_800DE988->most.x - D_800DE988->least.x + 1);
        object->position.y = D_800DE988->least.y + func_8005BAE0() % 0x50000;
        object->position.z = D_800DE988->least.z +
                             func_8005BAE0() % (D_800DE988->most.z - D_800DE988->least.z + 1);
    }
    func_8003697C(object);
    ground = object->ground;
    if (ground == NULL) {
        goto again;
    }
    face = &ground->faces[object->groundIndex];
    if (!(face->flags & FACE_ALWAYS_WALKABLE)) {
        goto again;
    }
    GET_FACE_LEVEL(level, ground, face);
    if (level < FACE_LEVEL_LEAST) {
        goto again;
    }
    SET_TO_MIDDLE(object->offset.x, ground, face, x);
    SET_TO_MIDDLE(object->offset.y, ground, face, y);
    SET_TO_MIDDLE(object->offset.z, ground, face, z);
    gte_ReadRotMatrix(&saved);
    gte_SetRotMatrix(&ground->rotation);
    ApplyRotMatrixLV((VECTOR *)&object->offset, (VECTOR *)&object->position);
    gte_SetRotMatrix(&saved);
    VEC_ADD_TO(&object->position, &ground->position);
    func_800353B4(ground, object->groundIndex, position, position);
    if (place != NULL && !(s8)place(source, position, 1)) {
        goto again;
    }
}

/* Measures a line of text. */
void func_800371D0(char *text, TextSize *size, u8 *font)
{
    DrawnImage *image;
    BankFrame *characters;
    u8 *cursor;
    u32 c;

    GetFont((SheetRef *)font, &image, &characters);
    size->height = 0;
    size->width = 0;
    cursor = (u8 *)text;
    while ((c = *cursor++) != 0) {
        SET_CHARACTER(image, characters, c);
        size->width += 1 + IMAGE_WIDTH(image);
    }
    size->height = IMAGE_HEIGHT(image);
}
