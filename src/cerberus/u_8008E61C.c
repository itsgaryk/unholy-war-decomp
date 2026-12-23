#include "common.h"
#include "effects.h"
#include "render.h"
#include "u_80034748.h"
#include "u_8003A648.h"
#include "u_80078CD4.h"
#include "u_8008E61C.h"
#include "u_8009D838.h"

/*
 * The four functions that draw the faces of a part are copies of each other. The original built
 * them from macros. The loops in them that run once stand for macros that we know only by their
 * effect: the compiler moves no instruction across the edge of a loop, places the arms of an `if`
 * by it, and gives the variables inside it a higher priority for registers.
 */

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8008E61C", D_8001BF1C);

/* A corner of a texture that shows what is around the thing: down by how far up the normal points,
 * across by where it points around. */
#define GET_NORMAL_V(normal, uv)                                              \
    do {                                                                      \
        (uv) = (((normal).vy + 0x1000) * height >> 12 << 8) + base;           \
    } while (0)
#define GET_NORMAL_U(normal, uv)                                              \
    (uv) |= (s16)func_8005BC74(-(normal).vz, -(normal).vx) * width >> 12

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_8008E61C);
#else
/* What is left: only the size of the stack frame: the original keeps 16 bytes free above the two
 * spilled variables (at 40(sp)), which no declared variable gives, since those come before the
 * spilled ones. All instructions are the same otherwise. */
/* Works out the corners of a texture that moves or that is laid out by the vertices, as words for a
 * packet: step words apart, the first one with the palette and the second one with the page. */
void func_8008E61C(Material *material, ModelVertex **corners, u32 *uvs, s32 step)
{
    /* left, top, right and bottom end as the four corners, across in the low byte */
    SVECTOR normal;
    u32 mode;
    u32 width;
    u32 height;
    s32 flags = material->flags;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    s32 base;

    if ((flags & MATERIAL_SHINY) && SCRATCHPAD->unkAC == NULL) {
        material = D_8011D63C;
        flags = (material->flags | flags) & ~(MATERIAL_BLEND | MATERIAL_BLEND_MODE);
    }
    left = material->u.uv[0];
    top = material->u.area.top;
    height = ((u32)left >> 24) - top + 1;
    mode = material->u.area.page | (flags & MATERIAL_BLEND_MODE);
    width = material->u.area.right - (left & 0xFF) + 1;
    left &= 0xFF;
    if (flags & MATERIAL_MOVES) {
        if (flags & 0x2000) {
            left += material->u.area.scrollX;
            right = left + (width >> 1) - 1;
        } else if (flags & 0x4000) {
            left += (width >> 1) - material->u.area.scrollX;
            right = left + (width >> 1) - 1;
        } else {
            right = left + width - 1;
        }
        if (flags & 0x10000) {
            top += material->u.area.scrollY;
            bottom = top + (height >> 1) - 1;
        } else if (flags & 0x8000) {
            top += (height >> 1) - material->u.area.scrollY;
            bottom = top + (height >> 1) - 1;
        } else {
            bottom = top + height - 1;
        }
    }
    base = left | (top << 8);
    if (flags & MATERIAL_VERTEX_UVS) {
        left = (u16)corners[0]->normal.pad + base;
        top = (u16)corners[1]->normal.pad + base;
        right = (u16)corners[2]->normal.pad + base;
        bottom = (u16)corners[3]->normal.pad + base;
    } else if (flags & MATERIAL_SHINY) {
        gte_SetRotMatrix(&g_partMatrix);
        gte_ldv0(&corners[0]->normal);
        height >>= 1;
        gte_nop();
        gte_rtv0_b();
        gte_stsv(&normal);
        gte_ldv0(&corners[1]->normal);
        GET_NORMAL_V(normal, left);
        gte_rtv0_b();
        GET_NORMAL_U(normal, left);
        gte_stsv(&normal);
        gte_ldv0(&corners[2]->normal);
        GET_NORMAL_V(normal, top);
        gte_rtv0_b();
        GET_NORMAL_U(normal, top);
        gte_stsv(&normal);
        gte_ldv0(&corners[3]->normal);
        GET_NORMAL_V(normal, right);
        gte_rtv0_b();
        GET_NORMAL_U(normal, right);
        gte_stsv(&normal);
        GET_NORMAL_V(normal, bottom);
        GET_NORMAL_U(normal, bottom);
        gte_SetRotMatrix(&g_partToView);
    } else {
        right |= bottom << 8;
        left = base;
        if (flags & MATERIAL_FLIP_X) {
            bottom = right & 0xFF;
            right = (right & ~0xFF) | (left & 0xFF);
            left = (left & ~0xFF) | bottom;
        }
        if (flags & MATERIAL_FLIP_Y) {
            bottom = right & 0xFF00;
            right = (right & ~0xFF00) | (left & 0xFF00);
            left = (left & ~0xFF00) | bottom;
        }
        top = (left & 0xFF00) | (right & 0xFF);
        bottom = (right & 0xFF00) | (left & 0xFF);
    }
    uvs[0] = left | (mode & 0xFFFF0000);
    uvs[step] = top | (mode << 16);
    uvs[step * 2] = bottom;
    uvs[step * 3] = right;
}
#endif

/* Cuts a face at the front (func_800A43B8). SCRATCHPAD->done tells if that drew it. */
static __inline__ void ClipNearFace(ModelVertex **corners, u32 flag, u32 code)
{
    SCRATCHPAD->corners = corners;
    SCRATCHPAD->code = code;
    SCRATCHPAD->flags = flag;
    STACK_TO_SAVED_SCRATCH();
    func_800A43B8();
    STACK_FROM_SAVED_SCRATCH();
}

