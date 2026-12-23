#ifndef RENDER_H
#define RENDER_H

#include "gte.h"
#include "scratch.h"
#include "sdk.h"
#include "world.h"
#include "u_8001D088.h"
#include "random_trig.h"

/* What the functions that draw models share. */

extern RotMatrix g_viewRotation;  /* the light and the eye are turned by it */
extern Vec3 g_viewPosition;       /* of the thing that is drawn */
extern MATRIX g_partMatrix;       /* from the part that is drawn to the world, */
extern MATRIX g_partToView;       /* and from it to what the camera sees */
extern MATRIX g_worldToView;
extern Vec3 g_eyePosition;
extern SVECTOR g_eyeDirection;    /* from the part, in its own axes */

/* Color word of a packet: the primitive shows what is behind it. */
#define PACKET_BLEND 0x2000000

/* ModelFace.distance: the face is drawn from behind too. */
#define FACE_BOTH_SIDES 1

/* Material.flags, as far as they are known */
#define MATERIAL_BOTH_SIDES 0x01 /* a face that is seen from behind counts as in front */
#define MATERIAL_SHADED 0x02 /* a light for each corner */
#define MATERIAL_TEXTURED 0x04
#define MATERIAL_FLIP_X 0x08
#define MATERIAL_FLIP_Y 0x10
#define MATERIAL_BLEND_MODE 0x60 /* as in the texture page of a packet */
#define MATERIAL_BLEND 0x80
#define MATERIAL_SHINY 0x400 /* the texture shows what is around the thing */
#define MATERIAL_VERTEX_UVS 0x1000
#define MATERIAL_MOVES 0x1E000
#define FACE_CHECK_SIDE 0x40000 /* set while drawing */
#define MATERIAL_CORNERS (MATERIAL_SHINY | MATERIAL_VERTEX_UVS | MATERIAL_MOVES)

/* A POLY_FT4, by words. */
typedef struct {
    u32 tag;
    u32 color;
    u32 xy0;
    u32 uv0;
    u32 xy1;
    u32 uv1;
    u32 xy2;
    u32 uv2;
    u32 xy3;
    u32 uv3;
} TexturedQuad;

/* A POLY_G4, by words. */
typedef struct {
    u32 tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
    u32 color3;
    u32 xy3;
} ShadedQuad;

/* A POLY_GT4, by words. */
typedef struct {
    u32 tag;
    u32 color0;
    u32 xy0;
    u32 uv0;
    u32 color1;
    u32 xy1;
    u32 uv1;
    u32 color2;
    u32 xy2;
    u32 uv2;
    u32 color3;
    u32 xy3;
    u32 uv3;
} ShadedTexturedQuad;

/* A POLY_F4, by words. */
typedef struct {
    u32 tag;
    u32 color;
    u32 xy0;
    u32 xy1;
    u32 xy2;
    u32 xy3;
} FlatQuad;

/* Sets how the packets after it blend. */
typedef struct {
    u32 tag;
    u32 mode;
} DrawMode;

/* Which faces of an object a part has. It starts at ObjectNode.unk54. */
typedef struct {
    s32 unk00;
    void *unk04;
    s16 firstFace;
    s16 faceCount;
} NodeFaces;

/* Turns a vector with the matrix that is in the coprocessor. */
#define APPLY_MATRIX(from, to)                                                \
    do {                                                                      \
        ApplyRotMatrixLV((VECTOR *)(from), (VECTOR *)(to));                   \
    } while (0)

/* The place of a point in the view. */
#define WORLD_TO_VIEW(from, to)                                               \
    do {                                                                      \
        gte_SetRotMatrix(&g_worldToView);                                     \
    } while (0);                                                              \
    APPLY_MATRIX(from, to);                                                   \
    VEC_ADD(to, to, (Vec3 *)g_worldToView.t)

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

#define ORDER_LENGTH 0x800

#define SET_QUAD_UVS(packet, material)                                        \
    do {                                                                      \
        (packet)->uv0 = (material)->u.uv[0];                                    \
        (packet)->uv1 = (material)->u.uv[1];                                    \
        (packet)->uv3 = (material)->u.uv[2];                                    \
        (packet)->uv2 = (material)->u.uv[3];                                    \
    } while (0)

/* The same for a material that may move or shine. The words of a corner are `step` apart. */
#define SET_FACE_UVS(packet, material, corners, flags, step)                  \
    do {                                                                      \
        if (!((flags) & MATERIAL_CORNERS)) {                                  \
            SET_QUAD_UVS(packet, material);                                   \
        } else {                                                              \
            SetMovingTextureUVs(material, corners, &(packet)->uv0, step);           \
        }                                                                     \
    } while (0)

/* The last corner's color. Among the four that are kept, it has marks in the high byte. */
#define KEEP_LAST_COLOR(last, packet)                                         \
    do {                                                                      \
        u32 mark_;                                                            \
                                                                              \
        gte_strgb(&(packet)->color3);                                         \
        mark_ = *(last) | 0x40000000;                                         \
        *(last) = mark_ | ((packet)->color3 & 0xFFFFFF);                      \
    } while (0)

