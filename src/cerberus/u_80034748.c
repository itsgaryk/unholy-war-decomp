#include "common.h"
#include "gte.h"
#include "u_8004D55C.h"
#include "font.h"
#include "u_80034748.h"
#include "u_800821EC.h"
#include "u_80098128.h"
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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034A40);
#else
/* What is left: the loop: the original tests the first entry apart from the others. Tried
 * while (*list != NULL) and while (left--). */
/* Adds the parts of a sheet to the ones with animated textures. */
void func_80034A40(SheetRef *sheet)
{
    s32 **list;
    s32 left;

    if (sheet->parts != NULL) {
        list = D_800E017C;
        left = 10;
        while (left-- != 0) {
            if (*list == NULL) {
                *list = sheet->parts;
                return;
            }
            list++;
        }
    }
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034AA4);
#else
/* What is left: the loop is entered at its test in the original. */
void func_80034AA4(SheetRef *sheet)
{
    s32 **list;
    s32 left;

    if (sheet->parts != NULL) {
        list = D_800E017C;
        left = 10;
        while (*list != sheet->parts) {
            if (--left == 0) {
                return;
            }
            list++;
        }
        *list = NULL;
    }
}
#endif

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034B4C);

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035204);
#else
/* What is left: the order of the two arms; the original has the NULL arm last. */
/* Clones an object that is only shown. */
Object *func_80035204(Object *source)
{
    Object *object = func_800518CC(source);

    if (object != NULL) {
        object->flags |= 0x800520;
        object->unk91 = 0;
        object->unk92 = 0;
        return object;
    } else {
        return NULL;
    }
}
#endif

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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800353B4);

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
 * gives the right stack use. */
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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800362A8);
#else
/* What is left: the inline helper has the right stack use; the link index is still
 * computed in another order and as signed. */
/* Goes from a face over one of its edges to the neighbour, and gives the edge of that one. */
static inline s32 StepOverEdge(Ground *ground, GroundFace **face, s32 *edge)
{
    FaceLink *links = GROUND_LINKS(ground);
    s32 link = links[*face - ground->faces].neighbours[*edge];

    if (link != 0) {
        *face = &ground->faces[(link >> 3) - 1];
        *edge = link & 3;
        return 1;
    } else {
        *edge = -1;
        return 0;
    }
}

/* The same, but only to a face that can be walked on. */
GroundFace *func_800362A8(Ground *ground, GroundFace *face, s32 *edge)
{
    if (StepOverEdge(ground, &face, edge)) {
        if (!(face->flags & FACE_ALWAYS_WALKABLE) &&
            FixedMul(face->normalX, ground->rotation.m[1][0], 12) +
                    FixedMul(face->normalY, ground->rotation.m[1][1], 12) +
                    FixedMul(face->normalZ, ground->rotation.m[1][2], 12) <
                0xB51) {
            return NULL;
        }
        return face;
    }
    return NULL;
}
#endif

s32 func_800363F8(Ground *ground, s32 index)
{
    FaceLink *link = GROUND_LINKS(ground);

    link += index;
    return link->unk00;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_8003642C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_8003697C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80036D84);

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