/* Draws the faces of a part with light, and those that are marked in a colour of their own. */
void func_8008EB34(ModelVertex *vertices, ModelFace *face, s32 count)
{
    ModelVertex *corners[4];
    u32 flag;
    s32 depth;
    s32 objectOffset = D_800DDD58->unk02;
    u32 code; /* of the packet, with bit 31 at first for a face that is seen from behind */
    u32 glow;
    s32 offset; /* first the distance of the face */
    s32 level;
    s32 near;
    s32 order;
    u32 *slot;
    u32 next;
    u32 word;
    u32 flags;
    Material *material;

    func_80039ACC(0);
    SET_PART_TO_VIEW();
    do {
        offset = face->distance;
        depth = g_eyeDirection.vx * face->normal.vx + g_eyeDirection.vy * face->normal.vy
            + g_eyeDirection.vz * face->normal.vz + offset;
        if (depth >= 0 || (offset & FACE_BOTH_SIDES)) {
            GET_CORNERS(corners, vertices, face);
            do {
                gte_ldv3(corners[0], corners[1], corners[3]);
                gte_rtpt();
                code = 0;
            } while (0);
            material = face->material;
            flags = material->flags;
            GET_KEPT_FACE_OFFSET(face, depth, objectOffset, flags, offset, &code);
            if ((face->normal.pad & 8) || (face->normal.pad & 4) || (face->normal.pad & 2)) {
                if (face->normal.pad & 8) {
                    glow = (material->color & PACKET_BLEND) | D_800DE8D0;
                } else if (face->normal.pad & 4) {
                    glow = (material->color & PACKET_BLEND) | D_800DE978;
                } else if (face->normal.pad & 2) {
                    glow = (material->color & PACKET_BLEND) | D_800DE8D4;
                }
                gte_stflg(&flag);
                flag &= 0x20000;
                if (flags & MATERIAL_TEXTURED) {
                    TexturedQuad *packet = SCRATCHPAD->nextPrim;

                    do {
                        gte_stsxy3_ft3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        do {
                            packet->color = glow | 0x2C000000;
                        } while (0);
                        gte_avsz4_b();
                        do {
                            gte_stotz(&depth);
                            depth <<= 2;
                        } while (0);
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKET_WITH(packet, 9, order, slot, next, word);
                        SET_FACE_UVS(packet, material, corners, flags, 2);
                    } while (0);
                    SCRATCHPAD->nextPrim = packet + 1;
                    code = 0x2C000000;
                } else {
                    FlatQuad *packet;

                    do {
                        START_BLEND_PACKET(FlatQuad, packet, flags, word);
                        gte_stsxy3_f3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        do {
                            packet->color = glow | 0x28000000;
                        } while (0);
                        gte_nop();
                        gte_avsz4_b();
                        do {
                            gte_stotz(&depth);
                            depth <<= 2;
                        } while (0);
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                    } while (0);
                    SCRATCHPAD->nextPrim = packet + 1;
                    code = 0x28000000;
                }
            } else {
                level = ((flags >> 24) << 4) | (code & 0x80000000);
                near = (s8)func_80039D50(&corners[0]->position, level);
                do {
                    SET_FACE_COLOR(material, near && !(flags & MATERIAL_SHADED));
                } while (0);
                gte_stflg(&flag);
                flag &= 0x20000;
                if (near || (flags & MATERIAL_SHADED)) {
                    SVECTOR *normals[4];

                    do {
                        if (!(flags & MATERIAL_SHADED)) {
                            normals[0] = normals[1] = normals[2] = normals[3] = &face->normal;
                        } else {
                            normals[0] = &corners[0]->normal;
                            normals[1] = &corners[1]->normal;
                            normals[2] = &corners[2]->normal;
                            normals[3] = &corners[3]->normal;
                        }
                    } while (0);
                    if (flags & MATERIAL_TEXTURED) {
                        ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;

                        do {
                            gte_stsxy3_gt3(packet);
                            gte_ldv0(corners[2]);
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&depth);
                            depth <<= 2;
                            do {
                                gte_stsxy(&packet->xy3);
                            } while (0);
                            order = (depth + offset) >> 5;
                            depth = order;
                            do {
                                FIND_SLOT(order, slot);
                            } while (0);
                            if (near) {
                                gte_ldv0(normals[0]);
                                gte_nccs();
                                SET_FACE_UVS(packet, material, corners, flags, 3);
                                gte_strgb(&packet->color0);
                                func_80039D50(&corners[1]->position, level);
                                gte_ldv0(normals[1]);
                                gte_nccs();
                                gte_strgb(&packet->color1);
                                func_80039D50(&corners[3]->position, level);
                                gte_ldv0(normals[3]);
                                gte_nccs();
                                gte_strgb(&packet->color2);
                                func_80039D50(&corners[2]->position, level);
                                gte_ldv0(normals[2]);
                                gte_nccs();
                                LINK_PACKET(packet, 12, slot, next, word);
                            } else {
                                gte_ldv3(normals[0], normals[1], normals[3]);
                                gte_ncct();
                                SET_FACE_UVS(packet, material, corners, flags, 3);
                                gte_strgb3_gt3(packet);
                                gte_ldv0(normals[2]);
                                gte_nccs();
                                LINK_PACKET(packet, 12, slot, next, word);
                            }
                        } while (0);
                        gte_strgb(&packet->color3);
                        SCRATCHPAD->nextPrim = packet + 1;
                        code = 0x3C000000;
                    } else {
                        ShadedQuad *packet;

                        do {
                            START_BLEND_PACKET(ShadedQuad, packet, flags, word);
                            gte_stsxy3_ft3(packet);
                            gte_ldv0(corners[2]);
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&depth);
                            depth <<= 2;
                            do {
                                gte_stsxy(&packet->xy3);
                            } while (0);
                            if (near) {
                                gte_ldv0(normals[0]);
                                gte_nccs();
                                order = (depth + offset) >> 5;
                                depth = order;
                                do {
                                    FIND_SLOT(order, slot);
                                } while (0);
                                gte_strgb(&packet->color0);
                                func_80039D50(&corners[1]->position, level);
                                gte_ldv0(normals[1]);
                                gte_nccs();
                                gte_strgb(&packet->color1);
                                func_80039D50(&corners[3]->position, level);
                                gte_ldv0(normals[3]);
                                gte_nccs();
                                gte_strgb(&packet->color2);
                                func_80039D50(&corners[2]->position, level);
                                gte_ldv0(normals[2]);
                                gte_nccs();
                                LINK_PACKETS(SCRATCHPAD->nextPrim, packet, 8, slot, next, word);
                            } else {
                                gte_ldv3(normals[0], normals[1], normals[3]);
                                gte_ncct();
                                order = (depth + offset) >> 5;
                                depth = order;
                                do {
                                    FIND_SLOT(order, slot);
                                } while (0);
                                gte_strgb3_g3(packet);
                                gte_ldv0(normals[2]);
                                gte_nccs();
                                LINK_PACKETS(SCRATCHPAD->nextPrim, packet, 8, slot, next, word);
                            }
                        } while (0);
                        gte_strgb(&packet->color3);
                        SCRATCHPAD->nextPrim = packet + 1;
                        code = 0x38000000;
                    }
                } else if (flags & MATERIAL_TEXTURED) {
                    TexturedQuad *packet = SCRATCHPAD->nextPrim;

                    do {
                        gte_stsxy3_ft3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        gte_avsz4();
                        do {
                            gte_stotz(&depth);
                            depth <<= 2;
                        } while (0);
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKET_WITH(packet, 9, order, slot, next, word);
                        gte_ldv0(&face->normal);
                        gte_nccs();
                        SET_FACE_UVS(packet, material, corners, flags, 2);
                    } while (0);
                    gte_strgb(&packet->color);
                    SCRATCHPAD->nextPrim = packet + 1;
                    code = 0x2C000000;
                } else {
                    FlatQuad *packet;

                    do {
                        START_BLEND_PACKET(FlatQuad, packet, flags, word);
                        gte_stsxy3_f3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        gte_avsz4();
                        do {
                            gte_stotz(&depth);
                            depth <<= 2;
                        } while (0);
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        gte_ldv0(&face->normal);
                        gte_nccs();
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                    } while (0);
                    gte_strgb(&packet->color);
                    SCRATCHPAD->nextPrim = packet + 1;
                    code = 0x28000000;
                }
            }
            CLIP_NEAR_FACE(corners, flag, code, slot, next);
        }
        face++;
    } while (--count != 0);
}

/*
 * The colours of the four corners. With lights near, each corner looks for its own (func_80039D50).
 * Each of these was one macro in the original: only then do the ends of the two arms, with their
 * inline assembly, become one in func_800907B0.
 */
#define SHADE_TEXTURED_QUAD(packet, material, corners, normals, colors, flags, near, level, slot,  \
        next, word)                                                                                \
    if (near) {                                                                                    \
        gte_ldv0(normals[0]);                                                                      \
        gte_nccs();                                                                                \
        SET_FACE_UVS(packet, material, corners, flags, 3);                                         \
        gte_strgb(&packet->color0);                                                                \
        gte_strgb(&colors[0]);                                                                     \
        func_80039D50(&corners[1]->position, level);                                               \
        gte_ldv0(normals[1]);                                                                      \
        gte_nccs();                                                                                \
        gte_strgb(&packet->color1);                                                                \
        gte_strgb(&colors[1]);                                                                     \
        func_80039D50(&corners[3]->position, level);                                               \
        gte_ldv0(normals[3]);                                                                      \
        gte_nccs();                                                                                \
        gte_strgb(&packet->color2);                                                                \
        gte_strgb(&colors[2]);                                                                     \
        func_80039D50(&corners[2]->position, level);                                               \
        gte_ldv0(normals[2]);                                                                      \
        gte_nccs();                                                                                \
        LINK_PACKET(packet, 12, slot, next, word);                                                 \
    } else {                                                                                       \
        gte_ldv3(normals[0], normals[1], normals[3]);                                              \
        gte_ncct();                                                                                \
        SET_FACE_UVS(packet, material, corners, flags, 3);                                         \
        gte_strgb3_gt3(packet);                                                                    \
        gte_strgb3(&colors[0], &colors[1], &colors[2]);                                            \
        gte_ldv0(normals[2]);                                                                      \
        gte_nccs();                                                                                \
        LINK_PACKET(packet, 12, slot, next, word);                                                 \
    }

#define SHADE_QUAD(packet, depth, offset, order, corners, normals, colors, near, level, slot,      \
        next, word)                                                                                \
    if (near) {                                                                                    \
        gte_ldv0(normals[0]);                                                                      \
        gte_nccs();                                                                                \
        order = (depth + offset) >> 5;                                                             \
        depth = order;                                                                             \
        do {                                                                                       \
            FIND_SLOT(order, slot);                                                                \
        } while (0);                                                                               \
        gte_strgb(&packet->color0);                                                                \
        gte_strgb(&colors[0]);                                                                     \
        func_80039D50(&corners[1]->position, level);                                               \
        gte_ldv0(normals[1]);                                                                      \
        gte_nccs();                                                                                \
        gte_strgb(&packet->color1);                                                                \
        gte_strgb(&colors[1]);                                                                     \
        func_80039D50(&corners[3]->position, level);                                               \
        gte_ldv0(normals[3]);                                                                      \
        gte_nccs();                                                                                \
        gte_strgb(&packet->color2);                                                                \
        gte_strgb(&colors[2]);                                                                     \
        func_80039D50(&corners[2]->position, level);                                               \
        gte_ldv0(normals[2]);                                                                      \
        gte_nccs();                                                                                \
        LINK_PACKETS(SCRATCHPAD->nextPrim, packet, 8, slot, next, word);                           \
    } else {                                                                                       \
        gte_ldv3(normals[0], normals[1], normals[3]);                                              \
        gte_ncct();                                                                                \
        order = (depth + offset) >> 5;                                                             \
        depth = order;                                                                             \
        do {                                                                                       \
            FIND_SLOT(order, slot);                                                                \
        } while (0);                                                                               \
        gte_strgb3_g3(packet);                                                                     \
        gte_strgb3(&colors[0], &colors[1], &colors[2]);                                            \
        gte_ldv0(normals[2]);                                                                      \
        gte_nccs();                                                                                \
        LINK_PACKETS(SCRATCHPAD->nextPrim, packet, 8, slot, next, word);                           \
    }