/* The place in the ordering table for a depth of the coprocessor (times 4), so much further back. */
#define GET_ORDER(depth, offset, order)                                       \
    do {                                                                      \
        s32 near_ = (depth) + (offset);                                       \
                                                                              \
        near_ += g_drawCamera->unk02;                                           \
        (order) = near_ >> 5;                                                 \
        (depth) = (order);                                                    \
    } while (0)

/* The place in the ordering table for a depth, or the first or last one if it is outside. */
#define FIND_SLOT(order, slot)                                                \
    if ((u32)(order) >= ORDER_LENGTH) {                                       \
        if ((order) < 0) {                                                    \
            (slot) = SCRATCHPAD->orderingTable;                               \
        } else {                                                              \
            (slot) = &SCRATCHPAD->orderingTable[ORDER_LENGTH - 1];            \
        }                                                                     \
    } else {                                                                  \
        (slot) = &SCRATCHPAD->orderingTable[order];                           \
    }

/* Puts packets that follow each other in the ordering table. The last one has so many words. */
#define ADD_PACKETS(packet, last, words, depth)                               \
    do {                                                                      \
        u32 *slot_;                                                           \
        u32 next_;                                                            \
                                                                              \
        FIND_SLOT(depth, slot_)                                               \
        next_ = *slot_;                                                       \
        (last)->tag = (next_ & 0xFFFFFF) | ((words) << 24);                   \
        *slot_ = (next_ & 0xFF000000) | ((u32)(packet) & 0xFFFFFF);           \
    } while (0)

#define ADD_PACKET(packet, words, depth) ADD_PACKETS(packet, packet, words, depth)

/* Has the coprocessor turn points of the current part to the view. */
#define SET_PART_TO_VIEW()                                                    \
    do {                                                                      \
        gte_SetRotMatrix(&g_partToView);                                      \
        gte_ldtr(g_partToView.t[0] >> 5, g_partToView.t[1] >> 5,              \
            g_partToView.t[2] >> 5);                                          \
    } while (0)

#define GET_CORNERS(corners, vertices, face)                                  \
    do {                                                                      \
        (corners)[0] = &(vertices)[(face)->vertices[0]];                      \
        (corners)[1] = &(vertices)[(face)->vertices[1]];                      \
        (corners)[2] = &(vertices)[(face)->vertices[2]];                      \
        (corners)[3] = &(vertices)[(face)->vertices[3]];                      \
    } while (0)

/*
 * How far a face goes to the back, on top of what the whole object does. `offset` comes in as
 * ModelFace.distance; `side` is below 0 if the face is seen from behind.
 */
#define GET_FACE_OFFSET(face, side, base, flags, offset)                      \
    do {                                                                      \
        if (!((offset) & FACE_BOTH_SIDES)) {                                  \
            (offset) = ((face)->normal.pad >> 4) + (base);                    \
        } else if ((flags) & MATERIAL_BOTH_SIDES) {                           \
            do {                                                              \
                if ((side) < 0) {                                             \
                    (offset) = (base) - ((face)->normal.pad >> 4);            \
                } else {                                                      \
                    (offset) = ((face)->normal.pad >> 4) + (base);            \
                }                                                             \
            } while (0);                                                      \
        } else {                                                              \
            (flags) |= FACE_CHECK_SIDE;                                       \
            (offset) = ((face)->normal.pad >> 4) + (base);                    \
        }                                                                     \
    } while (0)

/* The same for a face that takes light: `level` gets a mark if it is seen from behind. */
#define GET_LIT_FACE_OFFSET(face, side, base, flags, offset, level)           \
    do {                                                                      \
        if (!((offset) & FACE_BOTH_SIDES)) {                                  \
            (offset) = ((face)->normal.pad >> 4) + (base);                    \
        } else if ((flags) & MATERIAL_BOTH_SIDES) {                           \
            do {                                                              \
                if ((side) < 0) {                                             \
                    (level) |= 0x80000000;                                    \
                    (offset) = (base) - ((face)->normal.pad >> 4);            \
                } else {                                                      \
                    (offset) = ((face)->normal.pad >> 4) + (base);            \
                }                                                             \
            } while (0);                                                      \
        } else {                                                              \
            (flags) |= FACE_CHECK_SIDE;                                       \
            (offset) = ((face)->normal.pad >> 4) + (base);                    \
        }                                                                     \
    } while (0)

/* The same with a mark that is kept in memory, and without the check on the screen. */
#define GET_KEPT_FACE_OFFSET(face, side, base, flags, offset, mark)           \
    do {                                                                      \
        if (!((offset) & FACE_BOTH_SIDES)) {                                  \
            (offset) = ((face)->normal.pad >> 4) + (base);                    \
        } else if ((flags) & MATERIAL_BOTH_SIDES) {                           \
            do {                                                              \
                if ((side) < 0) {                                             \
                    (offset) = (base) - ((face)->normal.pad >> 4);            \
                    *(mark) = 0x80000000;                                     \
                } else {                                                      \
                    (offset) = ((face)->normal.pad >> 4) + (base);            \
                }                                                             \
            } while (0);                                                      \
        } else {                                                              \
            (offset) = ((face)->normal.pad >> 4) + (base);                    \
        }                                                                     \
    } while (0)

