#include "common.h"
#include "u_80034748.h"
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034758);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80034A40);
#else
/* What is left: the loop: the original tests the first entry apart from the others. Tried while (*list != NULL) and while (left--). */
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

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035C98);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_80035F58);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80034748", func_800362A8);
#else
/* What is left: the inline helper has the right stack use; the link index is still computed in another order and as signed. */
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