/* Draws the faces of a part with light and keeps their colours in SCRATCHPAD->unkA8. */
void func_8008FA38(ModelVertex *vertices, ModelFace *face, s32 count)
{
    ModelVertex *corners[4];
    u32 flag;
    s32 depth;
    s32 objectOffset = D_800DDD58->unk02;
    u32 *colors;
    s32 offset; /* first the distance of the face */
    s32 level;
    s32 near;
    s32 order;
    u32 *slot;
    u32 next;
    u32 word;
    u32 flags;
    Material *material;

    func_80039ACC(0);
    SET_PART_TO_VIEW();
    colors = (u32 *)SCRATCHPAD->unkA8;
    do {
        colors[3] = 0;
        offset = face->distance;
        depth = g_eyeDirection.vx * face->normal.vx + g_eyeDirection.vy * face->normal.vy
            + g_eyeDirection.vz * face->normal.vz + offset;
        if (depth >= 0 || (offset & FACE_BOTH_SIDES)) {
            GET_CORNERS(corners, vertices, face);
            gte_ldv3(corners[0], corners[1], corners[3]);
            gte_rtpt();
            material = face->material;
            flags = material->flags;
            GET_KEPT_FACE_OFFSET(face, depth, objectOffset, flags, offset, &colors[3]);
            level = ((flags >> 24) << 4) | (colors[3] & 0x80000000);
            near = (s8)func_80039D50(&corners[0]->position, level);
            do {
                SET_FACE_COLOR(material, near && !(flags & MATERIAL_SHADED));
            } while (0);
            gte_stflg(&flag);
            flag &= 0x20000;
            if (near || (flags & MATERIAL_SHADED)) {
                SVECTOR *normals[4];

                do {
                    if (!(flags & MATERIAL_SHADED)) {
                        normals[0] = normals[1] = normals[2] = normals[3] = &face->normal;
                    } else {
                        normals[0] = &corners[0]->normal;
                        normals[1] = &corners[1]->normal;
                        normals[2] = &corners[2]->normal;
                        normals[3] = &corners[3]->normal;
                    }
                } while (0);
                if (flags & MATERIAL_TEXTURED) {
                    ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;

                    do {
                        gte_stsxy3_gt3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        gte_avsz4();
                        do {
                            gte_stotz(&depth);
                            depth <<= 2;
                        } while (0);
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        do {
                            FIND_SLOT(order, slot);
                        } while (0);
                        SHADE_TEXTURED_QUAD(packet, material, corners, normals, colors, flags,
                            near, level, slot, next, word);
                    } while (0);
                    KEEP_LAST_COLOR(&colors[3], packet);
                    SCRATCHPAD->nextPrim = packet + 1;
                } else {
                    ShadedQuad *packet;

                    do {
                        START_BLEND_PACKET(ShadedQuad, packet, flags, word);
                        gte_stsxy3_ft3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        gte_avsz4();
                        do {
                            gte_stotz(&depth);
                            depth <<= 2;
                        } while (0);
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        SHADE_QUAD(packet, depth, offset, order, corners, normals, colors, near,
                            level, slot, next, word);
                    } while (0);
                    KEEP_LAST_COLOR(&colors[3], packet);
                    SCRATCHPAD->nextPrim = packet + 1;
                }
            } else if (flags & MATERIAL_TEXTURED) {
                TexturedQuad *packet = SCRATCHPAD->nextPrim;

                do {
                    gte_stsxy3_ft3(packet);
                    gte_ldv0(corners[2]);
                    gte_rtps();
                    gte_avsz4();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    order = (depth + offset) >> 5;
                    depth = order;
                    ADD_PACKET_WITH(packet, 9, order, slot, next, word);
                    gte_ldv0(&face->normal);
                    gte_nccs();
                    SET_FACE_UVS(packet, material, corners, flags, 2);
                } while (0);
                gte_strgb(&packet->color);
                gte_strgb(&colors[0]);
                colors[3] |= 0x40000000;
                SCRATCHPAD->nextPrim = packet + 1;
            } else {
                FlatQuad *packet;

                do {
                    START_BLEND_PACKET(FlatQuad, packet, flags, word);
                    gte_stsxy3_f3(packet);
                    gte_ldv0(corners[2]);
                    gte_rtps();
                    gte_avsz4();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    gte_ldv0(&face->normal);
                    gte_nccs();
                    order = (depth + offset) >> 5;
                    depth = order;
                    ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                } while (0);
                gte_strgb(&packet->color);
                gte_strgb(&colors[0]);
                colors[3] |= 0x40000000;
                SCRATCHPAD->nextPrim = packet + 1;
            }
            CLIP_NEAR_FACE(corners, flag, colors[0] & 0xFC000000, slot, next);
        }
        colors += 4;
        face++;
    } while (--count != 0);
}

/* Draws the faces of a part with the colours that func_8008FA38 has kept. Those that it did not
 * draw, or that are now seen from the other side, get their light here. */
void func_800907B0(ModelVertex *vertices, ModelFace *face, s32 count)
{
    ModelVertex *corners[4];
    u32 flag;
    s32 depth;
    s32 objectOffset = D_800DDD58->unk02;
    u32 *colors;
    u32 *mark; /* the last colour, whose high byte tells what is kept */
    u32 code;
    s32 offset; /* first the distance of the face */
    s32 level;
    s32 near;
    s32 order;
    u32 *slot;
    u32 next;
    u32 word;
    u32 flags;
    Material *material;

    SET_PART_TO_VIEW();
    colors = (u32 *)SCRATCHPAD->unkA8;
    do {
        offset = face->distance;
        depth = g_eyeDirection.vx * face->normal.vx + g_eyeDirection.vy * face->normal.vy
            + g_eyeDirection.vz * face->normal.vz + offset;
        if (depth >= 0 || (offset & FACE_BOTH_SIDES)) {
            GET_CORNERS(corners, vertices, face);
            do {
                gte_ldv3(corners[0], corners[1], corners[3]);
                gte_rtpt();
            } while (0);
            mark = &colors[3];
            material = face->material;
            flags = material->flags;
            do {
                if (!(offset & FACE_BOTH_SIDES)) {
                    offset = (face->normal.pad >> 4) + objectOffset;
                } else if (flags & MATERIAL_BOTH_SIDES) {
                    if (depth < 0) {
                        offset = objectOffset - (face->normal.pad >> 4);
                        if (!(colors[3] & 0x80000000)) {
                            colors[3] = 0x80000000;
                        }
                    } else {
                        offset = (face->normal.pad >> 4) + objectOffset;
                        if (colors[3] & 0x80000000) {
                            colors[3] = 0;
                        }
                    }
                } else {
                    offset = (face->normal.pad >> 4) + objectOffset;
                }
            } while (0);
            if (!(*mark & 0x40000000)) {
                if (!(g_flags & 1)) {
                    gte_SetRotMatrix(&g_viewRotation);
                    func_80039ACC(0);
                    gte_SetRotMatrix(&g_partToView);
                }
                level = ((flags >> 24) << 4) | (*mark & 0x80000000);
                near = (s8)func_80039D50(&corners[0]->position, level);
                do {
                    SET_FACE_COLOR(material, near && !(flags & MATERIAL_SHADED));
                } while (0);
                gte_stflg(&flag);
                flag &= 0x20000;
                if (near || (flags & MATERIAL_SHADED)) {
                    SVECTOR *normals[4];

                    do {
                        if (!(flags & MATERIAL_SHADED)) {
                            normals[0] = normals[1] = normals[2] = normals[3] = &face->normal;
                        } else {
                            normals[0] = &corners[0]->normal;
                            normals[1] = &corners[1]->normal;
                            normals[2] = &corners[2]->normal;
                            normals[3] = &corners[3]->normal;
                        }
                    } while (0);
                    if (flags & MATERIAL_TEXTURED) {
                        ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;

                        do {
                            gte_stsxy3_gt3(packet);
                            gte_ldv0(corners[2]);
                            gte_rtps();
                            gte_avsz4();
                            do {
                                gte_stotz(&depth);
                                depth <<= 2;
                            } while (0);
                            do {
                                gte_stsxy(&packet->xy3);
                            } while (0);
                            order = (depth + offset) >> 5;
                            depth = order;
                            do {
                                FIND_SLOT(order, slot);
                            } while (0);
                            SHADE_TEXTURED_QUAD(packet, material, corners, normals, colors, flags,
                                near, level, slot, next, word);
                        } while (0);
                        KEEP_LAST_COLOR(mark, packet);
                        SCRATCHPAD->nextPrim = packet + 1;
                    } else {
                        ShadedQuad *packet;

                        do {
                            START_BLEND_PACKET(ShadedQuad, packet, flags, word);
                            gte_stsxy3_ft3(packet);
                            gte_ldv0(corners[2]);
                            gte_rtps();
                            gte_avsz4();
                            do {
                                gte_stotz(&depth);
                                depth <<= 2;
                            } while (0);
                            do {
                                gte_stsxy(&packet->xy3);
                            } while (0);
                            SHADE_QUAD(packet, depth, offset, order, corners, normals, colors,
                                near, level, slot, next, word);
                        } while (0);
                        KEEP_LAST_COLOR(mark, packet);
                        SCRATCHPAD->nextPrim = packet + 1;
                    }
                } else if (flags & MATERIAL_TEXTURED) {
                    TexturedQuad *packet = SCRATCHPAD->nextPrim;

                    do {
                        gte_stsxy3_ft3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        gte_avsz4();
                        gte_stotz(&depth);
                        depth <<= 2;
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKET_WITH(packet, 9, order, slot, next, word);
                        gte_ldv0(&face->normal);
                        gte_nccs();
                        SET_FACE_UVS(packet, material, corners, flags, 2);
                    } while (0);
                    gte_strgb(&packet->color);
                    gte_strgb(&colors[0]);
                    *mark |= 0x40000000;
                    SCRATCHPAD->nextPrim = packet + 1;
                } else {
                    FlatQuad *packet;

                    do {
                        START_BLEND_PACKET(FlatQuad, packet, flags, word);
                        gte_stsxy3_f3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        gte_avsz4();
                        gte_stotz(&depth);
                        depth <<= 2;
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        gte_ldv0(&face->normal);
                        gte_nccs();
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                    } while (0);
                    gte_strgb(&packet->color);
                    gte_strgb(&colors[0]);
                    *mark |= 0x40000000;
                    SCRATCHPAD->nextPrim = packet + 1;
                }
            } else {
                code = colors[0] & 0xFC000000;
                gte_stflg(&flag);
                flag &= 0x20000;
                if (code == 0x3C000000) {
                    ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;

                    do {
                        packet->color0 = colors[0];
                        packet->color1 = colors[1];
                        packet->color2 = colors[2];
                        packet->color3 = colors[3];
                        gte_stsxy3_gt3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        SET_FACE_UVS(packet, material, corners, flags, 3);
                        gte_avsz4_b();
                        gte_stotz(&depth);
                        depth <<= 2;
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKET_WITH(packet, 12, order, slot, next, word);
                    } while (0);
                    SCRATCHPAD->nextPrim = packet + 1;
                } else if (code == 0x38000000) {
                    ShadedQuad *packet;

                    do {
                        START_BLEND_PACKET(ShadedQuad, packet, flags, word);
                        gte_stsxy3_ft3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        packet->color0 = colors[0];
                        packet->color1 = colors[1];
                        packet->color2 = colors[2];
                        packet->color3 = colors[3];
                        gte_avsz4_b();
                        gte_stotz(&depth);
                        depth <<= 2;
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 8, order, slot, next, word);
                    } while (0);
                    SCRATCHPAD->nextPrim = packet + 1;
                } else if (code == 0x2C000000) {
                    TexturedQuad *packet = SCRATCHPAD->nextPrim;

                    do {
                        packet->color = colors[0];
                        gte_stsxy3_ft3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        SET_FACE_UVS(packet, material, corners, flags, 2);
                        gte_avsz4_b();
                        gte_stotz(&depth);
                        depth <<= 2;
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKET_WITH(packet, 9, order, slot, next, word);
                    } while (0);
                    SCRATCHPAD->nextPrim = packet + 1;
                } else {
                    FlatQuad *packet;

                    do {
                        START_BLEND_PACKET(FlatQuad, packet, flags, word);
                        gte_stsxy3_f3(packet);
                        gte_ldv0(corners[2]);
                        gte_rtps();
                        packet->color = colors[0];
                        gte_nop();
                        gte_avsz4_b();
                        gte_stotz(&depth);
                        depth <<= 2;
                        do {
                            gte_stsxy(&packet->xy3);
                        } while (0);
                        order = (depth + offset) >> 5;
                        depth = order;
                        ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                    } while (0);
                    SCRATCHPAD->nextPrim = packet + 1;
                }
            }
            CLIP_NEAR_FACE(corners, flag, colors[0] & 0xFC000000, slot, next);
        }
        colors += 4;
        face++;
    } while (--count != 0);
}