/* Gives the coprocessor the color that the light falls on. `extra` is the effect of the lights near
 * the first corner; faces that don't look at it pass 0, and only the place of `color_` on the stack
 * is left of it. */
#define SET_FACE_COLOR(material, extra)                                       \
    if (extra) {                                                              \
        u32 color_ = (material)->color | 0x10000000;                          \
                                                                              \
        gte_ldrgb(&color_);                                                   \
    } else {                                                                  \
        gte_ldrgb(&(material)->color);                                        \
    }

/* Leaves out a face that turns out to be seen from behind once it is on the screen. */
#define SKIP_FACE_BEHIND(flags, label)                                        \
    if ((flags) & FACE_CHECK_SIDE) {                                          \
        s32 side_;                                                            \
                                                                              \
        gte_nclip();                                                          \
        gte_stopz(&side_);                                                    \
        if (side_ <= 0) {                                                     \
            goto label;                                                       \
        }                                                                     \
    }

/* A packet with the shape `type`, after one that sets how it blends if the material asks for it. */
#define START_BLEND_PACKET(type, packet, flags, word)                         \
    if ((flags) & MATERIAL_BLEND) {                                           \
        DrawMode *mode_ = SCRATCHPAD->nextPrim;                               \
                                                                              \
        (packet) = (type *)(mode_ + 1);                                       \
        (word) = ((u32)(packet) & 0xFFFFFF) | 0x1000000;                      \
        mode_->tag = (word);                                                  \
        (word) = ((flags) & MATERIAL_BLEND_MODE) | 0xE1000000;                \
        mode_->mode = (word);                                                 \
    } else {                                                                  \
        (packet) = SCRATCHPAD->nextPrim;                                      \
    }

/* The same two steps with the variables of the caller, for one packet and for several. */
#define LINK_PACKET(packet, words, slot, next, word)                          \
    do {                                                                      \
        (next) = *(slot);                                                     \
        (word) = ((next) & 0xFFFFFF) | ((words) << 24);                       \
        (packet)->tag = (word);                                               \
        *(slot) = ((next) & 0xFF000000) | ((u32)(packet) & 0xFFFFFF);         \
    } while (0)

#define ADD_PACKET_WITH(packet, words, order, slot, next, word)               \
    do {                                                                      \
        FIND_SLOT(order, slot)                                                \
        (next) = *(slot);                                                     \
        (word) = ((next) & 0xFFFFFF) | ((words) << 24);                       \
        (packet)->tag = (word);                                               \
        *(slot) = ((next) & 0xFF000000) | ((u32)(packet) & 0xFFFFFF);         \
    } while (0)

#define LINK_PACKETS(packet, last, words, slot, next, word)                   \
    do {                                                                      \
        u32 first_;                                                           \
                                                                              \
        (next) = *(slot);                                                     \
        first_ = (u32)(packet);                                               \
        (word) = ((next) & 0xFFFFFF) | ((words) << 24);                       \
        (last)->tag = (word);                                                 \
        *(slot) = ((next) & 0xFF000000) | (first_ & 0xFFFFFF);                \
    } while (0)

#define ADD_PACKETS_WITH(packet, last, words, order, slot, next, word)        \
    do {                                                                      \
        FIND_SLOT(order, slot)                                                \
    } while (0);                                                              \
    LINK_PACKETS(packet, last, words, slot, next, word)

/*
 * For a face that is near: cuts it at the front, and takes its packet out of the
 * ordering table again if that didn't draw it. `next` is what the table had before.
 */
#define CLIP_NEAR_FACE(corners, flag, code,  slot, next)                     \
    do {                                                                      \
        if ((flag) == 0) {                                                    \
            gte_stflg(&(flag));                                               \
            (flag) &= 0x20000;                                                \
        }                                                                     \
        if ((slot) > &SCRATCHPAD->orderingTable[10]) {                        \
            if ((slot) > &SCRATCHPAD->orderingTable[200]) {                   \
                break;                                                        \
            }                                                                 \
            ClipNearFace(corners, flag, code);                                \
            if (SCRATCHPAD->done != 0) {                                      \
                break;                                                        \
            }                                                                 \
        }                                                                     \
        *(slot) = (next);                                                     \
    } while (0)

void SubdivideNearFace(void);
extern Material *g_shineMaterial; /* what a shiny face shows */

s32 TurnLightsToView(s32 count);
s32 SetNearbyLightMatrix(SVECTOR *position, s32 level);
void SetMovingTextureUVs(Material *material, ModelVertex **corners, u32 *uvs, s32 step);
void DrawUnlitFaces(ModelVertex *vertices, ModelFace *face, s32 count);
void DrawModelFaces(ModelVertex *vertices, ModelFace *face, s32 count);
void DrawFacesKeepingColors(ModelVertex *vertices, ModelFace *face, s32 count);
void DrawFacesWithKeptColors(ModelVertex *vertices, ModelFace *face, s32 count);
void DrawPartShadow(ModelVertex *vertices, ModelFace *face, s32 count);

#endif