/* Draws the faces of a part in one colour, SCRATCHPAD->unkA4, without light. */
void func_80091AAC(ModelVertex *vertices, ModelFace *face, s32 count)
{
    ModelVertex *corners[4];
    s32 depth;
    s32 objectOffset = D_800DDD58->unk02;
    s32 color;
    u32 word; /* the effect, then the words of the packets */
    s32 blend;
    s32 page;
    s32 offset; /* first the distance of the face, last the place of a textured one */
    u32 *slot;
    u32 next;
    u32 flags;
    Material *material;

    func_80039ACC(0);
    SET_PART_TO_VIEW();
    word = SCRATCHPAD->unkA4;
    page = word >> 29;
    color = word & 0xFFFFFF;
    if (page != 0) {
        color |= PACKET_BLEND;
        page = (page - 1) << 5;
        blend = page | MATERIAL_BLEND;
    } else {
        blend = 0;
    }
    do {
        offset = face->distance;
        depth = g_eyeDirection.vx * face->normal.vx + g_eyeDirection.vy * face->normal.vy
            + g_eyeDirection.vz * face->normal.vz + offset;
        if (depth >= 0 || (offset & FACE_BOTH_SIDES)) {
            GET_CORNERS(corners, vertices, face);
            gte_ldv3(corners[0], corners[1], corners[3]);
            gte_rtpt();
            material = SCRATCHPAD->unkAC;
            if (material == NULL) {
                material = face->material;
            }
            flags = material->flags;
            GET_FACE_OFFSET(face, depth, objectOffset, flags, offset);
            if (blend != 0) {
                flags |= blend;
            } else if (material->color & PACKET_BLEND) {
                color |= PACKET_BLEND;
            } else {
                color &= ~PACKET_BLEND;
            }
            if (flags & MATERIAL_TEXTURED) {
                TexturedQuad *packet = SCRATCHPAD->nextPrim;

                gte_stsxy3_ft3(packet);
                gte_ldv0(corners[2]);
                gte_rtps();
                packet->color = color | 0x2C000000;
                gte_avsz4_b();
                gte_stotz(&depth);
                depth <<= 2;
                do {
                    gte_stsxy(&packet->xy3);
                } while (0);
                offset = (depth + offset) >> 5;
                depth = offset;
                ADD_PACKET_WITH(packet, 9, offset, slot, next, word);
                SET_FACE_UVS(packet, material, corners, flags, 2);
                if (blend != 0) {
                    ((POLY_FT4 *)packet)->tpage =
                        (((POLY_FT4 *)packet)->tpage & ~MATERIAL_BLEND_MODE) | page;
                }
                SCRATCHPAD->nextPrim = packet + 1;
            } else {
                FlatQuad *packet;

                /* Macros in one loop, by the place of the branch for depths below 0. */
                do {
                    s32 order;

                    if (flags & MATERIAL_BLEND) {
                        DrawMode *mode = SCRATCHPAD->nextPrim;

                        packet = (FlatQuad *)(mode + 1);
                        word = ((u32)packet & 0xFFFFFF) | 0x1000000;
                        mode->tag = word;
                        word = (flags & MATERIAL_BLEND_MODE) | 0xE1000000;
                        mode->mode = word;
                    } else {
                        packet = SCRATCHPAD->nextPrim;
                    }
                    gte_stsxy3_f3(packet);
                    gte_ldv0(corners[2]);
                    gte_rtps();
                    packet->color = color | 0x28000000;
                    gte_nop();
                    gte_avsz4_b();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    order = (depth + offset) >> 5;
                    depth = order;
                    ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                } while (0);
                SCRATCHPAD->nextPrim = packet + 1;
            }
        }
        face++;
    } while (--count != 0);
}

/* Draws the faces of a part with light, or in one colour if SCRATCHPAD->unkA4 says so. */
void func_80092010(ModelVertex *vertices, ModelFace *face, s32 count)
{
    ModelVertex *corners[4];
    s32 depth;
    s32 objectOffset;
    s32 side;
    s32 offset; /* first the distance of the face */
    s32 level;
    s32 order;
    u32 *slot;
    u32 next;
    u32 word;
    u32 flags;
    Material *material;

    if (SCRATCHPAD->unkA4 & 0x1000000) {
        func_80091AAC(vertices, face, count);
        return;
    }
    objectOffset = D_800DDD58->unk02;
    func_80039ACC(0);
    SET_PART_TO_VIEW();
    do {
        offset = face->distance;
        depth = g_eyeDirection.vx * face->normal.vx + g_eyeDirection.vy * face->normal.vy
            + g_eyeDirection.vz * face->normal.vz + offset;
        if (depth >= 0 || (offset & FACE_BOTH_SIDES)) {
            GET_CORNERS(corners, vertices, face);
            gte_ldv3(corners[0], corners[1], corners[3]);
            gte_rtpt();
            material = SCRATCHPAD->unkAC;
            if (material == NULL) {
                material = face->material;
            }
            flags = material->flags;
            level = (flags >> 24) << 4;
            GET_LIT_FACE_OFFSET(face, depth, objectOffset, flags, offset, level);
            SET_FACE_COLOR(material, 0);
            func_80039D50(&corners[0]->position, level);
            if (flags & FACE_CHECK_SIDE) {
                gte_nclip();
                gte_stopz(&side);
                if (side <= 0) {
                    flags &= ~FACE_CHECK_SIDE;
                }
            }
            if ((flags & (MATERIAL_TEXTURED | MATERIAL_SHADED))
                == (MATERIAL_TEXTURED | MATERIAL_SHADED)) {
                ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;

                gte_stsxy3_gt3(packet);
                gte_ldv0(corners[2]);
                gte_rtps();
                do {
                    SET_FACE_UVS(packet, material, corners, flags, 3);
                    SKIP_FACE_BEHIND(flags, next);
                    gte_avsz4_b();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    gte_ldv3(&corners[0]->normal, &corners[1]->normal, &corners[3]->normal);
                    gte_ncct();
                    order = (depth + offset) >> 5;
                    depth = order;
                    FIND_SLOT(order, slot);
                    gte_strgb3_gt3(packet);
                    gte_ldv0(&corners[2]->normal);
                    gte_nccs();
                    LINK_PACKET(packet, 12, slot, next, word);
                } while (0);
                gte_strgb(&packet->color3);
                SCRATCHPAD->nextPrim = packet + 1;
            } else if ((flags & (MATERIAL_TEXTURED | MATERIAL_SHADED)) == MATERIAL_TEXTURED) {
                TexturedQuad *packet = SCRATCHPAD->nextPrim;

                do {
                    gte_stsxy3_ft3(packet);
                    gte_ldv0(corners[2]);
                    gte_rtps();
                    gte_nop();
                    gte_nop();
                    SKIP_FACE_BEHIND(flags, next);
                    gte_avsz4_b();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    gte_ldv0(&face->normal);
                    gte_nccs();
                    order = (depth + offset) >> 5;
                    depth = order;
                    ADD_PACKET_WITH(packet, 9, order, slot, next, word);
                    SET_FACE_UVS(packet, material, corners, flags, 2);
                } while (0);
                gte_strgb(&packet->color);
                SCRATCHPAD->nextPrim = packet + 1;
            } else if ((flags & (MATERIAL_TEXTURED | MATERIAL_SHADED)) == MATERIAL_SHADED) {
                ShadedQuad *packet;

                do {
                    START_BLEND_PACKET(ShadedQuad, packet, flags, word);
                    gte_stsxy3_ft3(packet);
                    gte_ldv0(corners[2]);
                    gte_rtps();
                    gte_nop();
                    gte_nop();
                    SKIP_FACE_BEHIND(flags, next);
                    gte_avsz4_b();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    gte_ldv3(&corners[0]->normal, &corners[1]->normal, &corners[3]->normal);
                    gte_ncct();
                    order = (depth + offset) >> 5;
                    depth = order;
                    ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 8, order, slot, next, word);
                } while (0);
                gte_strgb3_g3(packet);
                gte_ldv0(&corners[2]->normal);
                gte_nccs();
                gte_strgb(&packet->color3);
                SCRATCHPAD->nextPrim = packet + 1;
            } else {
                FlatQuad *packet;

                do {
                    START_BLEND_PACKET(FlatQuad, packet, flags, word);
                    gte_stsxy3_f3(packet);
                    gte_ldv0(corners[2]);
                    gte_rtps();
                    gte_nop();
                    gte_nop();
                    SKIP_FACE_BEHIND(flags, next);
                    gte_avsz4_b();
                    gte_stotz(&depth);
                    depth <<= 2;
                    do {
                        gte_stsxy(&packet->xy3);
                    } while (0);
                    gte_ldv0(&face->normal);
                    gte_nccs();
                    order = (depth + offset) >> 5;
                    depth = order;
                    ADD_PACKETS_WITH(SCRATCHPAD->nextPrim, packet, 5, order, slot, next, word);
                } while (0);
                gte_strgb(&packet->color);
                SCRATCHPAD->nextPrim = packet + 1;
            }
        }
    next:
        face++;
    } while (--count != 0);
}

/* Draws the shadow of a part: its faces, made flat and scaled from SCRATCHPAD->shadowCenter. The
 * corners wait in what is free of the scratchpad below the stack. */
void func_800929C4(ModelVertex *vertices, ModelFace *face, s32 count)
{
    Vec3 place;
    Vec3 view;
    s32 side;
    s32 depth;
    s32 objectOffset = D_800DDD58->unk02 + 0x40;
    s32 centerX = SCRATCHPAD->shadowCenter.vx << 5;
    s32 centerZ = SCRATCHPAD->shadowCenter.vz << 5;
    s16 scale = SCRATCHPAD->shadowCenter.pad;
    s32 color;
    u8 *stack;
    s32 most; /* that fit below the stack */
    s32 found; /* how many faces wait */
    s32 order;
    SVECTOR *corner;
    u32 *slot;
    void *first;
    FlatQuad *packet;
    u32 effect;

    place.x = g_viewPosition.x - centerX;
    place.z = g_viewPosition.z - centerZ;
    place.x = FixedMul(place.x, scale, 12) + centerX;
    place.y = SCRATCHPAD->shadowCenter.vy << 5;
    place.z = FixedMul(place.z, scale, 12) + centerZ;
    place.x >>= 5;
    place.y >>= 5;
    place.z >>= 5;
    view.x = g_worldToView.t[0] >> 5;
    view.y = g_worldToView.t[1] >> 5;
    view.z = g_worldToView.t[2] >> 5;
    g_eyeDirection.vx = g_viewRotation.m[0][1];
    g_eyeDirection.vy = g_viewRotation.m[1][1];
    g_eyeDirection.vz = g_viewRotation.m[2][1];
    gte_SetLightRow(&g_eyeDirection);
    packet = SCRATCHPAD->nextPrim;
    GET_STACK(stack);
    most = (stack - D_8001C26C) >> 5;
    g_partToView.m[0][0] = g_partMatrix.m[0][0] * scale >> 12;
    g_partToView.m[0][1] = g_partMatrix.m[0][1] * scale >> 12;
    g_partToView.m[0][2] = g_partMatrix.m[0][2] * scale >> 12;
    g_partToView.m[1][0] = 0;
    g_partToView.m[1][1] = 0;
    g_partToView.m[1][2] = 0;
    g_partToView.m[2][0] = g_partMatrix.m[2][0] * scale >> 12;
    g_partToView.m[2][1] = g_partMatrix.m[2][1] * scale >> 12;
    g_partToView.m[2][2] = g_partMatrix.m[2][2] * scale >> 12;
    effect = SCRATCHPAD->unkA4;
    color = effect >> 29;
    if (color != 0) {
        color = (effect & 0xFFFFFF) | 0x2A000000;
    }
again:
    gte_SetRotMatrix(&g_partToView);
    gte_SetTransVector(&place);
    found = 0;
    corner = (SVECTOR *)D_8001C26C;
    do {
        gte_ldsv(&face->normal);
        side = face->material->flags;
        gte_llir_b();
        if (!(side & MATERIAL_BOTH_SIDES)) {
            gte_stlvnl0(&side);
        }
        /* BUG: the compiler doesn't know that `side` has changed, and tests the flags. */
        if (side > 0) {
            do {
                gte_ldv0(&vertices[face->vertices[0]]);
                gte_rt();
                gte_stsv(&corner[0]);
                gte_ldv0(&vertices[face->vertices[1]]);
                gte_rt();
                gte_stsv(&corner[1]);
                gte_ldv0(&vertices[face->vertices[2]]);
                gte_rt();
                gte_stsv(&corner[2]);
                gte_ldv0(&vertices[face->vertices[3]]);
                gte_rt();
                gte_stsv(&corner[3]);
            } while (0);
            found++;
            if (found == most) {
                face++;
                count--;
                break;
            }
            corner += 4;
        }
        face++;
    } while (--count != 0);
    if (found != 0) {
        gte_SetRotMatrix(&g_worldToView);
        gte_SetTransVector(&view);
        corner = (SVECTOR *)D_8001C26C;
        do {
            gte_ldv3(&corner[0], &corner[1], &corner[3]);
            gte_rtpt();
            first = packet;
            if (color != 0) {
                DrawMode *mode = first;

                packet = (FlatQuad *)(mode + 1);
                do {
                    mode->tag = ((u32)packet & 0xFFFFFF) | 0x1000000;
                    mode->mode = 0xE1000040;
                } while (0);
                packet->color = color;
            } else {
                packet->color = 0x28000000;
            }
            gte_stsxy3_f3(packet);
            gte_ldv0(&corner[2]);
            gte_rtps();
            corner += 4;
            gte_nop();
            gte_avsz4_b();
            gte_stotz(&depth);
            do {
                order = ((depth << 2) + objectOffset) >> 5;
                depth = order;
                FIND_SLOT(order, slot)
                } while (0);
            do {
                u32 next = *slot;
                packet->tag = (next & 0xFFFFFF) | 0x5000000;
                *slot = (next & 0xFF000000) | ((u32)first & 0xFFFFFF);
            } while (0);
            gte_stsxy(&packet->xy3);
            packet++;
        } while (--found != 0);
    }
    if (count != 0) {
        goto again;
    }
SCRATCHPAD->nextPrim = packet;
gte_SetLightRow(&g_lightDirections);
}

/* Draws the shadow of an object, a flat square, at g_viewPosition. */
void func_80092FD4(ObjectNode *shadow)
{
    SVECTOR corners[3];
    s32 depth;
    s32 height;
    s32 order;
    s16 width;
    Material *material;
    TexturedQuad *packet;

    WORLD_TO_VIEW(&g_viewPosition, (Vec3 *)g_partToView.t);
    func_8009DC84((RotMatrix *)&g_partToView, shadow->unk60.half[0], shadow->unk60.half[1]);
    gte_ldtr(g_partToView.t[0] >> 5, g_partToView.t[1] >> 5, g_partToView.t[2] >> 5);
    depth = (s16)shadow->unk5C; /* only on its way to width */
    height = (s16)shadow->unk5E;
    width = depth;
    do {
        corners[0].vy = 0;
        corners[1].vy = 0;
        corners[2].vy = 0;
    } while (0);
    corners[0].vx = -width;
    corners[0].vz = -height;
    corners[1].vx = -width;
    corners[1].vz = height;
    corners[2].vx = width;
    corners[2].vz = -height;
    /* These were macros in a loop too: it keeps the instructions in this order. */
    do {
        gte_ldv3(&corners[0], &corners[1], &corners[2]);
    } while (0);
    gte_rtpt();
    material = (Material *)shadow->unk54.word;
    packet = SCRATCHPAD->nextPrim;
    packet->color = material->color | 0x1000000;
    gte_stsxy3_ft3(packet);
    corners[2].vz = height;
    gte_ldv0(&corners[2]);
    gte_rtps();
    SET_QUAD_UVS(packet, material);
    gte_avsz4_b();
    gte_stotz(&depth);
    depth <<= 2;
    do {
        gte_stsxy(&packet->xy3);
    } while (0);
    GET_ORDER(depth, 0x40, order);
    ADD_PACKET(packet, 9, order);
    SCRATCHPAD->nextPrim = packet + 1;
}

/* The other two corners of an upright rectangle, from two opposite ones. */
#define SET_OTHER_CORNERS(a, b, c, d)                                                              \
    do {                                                                                           \
        u32 c_ = ((u16 *)(b))[0] | (((s16 *)(a))[1] << 16);                                        \
        u32 d_ = ((u16 *)(a))[0] | (((s16 *)(b))[1] << 16);                                        \
                                                                                                   \
        *(c) = c_;                                                                                 \
        *(d) = d_;                                                                                 \
    } while (0)

/* The corners of an upright sprite, two of them projected. */
#define SET_UPRIGHT_CORNERS(packet, turn)                                                          \
    do {                                                                                           \
        switch (turn) {                                                                            \
        case 0:                                                                                    \
            gte_stsxy01(&(packet)->xy0, &(packet)->xy3);                                           \
            SET_OTHER_CORNERS(&(packet)->xy0, &(packet)->xy3, &(packet)->xy1, &(packet)->xy2);     \
            break;                                                                                 \
        case 1:                                                                                    \
            gte_stsxy01(&(packet)->xy1, &(packet)->xy2);                                           \
            SET_OTHER_CORNERS(&(packet)->xy2, &(packet)->xy1, &(packet)->xy0, &(packet)->xy3);     \
            break;                                                                                 \
        case 2:                                                                                    \
            gte_stsxy01(&(packet)->xy3, &(packet)->xy0);                                           \
            SET_OTHER_CORNERS(&(packet)->xy0, &(packet)->xy3, &(packet)->xy1, &(packet)->xy2);     \
            break;                                                                                 \
        case 3:                                                                                    \
            gte_stsxy01(&(packet)->xy2, &(packet)->xy1);                                           \
            SET_OTHER_CORNERS(&(packet)->xy2, &(packet)->xy1, &(packet)->xy0, &(packet)->xy3);     \
            break;                                                                                 \
        }                                                                                          \
    } while (0)

/* The corners of a sprite in a packet, and how much of a turn it has: 0 to 3 quarters. A tilted one
 * has three corners projected and still needs the last, an upright one has only two opposite ones. */
#define SET_SPRITE_CORNERS(packet, flags, turn, corner, last)                                      \
    if ((flags) & SPRITE_TILTED) {                                                                 \
        (corner)->vx = -width;                                                                     \
        (corner)->vy = height;                                                                     \
        (corner)->vz = 0;                                                                          \
        switch (turn) {                                                                            \
        case 0:                                                                                    \
            gte_stsxy3(&(packet)->xy0, &(packet)->xy1, &(packet)->xy3);                            \
            gte_ldv0(corner);                                                                      \
            gte_rtps();                                                                            \
            last = (u32 *)&(packet)->xy2;                                                          \
            break;                                                                                 \
        case 1:                                                                                    \
            gte_stsxy3(&(packet)->xy2, &(packet)->xy0, &(packet)->xy1);                            \
            gte_ldv0(corner);                                                                      \
            gte_rtps();                                                                            \
            last = (u32 *)&(packet)->xy3;                                                          \
            break;                                                                                 \
        case 2:                                                                                    \
            gte_stsxy3(&(packet)->xy3, &(packet)->xy2, &(packet)->xy0);                            \
            gte_ldv0(corner);                                                                      \
            gte_rtps();                                                                            \
            last = (u32 *)&(packet)->xy1;                                                          \
            break;                                                                                 \
        case 3:                                                                                    \
            gte_stsxy3(&(packet)->xy1, &(packet)->xy3, &(packet)->xy2);                            \
            gte_ldv0(corner);                                                                      \
            gte_rtps();                                                                            \
            last = (u32 *)&(packet)->xy0;                                                          \
            break;                                                                                 \
        }                                                                                          \
        gte_stsxy(last);                                                                           \
    } else {                                                                                       \
        SET_UPRIGHT_CORNERS(packet, turn);                                                         \
    }

/* Steps of func_80093278 that the original has as macros. */
#define SET_ROTATION(matrix)                                                                       \
    do {                                                                                           \
        gte_SetRotMatrix(matrix);                                                                  \
    } while (0)

#define SET_PART_POSITION()                                                                        \
    do {                                                                                           \
        gte_ldtr(g_partToView.t[0] >> 5, g_partToView.t[1] >> 5, g_partToView.t[2] >> 5);          \
    } while (0)

#define STORE_VECTOR(to)                                                                           \
    do {                                                                                           \
        gte_stsv(to);                                                                              \
    } while (0)

#define SET_SVECTOR(to, x, y, z)                                                                   \
    do {                                                                                           \
        (to)->vx = x;                                                                              \
        (to)->vy = y;                                                                              \
        (to)->vz = z;                                                                              \
    } while (0)

/* An upright rectangle around the middle, as two opposite corners. */
#define SET_OPPOSITE_CORNERS(corners, width, height)                                               \
    do {                                                                                           \
        (corners)[0].vx = width;                                                                   \
        (corners)[0].vy = height;                                                                  \
        (corners)[0].vz = 0;                                                                       \
        (corners)[1].vx = -width;                                                                  \
        (corners)[1].vy = -height;                                                                 \
        (corners)[1].vz = 0;                                                                       \
    } while (0)

/* Words is the distance in words from one set of texture coordinates in the packet to the next. */
#define SET_SPRITE_UVS(packet, material, words)                                                    \
    do {                                                                                           \
        if (!((material)->flags & (MATERIAL_MOVES | MATERIAL_SHINY))) {                            \
            SET_QUAD_UVS(packet, material);                                                        \
        } else {                                                                                   \
            func_8008E61C(material, NULL, &(packet)->uv0, words);                                  \
        }                                                                                          \
    } while (0)

#define FIND_SPRITE_SLOT(order, slot)                                                              \
    do {                                                                                           \
        FIND_SLOT(order, slot);                                                                    \
    } while (0)

#define SET_SLOT(slot, next, packet)                                                               \
    do {                                                                                           \
        *(slot) = ((next) & 0xFF000000) | ((u32)(packet) & 0xFFFFFF);                              \
    } while (0)

/* Puts a packet of so many words at a place in the ordering table. */
#define ADD_SPRITE(packet, slot, next, words)                                                      \
    do {                                                                                           \
        (next) = *(slot);                                                                          \
        (packet)->tag = ((next) & 0xFFFFFF) | ((words) << 24);                                     \
        SET_SLOT(slot, next, packet);                                                              \
    } while (0)

#define LOAD_COLOR(color)                                                                          \
    do {                                                                                           \
        gte_ldrgb(color);                                                                          \
    } while (0)

#define STORE_NEXT_COLOR(to)                                                                       \
    do {                                                                                           \
        gte_strgb(to);                                                                             \
        (to)++;                                                                                    \
    } while (0)

/* Draws a sprite of the object: a flat rectangle that looks at the camera, at g_viewPosition. */
void func_80093278(ObjectNode *node)
{
    SpriteNode *sprite = (SpriteNode *)node;
    union {
        SVECTOR corners[4];
        RotMatrix matrix;
        struct {
            SVECTOR corner;
            SVECTOR normal;
            u32 colors[4];
        } light;
    } work;
    u32 color; /* then what the ordering table had, then the level for the lights */
    s32 depth; /* also the way of blending, and a counter */
    u32 lit;
    s16 width;
    s16 height;
    u16 flags;
    s32 turn;
    s32 angle;
    s32 order;
    u32 *at; /* the last corner, then the place in the ordering table, then the colours */
    Material *material;

    WORLD_TO_VIEW(&g_viewPosition, (Vec3 *)g_partToView.t);
    width = sprite->width;
    height = sprite->height;
    if (*(s32 *)&sprite->place != 0 || sprite->place.vz != 0) {
        MUL_MATRIX0(&sprite->rotation, &g_partToView);
        gte_ldv0(&sprite->place);
        gte_rtv0();
        STORE_VECTOR(&work.corners[0]);
        g_partToView.t[0] += work.corners[0].vx * width >> 2;
        g_partToView.t[1] += work.corners[0].vy * height >> 2;
        g_partToView.t[2] += work.corners[0].vz << 5;
        SET_ROTATION(&g_worldToView);
    }
    SET_PART_POSITION();
    flags = sprite->flags;
    if ((flags & SPRITE_TILTED) || (angle = D_800DDD58->view.unk04) != 0) {
        if (flags & SPRITE_TILTED) {
            func_8009D9D8(&g_partToView, func_8005BD64(g_viewPosition.z - g_eyePosition.z,
                g_viewPosition.x - g_eyePosition.x));
        } else {
            flags |= SPRITE_TILTED;
            func_8009EC3C((RotMatrix *)&g_partToView, -angle + 0x800);
            gte_SetRotMatrix(&g_partToView);
        }
        SET_SVECTOR(&work.corners[0], -width, -height, 0);
        SET_SVECTOR(&work.corners[1], width, -height, 0);
        SET_SVECTOR(&work.corners[2], width, height, 0);
        gte_ldv3(&work.corners[0], &work.corners[1], &work.corners[2]);
    } else {
        gte_ldrotidentity();
        SET_OPPOSITE_CORNERS(work.corners, width, height);
        gte_ldv01(&work.corners[0], &work.corners[1]);
    }
    gte_rtpt();
    material = sprite->material;
    turn = (flags & 0x180) >> 7;
    if ((SCRATCHPAD->unkA4 & 0x1000000) || (flags & SPRITE_FLAT_LIGHT)) {
        u32 *effect;
        POLY_FT4 *packet = SCRATCHPAD->nextPrim;

        SET_SPRITE_UVS((TexturedQuad *)packet, material, 2);
        effect = (u32 *)&g_scratch.unkA4;
        color = material->color;
        if (*effect & 0x1000000) {
            depth = *effect >> 29;
            if (depth != 0) {
                color |= PACKET_BLEND;
                packet->tpage &= ~MATERIAL_BLEND_MODE;
                packet->tpage |= (depth - 1) << 5;
            }
            ((TexturedQuad *)packet)->color = (color & 0xFF000000) | (*effect & 0xFFFFFF);
        } else {
            ((TexturedQuad *)packet)->color = (color & 0xFF000000) | func_80038CA0((CVECTOR *)&color);
        }
        SET_SPRITE_CORNERS((TexturedQuad *)packet, flags, turn, &work.corners[0], at);
        gte_stsz1(&depth);
        order = (depth + D_800DDD58->unk02) >> 5;
        depth = order;
        FIND_SPRITE_SLOT(order, at);
        ADD_SPRITE(packet, at, color, 9);
        SCRATCHPAD->nextPrim = packet + 1;
    } else {
        ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;

        SET_SPRITE_UVS(packet, material, 3);
        SET_SPRITE_CORNERS(packet, flags, turn, &work.corners[0], at);
        gte_stsz1(&depth);
        order = (depth + D_800DDD58->unk02) >> 5;
        depth = order;
        FIND_SPRITE_SLOT(order, at);
        ADD_SPRITE(packet, at, color, 12);
        if (*(s32 *)&sprite->place != 0 || sprite->place.vz != 0) {
            TRANSPOSE_MATRIX((RotMatrix *)&g_worldToView, &work.matrix);
            gte_SetRotMatrix(&work.matrix);
            APPLY_MATRIX(g_partToView.t, &g_viewPosition);
            VEC_ADD(&g_viewPosition, &g_viewPosition, &g_eyePosition);
        }
        color = material->color;
        at = work.light.colors;
        if (flags & SPRITE_TILTED) {
            TRANSPOSE_MATRIX((RotMatrix *)&g_partToView, &work.matrix);
            gte_MulMatrix0(&work.matrix, &g_worldToView, &g_viewRotation);
            func_80039ACC(0);
        } else if (func_80039ACC((color & 0xFFFFFF) == 0x808080 ? 1 : -1) < 0) {
            at = D_800C5FC8;
            if (D_800DDD58->flags & 4) {
                goto lit;
            }
            D_800DDD58->flags |= 4;
        }
        lit = color | 0x10000000;
        LOAD_COLOR(&lit);
        color = (material->flags >> 24) << 4;
        work.light.corner.vz = 0;
        for (depth = 4; depth != 0; depth--) {
            switch (depth) {
            case 4:
                work.light.corner.vx = width;
                work.light.corner.vy = -height;
                work.light.normal.vx = 0x93C;
                work.light.normal.vy = -0x93C;
                work.light.normal.vz = -0x93C;
                break;
            case 3:
                work.light.normal.vx = -0x93C;
                work.light.corner.vx -= (width << 1);
                break;
            case 2:
                work.light.normal.vy = 0x93C;
                work.light.corner.vy += (height << 1);
                break;
            case 1:
                work.light.normal.vx = 0x93C;
                work.light.corner.vx += (width << 1);
                break;
            }
            func_80039D50(&work.light.corner, color);
            gte_ldv0(&work.light.normal);
            gte_nccs();
            STORE_NEXT_COLOR(at);
        }
        at -= 4;
    lit:
        switch (turn) {
        case 0:
            packet->color0 = at[0];
            packet->color1 = at[1];
            packet->color2 = at[2];
            packet->color3 = at[3];
            break;
        case 1:
            packet->color1 = at[0];
            packet->color2 = at[1];
            packet->color3 = at[2];
            packet->color0 = at[3];
            break;
        case 2:
            packet->color2 = at[0];
            packet->color3 = at[1];
            packet->color0 = at[2];
            packet->color1 = at[3];
            break;
        case 3:
            packet->color3 = at[0];
            packet->color0 = at[1];
            packet->color1 = at[2];
            packet->color2 = at[3];
            break;
        }
        SCRATCHPAD->nextPrim = packet + 1;
    }
}

/* Turns a point with a matrix, and leaves the one of the coprocessor as it was. */
#define KEEP_ROTATION(kept)                                                                        \
    do {                                                                                           \
        gte_ReadRotMatrix(kept);                                                                   \
    } while (0)

#define TURN_POINT(matrix, from, to, kept)                                                         \
    do {                                                                                           \
        KEEP_ROTATION(kept);                                                                       \
        gte_SetRotMatrix(matrix);                                                                  \
        gte_ldv0(from);                                                                            \
        gte_rtv0();                                                                                \
        gte_stsv(to);                                                                              \
        SET_ROTATION(kept);                                                                        \
    } while (0)

#define SCALE_POINT(to, scale)                                                                     \
    do {                                                                                           \
        (to)->vx = FixedMul((to)->vx, scale, 12);                                                  \
        (to)->vy = FixedMul((to)->vy, scale, 12);                                                  \
        (to)->vz = FixedMul((to)->vz, scale, 12);                                                  \
    } while (0)

#define SV_SUB(to, a, b)                                                                           \
    {                                                                                              \
        (to)->vx = (a)->vx - (b)->vx;                                                              \
        (to)->vy = (a)->vy - (b)->vy;                                                              \
        (to)->vz = (a)->vz - (b)->vz;                                                              \
    }

/* Brings a point of a step from the thing as it was to the thing as it is now. */
#define FOLLOW_THING(point, place)                                                                 \
    do {                                                                                           \
        TURN_POINT(&trail->steps->matrix, point, place, &kept);                                    \
        SV_ADD(place, place, &moved);                                                              \
        TURN_POINT(&g_viewRotation, place, point, &kept);                                          \
    } while (0)

/* Moves a point that is dragged along to a part of its last distance from the vertex. */
#define DRAG_POINT(point, vertex)                                                                  \
    if (starts) {                                                                                  \
        *(point) = (vertex)->position;                                                             \
    } else {                                                                                       \
        s32 part_;                                                                                 \
                                                                                                   \
        FOLLOW_THING(point, &place);                                                               \
        SV_SUB(&place, point, &(vertex)->position);                                                \
        part_ = FixedMul(scale, scale, 12);                                                        \
        SCALE_POINT(&place, part_);                                                                \
        SV_ADD(point, &(vertex)->position, &place);                                                \
    }

/* Moves a point by a vector. The sums are made first. */
#define MOVE_POINT(point, by)                                                                      \
    do {                                                                                           \
        s32 x_ = (point)->x + (by)->x;                                                             \
        s32 y_ = (point)->y + (by)->y;                                                             \
        s32 z_ = (point)->z + (by)->z;                                                             \
                                                                                                   \
        (point)->x = x_;                                                                           \
        (point)->y = y_;                                                                           \
        (point)->z = z_;                                                                           \
    } while (0)

/* The edge of a trail at a step: from its start to a part of the way to its end. `view_` is the
 * position of the matrix first, then the matrix: registers show that one pointer was used. */
#define PROJECT_STEP(step)                                                                         \
    {                                                                                              \
        void *view_;                                                                               \
                                                                                                   \
        SET_ROTATION(&g_worldToView);                                                              \
        APPLY_MATRIX((step)->matrix.t, g_partToView.t);                                            \
        view_ = g_partToView.t;                                                                    \
        MOVE_POINT((Vec3 *)view_, (Vec3 *)g_worldToView.t);                                        \
        view_ = &g_partToView;                                                                     \
        gte_SetRotMatrix(MulRotMatrix0(&(step)->matrix, view_));                                   \
        SET_PART_POSITION();                                                                       \
        SV_SUB(&place, &(step)->end, &(step)->start);                                              \
        SCALE_POINT(&place, scale);                                                                \
        SV_ADD(&place, &place, &(step)->start);                                                    \
        gte_ldv01(&(step)->start, &place);                                                         \
        gte_rtpt();                                                                                \
    }

/* How far the start of the trail is behind the thing itself. */
#define GET_MOVED(moved, steps)                                                                    \
    do {                                                                                           \
        (moved)->vx = ((steps)->matrix.t[0] - g_viewPosition.x) >> 5;                              \
        (moved)->vy = ((steps)->matrix.t[1] - g_viewPosition.y) >> 5;                              \
        (moved)->vz = ((steps)->matrix.t[2] - g_viewPosition.z) >> 5;                              \
    } while (0)

/* As ADD_SPRITE, but without the inner macro. */
#define ADD_EDGE(packet, slot, next, words)                                                        \
    do {                                                                                           \
        (next) = *(slot);                                                                          \
        (packet)->tag = ((next) & 0xFFFFFF) | ((words) << 24);                                     \
        *(slot) = ((next) & 0xFF000000) | ((u32)(packet) & 0xFFFFFF);                              \
    } while (0)

/* The two color words of an edge: a grey. */
#define SHADE_EDGE(a, b, code, shade)                                                              \
    {                                                                                              \
        s32 level_ = (shade) >> 12;                                                                \
                                                                                                   \
        (b) = (a) = (code) | (((level_ & 0xFF) << 16) | ((level_ & 0xFF) << 8) | level_);          \
    }

/* Draws a trail. One that follows a model has its faces, the others are a ribbon through the steps. */
void func_800942EC(Trail *trail, ModelVertex *vertices, ModelFace *face)
{
    SVECTOR place;
    SVECTOR moved;
    ModelVertex *corners[4];
    RotMatrix kept;
    s32 i;
    s32 scale;
    s32 order; /* also the flags of the material */
    u32 *slot;
    Material *material;

    if (trail->flags & 2) {
        s32 depth;
        u32 next;
        s8 starts;
        s32 length;
        TrailStep *step;
        TexturedQuad *packet;

        if (vertices == NULL) {
            return;
        }
        length = trail->length;
        starts = -trail->next == length - 1;
        step = trail->steps;
        i = length;
        TRANSPOSE_MATRIX((RotMatrix *)&g_partMatrix, &g_viewRotation);
        SET_ROTATION(&D_800DDD58->toView);
        APPLY_MATRIX(&g_viewPosition, (Vec3 *)g_partToView.t);
        VEC_ADD((Vec3 *)g_partToView.t, (Vec3 *)g_partToView.t, (Vec3 *)D_800DDD58->toView.t);
        SET_PART_POSITION();
        gte_MulMatrix0(&D_800DDD58->toView, &g_partMatrix, &g_partToView);
        gte_SetRotMatrix(&g_partToView);
        GET_MOVED(&moved, trail->steps);
        gte_ldv01(&vertices[face->vertices[0]], &vertices[face->vertices[1]]);
        gte_rtpt();
        packet = SCRATCHPAD->nextPrim;
        gte_stsxy01(&packet->xy0, &packet->xy1);
        scale = 0x999;
        do {
            scale += trail->scaleStep;
            DRAG_POINT(&step->start, &vertices[face->vertices[2]]);
            DRAG_POINT(&step->end, &vertices[face->vertices[3]]);
            gte_ldv01(&step->start, &step->end);
            gte_rtpt();
            gte_stsxy01(&packet->xy3, &packet->xy2);
            gte_stsz1(&depth);
            order = (depth + D_800DDD58->unk02) >> 5;
            depth = order;
            FIND_SPRITE_SLOT(order, slot);
            ADD_SPRITE(packet, slot, next, 9);
            material = face->material;
            packet->color = (material->color & 0x2FFFFFF) | 0x2C000000;
            order = material->flags;
            GET_CORNERS(corners, vertices, face);
            SET_FACE_UVS(packet, material, corners, order, 2);
            packet++;
            face++;
            step++;
            packet->xy0 = packet[-1].xy2;
            packet->xy1 = packet[-1].xy3;
        } while (--i != 0);
        trail->steps->matrix = g_partMatrix;
        SCRATCHPAD->nextPrim = packet;
    } else {
        s32 depth;
        u32 next;
        s32 left;
        s32 start;
        s32 count;
        s32 shade;
        u32 code;
        s32 *parts;
        ShadedTexturedQuad *packet;

        start = trail->next;
        i = start;
        if (i < 0) {
            i = 0;
        }
        if (i == trail->current) {
            return;
        }
        shade = 0;
        scale = 0;
        left = trail->length - 1;
        count = start;
        if (count >= 0) {
            count = 0;
        } else {
            count = -count + 1;
        }
        while (trail->steps[i].start.pad == 0) {
            count++;
            if (++i == trail->length) {
                i = 0;
            }
            if (i == trail->current) {
                return;
            }
        }
        if (count != 0) {
            scale += trail->scaleStep * count;
            shade += trail->shadeStep * count;
            left -= count;
        }
        PROJECT_STEP(&trail->steps[i]);
        packet = SCRATCHPAD->nextPrim;
        gte_stsxy01(&packet->xy0, &packet->xy2);
        do { /* a macro in the original: the load ends here */
            material = trail->material;
        } while (0);
        order = material->flags;
        code = 0x3C000000;
        if (order & MATERIAL_BLEND) {
            code = 0x3E000000;
        }
        do {
            left--;
            SHADE_EDGE(packet->color0, packet->color2, code, shade);
            scale += trail->scaleStep;
            shade += trail->shadeStep;
            if (++i == trail->length) {
                i = 0;
            }
            if (trail->steps[i].start.pad != 0) {
                PROJECT_STEP(&trail->steps[i]);
                gte_stsxy01(&packet->xy1, &packet->xy3);
                gte_stsz1(&depth);
                order = (depth + D_800DDD58->unk02) >> 5;
                depth = order;
                FIND_SLOT(order, slot);
                ADD_EDGE(packet, slot, next, 12);
                SHADE_EDGE(packet->color1, packet->color3, code, shade);
                parts = trail->parts;
                if (parts != NULL) {
                    count = parts[-1];
                    do {
                        func_80034B4C(parts, left);
                        parts++;
                    } while (--count != 0);
                }
                SET_SPRITE_UVS(packet, material, 3);
                packet++;
                packet->xy0 = packet[-1].xy1;
                packet->xy2 = packet[-1].xy3;
            }
        } while (i != trail->current);
        SCRATCHPAD->nextPrim = packet;
    }
}

#define SCREEN_XY(x, y) (((x) & 0xFFFF) | ((y) << 16))

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_800957C4);
#else
/* What is left: the end of the two arms is shared here and separate in the original. Tried
 * continue, the arms the other way round, one store after both, and an unprototyped call. */
/* Lists the four slots of the save file, two by two. */
void func_800957C4(s32 colour)
{
    char text[0x20];
    char *names[2];
    s32 x;
    s32 y;
    s32 i;

    for (i = 0; i < SAVE_SLOTS; i++) {
        x = i & 1 ? 231 : 84;
        y = i < 2 ? 66 : 137;
        if (D_800E0AF8.choice == i) {
            D_800DE994 = colour;
        } else {
            D_800DE994 = 0x55;
        }
        if (D_800E0AF8.labels[i].unk00 != -1) {
            sprintf(text, D_800DE6D4, D_800E0AF8.labels[i].unk00 - 199,
                    func_80038504(D_800E0AF8.labels[i].unk00));
            func_800986F0(SCREEN_XY(x, y), text, 1, D_8011BF48);
            if (D_800E0AF8.labels[i].round < 0) {
                sprintf(text, "Completed");
            } else {
                sprintf(text, "Turn: %d", D_800E0AF8.labels[i].round);
            }
            y += 10;
            func_800986F0(SCREEN_XY(x, y), text, 1, D_8011BF48);
            func_80060A04(D_800E0AF8.labels[i].unk04, (s32 *)names);
            y += 10;
            D_800DE994 = 0x80803C3C;
            func_800986F0(SCREEN_XY(x, y), names[0], 1, D_8011BF48);
            y += 10;
            D_800DE994 = 0x803C3C80;
            func_800986F0(SCREEN_XY(x, y), names[1], 1, D_8011BF48);
            D_800DE994 = 0;
        } else {
            y += 15;
            func_800986F0(SCREEN_XY(x, y), "(UNUSED)", 1, D_8011BF48);
            D_800DE994 = 0;
        }
    }
}
#endif

/* Closes the memory card's screen. */
void func_800959F4(void)
{
    func_80037624();
    if ((g_flags2 & 4) && (g_flags2 & 0x440000)) {
        g_flags |= 0x40;
    }
    if (g_flags2 & 0x400000) {
        if (!(g_flags & 0x8000)) {
            g_flags |= 0x8040;
        }
    } else {
        if (g_flags & 0x8000) {
            func_80037600(0x21, D_800DE9A4 + 0x26800);
        }
        if (!(g_flags2 & 0x40000)) {
            func_80037710(0);
        }
        func_8005AFEC(0);
        if (g_flags & 0x8000) {
            while (!func_8009CDA0()) {
            }
            D_800DE9A8 = D_800DE998 + func_8009CED0(0);
            func_8005D1B4(1);
        }
    }
    D_800E0AF8.buffer = NULL;
    g_flags2 &= ~0xC;
}

/* Plays the sound for what the menu has just done. */
void func_80095B5C(void)
{
    SfxBank *bank;
    s32 program;

    if (D_800E0AF8.unk08 != D_800E0AF8.unk09) {
        D_800E0AF8.unk09 = D_800E0AF8.unk08;
        switch (D_800E0AF8.unk08) {
        case 0:
            if (g_flags & 0x8000) {
                func_8005CBDC(D_800DE8E0, 3);
            } else {
                func_8005CBDC(D_800DE9B0, 0x1A);
            }
            break;
        case 3:
            if (g_flags & 0x8000) {
                func_8005CBDC(D_800DE8E0, 1);
            } else {
                func_8005CBDC(D_800DE9B0, 0x19);
            }
            break;
        case 1:
            if (g_flags & 0x8000) {
                func_8005CBDC(D_800DE8E0, 0);
            } else {
                func_8005CBDC(D_800DE9B0, 0x18);
            }
            break;
        case 2:
            func_8005CBDC(D_800DE9B0, 0x17);
            break;
        }
    }
    func_8005CA00();
}

/* Opens the screen to load a match. */
void func_80095C98(s32 player)
{
    if (g_flags & 0xC) {
        player = 0;
    }
    D_800E0AF8.player = player;
    g_flags2 |= 0x1000000;
}

/* Opens the screen to save the match. */
void func_80095CDC(s32 player)
{
    if (g_flags & 0xC) {
        player = 0;
    }
    D_800E0AF8.player = player;
    g_flags2 |= 0x800000;
}
