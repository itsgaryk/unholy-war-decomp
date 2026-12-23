#include "common.h"
#include "gte.h"
#include "render.h"
#include "u_8001D088.h"
#include "u_8001D494.h"
#include "u_8002B57C.h"
#include "u_80034748.h"
#include "u_800634F0.h"
#include "u_80040028.h"
#include "u_800539F8.h"
#include "u_8003427C.h"
#include "u_80038CA0.h"
#include "u_8004D55C.h"
#include "u_8005CCB0.h"
#include "effects.h"
#include "u_8009D838.h"

Object *D_800DE70C; /* the one that is drawn */

/* The matrix that turns a part that g_partMatrix puts at g_viewPosition into the view, and the way
 * from the part to the eye. */
#define GET_PART_VIEW(eye)                                                    \
    gte_ldclmv(&g_partMatrix.m[0][0]);                                        \
    gte_rtir();                                                               \
    (eye).vx = (g_eyePosition.x - g_partMatrix.t[0]) >> 8;                    \
    gte_stclmv(&g_partToView.m[0][0]);                                        \
    gte_ldclmv(&g_partMatrix.m[0][1]);                                        \
    gte_rtir();                                                               \
    (eye).vy = (g_eyePosition.y - g_partMatrix.t[1]) >> 8;                    \
    gte_stclmv(&g_partToView.m[0][1]);                                        \
    gte_ldclmv(&g_partMatrix.m[0][2]);                                        \
    gte_rtir();                                                               \
    (eye).vz = (g_eyePosition.z - g_partMatrix.t[2]) >> 8;                    \
    gte_stclmv(&g_partToView.m[0][2]);                                        \
    TRANSPOSE((RotMatrix *)&g_partMatrix, &g_viewRotation)

/* The direction from which a part is seen, as the part has it. */
#define TURN_EYE(eye)                                                         \
    gte_SetRotMatrix(&g_viewRotation);                                        \
    gte_ldv0(&(eye));                                                         \
    gte_rtv0();                                                               \
    do {                                                                      \
        gte_stsv(&g_eyeDirection);                                            \
    } while (0)

/* Sets the matrices for a part, and finds the direction from which it is seen. */
#define SET_PART_VIEW(eye)                                                    \
    do {                                                                      \
        do {                                                                  \
            WORLD_TO_VIEW(&g_viewPosition, (Vec3 *)g_partToView.t);           \
        } while (0);                                                          \
        GET_PART_VIEW(eye);                                                   \
    } while (0);                                                              \
    TURN_EYE(eye)

/* The part of another model that is at the same place in it as this one in its own. */
#define SAME_PART(model, object, part)                                        \
    ((MeshPart *)((s32)(model) + ((s32)(part) - (s32)(object))))

/* The animation that gives a part its shape, and the frame in it. */
#define GET_PART_ANIM(part, frame, anim)                                                      \
    do {                                                                                      \
        if (D_800DE70C->unkA4.value & 1) {                                                    \
            anim = D_800DE70C->unk7C;                                                         \
        } else {                                                                              \
            anim = ((Anim **)D_800DE70C->unk7C)[((part)->place >> 4) & 0xFF];                 \
        }                                                                                     \
        frame = (part)->place >> 12;                                                          \
    } while (0)

/* Gives a part of a model the shape that a track has. The number of the track is copied: without
 * that its offset would be moved out of the loop over the cameras. */
#define SHAPE_MODEL_PART(frame, anim, track, index, model, part)                              \
    index = track;                                                                            \
    if (index >= 0 && (model)->unk80 != 0) {                                                  \
        func_8002ECE0(frame, &anim->tracks[4][index], (Mesh *)(model), part);                 \
    }

/* Draws the faces of one part of an object, or its trail, for each camera, and its shadow. */
void func_8001D494(Object *object, ObjectNode *node, MeshPart *part, s32 track)
{
    SVECTOR eye;
    void (*draw)(ModelVertex *vertices, ModelFace *faces, s32 count);
    ObjectTrack *trail;
    s32 frame;
    Anim *anim;
    Camera *camera;
    s32 i;
    s32 active;
    s32 index; /* the trail (from 1), then the track */
    Object *model;
    MeshPart *shown;

    if (part->faceCount == 0) {
        return;
    }
    anim = NULL;
    draw = func_8008FA38;
    if (object->unk50 == 0) {
        draw = func_80092010;
        if (track >= 0) {
            GET_PART_ANIM(part, frame, anim);
        }
    } else {
        if (!(track & 0x40)) {
            draw = func_800907B0;
        }
        SCRATCHPAD->unkA8 =
            (s32)(D_800DE988->unk98 + *(u16 *)&object->unk52 * 4 + part->firstFace * 16);
    }
    *(RotMatrix *)&g_partMatrix = node->rotation;
    index = part->place & 0xF;
    if (index != 0) {
        trail = &object->tracks[index - 1];
        active = 0;
        if ((object->flags & 8) || (trail->unk0B & 1)) {
            active = 1;
        }
        if (!active && trail->unk0A == 0) {
            return;
        }
        if (!(s8)func_8001D2BC((Trail *)trail, object->vertices,
                               &((ModelFace *)object->faces)[part->firstFace], active)) {
            return;
        }
    }
    g_flags &= ~1;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        D_800DDD58 = camera;
        if (part->place & 0xF) {
            func_800942EC((Trail *)trail, object->vertices,
                          &((ModelFace *)object->faces)[part->firstFace]);
            continue;
        }
        if (camera->flags & 2) {
            model = (Object *)camera->unkB8;
            if (model != NULL) {
                shown = SAME_PART(model, object, part);
            } else {
                model = object;
                shown = part;
            }
            if (shown->faceCount != 0) {
                if (anim != NULL) {
                    SHAPE_MODEL_PART(frame, anim, track, index, model, shown)
                }
                /* The products in a loop inside this one: the branches and registers need it. */
                do {
                    WORLD_TO_VIEW(&g_viewPosition, (Vec3 *)g_partToView.t);
                    do {
                        GET_PART_VIEW(eye);
                    } while (0);
                    TURN_EYE(eye);
                } while (0);
                draw(model->vertices, &((ModelFace *)model->faces)[shown->firstFace],
                     shown->faceCount);
                draw = func_800907B0;
            }
        }
        if (g_flags & 0x20000) {
            model = ((WarriorData *)object->data)->side->objects[2];
            if (model == NULL) {
                model = ((WarriorData *)object->data)->side->objects[1];
            }
            if (model != NULL) {
                shown = SAME_PART(model, object, part);
            } else {
                model = object;
                shown = part;
            }
            if (shown->faceCount != 0) {
                if (anim != NULL && i == 0) {
                    SHAPE_MODEL_PART(frame, anim, track, index, model, shown)
                }
                func_800929C4(model->vertices, &((ModelFace *)model->faces)[shown->firstFace],
                              shown->faceCount);
            }
        }
    }
}

/* Draws the props that a camera sees. A prop can have more parts, which follow it in the list with
 * an unk56 not above 0. */
void func_8001DBAC(void)
{
    SVECTOR eye;
    Prop *prop;
    Prop *next;
    Prop *model;
    Prop *part;
    Camera *camera;
    s32 i;
    s32 reach;
    s8 ready; /* the matrices are set for this camera */

    prop = D_800DE988->props;
    while (prop != NULL) {
        next = prop->next;
        prop->flags |= 1;
        if (prop->flags & 0x200) {
            /* the parts are hidden with the prop, or shown again */
            if (prop->nodeFlags & 0x81) {
                if (!(next->nodeFlags & 1)) {
                    prop = next;
                    do {
                        prop->nodeFlags |= 1;
                        prop = prop->next;
                    } while (prop != NULL && prop->unk56 < 0);
                }
            } else {
                prop = next;
                if (next->nodeFlags & 1) {
                    do {
                        prop->nodeFlags &= ~1;
                        prop = prop->next;
                    } while (prop != NULL && prop->unk56 < 0);
                }
            }
        } else if (!(prop->nodeFlags & 0x81) && (s8)func_8001D090(&prop->position, prop->radius)) {
            model = prop;
            if (prop->unk56 <= 0) {
                model = prop->vertices;
            }
            i = 0;
            camera = D_80124764;
            func_800350F0(model->unk60);
            g_partMatrix = *(MATRIX *)&model->rotation;
            do {
                D_800DDD58 = camera;
                ready = 0;
                part = prop;
                for (;;) {
                    if ((camera->flags & 2) &&
                        (s8)func_800394C8(&part->position, (s16)part->radius, -1, -1, NULL)) {
                        s32 flags = part->flags;

                        part->flags = flags & ~1;
                        if (!(flags & 0x100)) {
                            if (!ready) {
                                ready = 1;
                                do { /* the branches and registers need the loop */
                                    WORLD_TO_VIEW(&g_viewPosition, (Vec3 *)g_partToView.t);
                                    GET_PART_VIEW(eye);
                                    TURN_EYE(eye);
                                } while (0);
                            } else {
                                gte_SetRotMatrix(&g_viewRotation);
                            }
                            SCRATCHPAD->unkA8 = (s32)(D_800DE988->unk98 + part->unk52 * 4);
                            if ((g_flags & 2) && (model->flags & 0x40)) {
                                func_8008EB34(model->vertices, (ModelFace *)part->faces,
                                              part->faceCount);
                            } else if (!(part->nodeFlags & 0x40)) {
                                func_800907B0(model->vertices, (ModelFace *)part->faces,
                                              part->faceCount);
                            } else {
                                func_8008FA38(model->vertices, (ModelFace *)part->faces,
                                              part->faceCount);
                                part->nodeFlags &= ~0x40;
                            }
                        }
                    }
                    next = part->next;
                    if (next == NULL || next->unk56 > 0) {
                        break;
                    }
                    part = next;
                    if (camera == D_80124764) {
                        next->flags |= 1;
                    }
                    eye.vx = next->position.x >> 8;
                    eye.vy = next->position.y >> 8;
                    eye.vz = next->position.z >> 8;
                    reach = -(next->radius << 9);
                    if ((u32)((PLANE_SIDE(camera->planes[PLANE_FRONT], eye) - reach) >> 4) <
                            camera->range &&
                        reach < PLANE_SIDE(camera->planes[PLANE_LEFT], eye) &&
                        reach < PLANE_SIDE(camera->planes[PLANE_RIGHT], eye) &&
                        reach < PLANE_SIDE(camera->planes[PLANE_TOP], eye) &&
                        reach < PLANE_SIDE(camera->planes[PLANE_BOTTOM], eye)) {
                        camera->flags |= 2;
                    } else {
                        camera->flags &= ~2;
                    }
                }
                camera++;
            } while (++i < 1);
        }
        prop = next;
    }
}

/* Places an object that hangs on a part of another one: on the middle of a face, or on its origin.
 * Returns 0 if there is no such part, or if it is gone and the object goes too. */
s32 func_8001E40C(ObjectNode *parent, Object *object)
{
    Ground *part = (Ground *)object->unk4C;
    s32 face;

    if (part == NULL) {
        return 0;
    }
    gte_SetRotMatrix(&parent->rotation);
    face = object->unk98.pad >> 1;
    if (face == 0) {
        object->position = parent->position;
    } else {
        Vec3 middle;
        GroundFace *on = &part->faces[face - 1];
        GroundVertex *a = &part->vertices[on->vertices[0]];
        GroundVertex *b = &part->vertices[on->vertices[1]];
        GroundVertex *c = &part->vertices[on->vertices[2]];
        GroundVertex *d = &part->vertices[on->vertices[3]];

        middle.x = ((a->x + b->x + c->x + d->x) >> 2) << 5;
        middle.y = ((a->y + b->y + c->y + d->y) >> 2) << 5;
        middle.z = ((a->z + b->z + c->z + d->z) >> 2) << 5;
        /* In a macro: the loop keeps the address of middle from being set up too early. */
        do {
            ApplyRotMatrixLV((VECTOR *)&middle, (VECTOR *)&object->position);
        } while (0);
        VEC_ADD(&object->position, &object->position, &parent->position);
    }
    if (object->flags & 4) {
        object->offset = object->position;
    }
    if (part->kind == 1) {
        object->unk40 = parent->unk40;
    } else {
        VEC_SUB(&object->unk40, &parent->unk40, &part->unk40);
    }
    if (object->unk98.pad & 1) {
        func_8009E338((MATRIX *)&object->rotation, &object->turn);
    }
    if ((object->nodeFlags & NODE_DELETE) || (part->kind == 0 && (part->nodeFlags & NODE_DELETE))) {
        func_800521F4(object);
        object->nodeFlags |= NODE_DELETE;
        return 0;
    }
    return 1;
}

/* The second loop raises the priority of the registers in it. */
#define MOVE_WITH_PARENT(node, parent)                                        \
    do {                                                                      \
        VEC_ADD_TO(&(node)->position, &(parent)->position);                   \
    } while (0)

/* Brings the texture animation of a part up to date. Returns 0 if it is not to be drawn. */
static __inline__ s8 UpdatePart(ObjectNode *node)
{
    if (!(s8)func_800350F0(node->unk58)) {
        if (!(*(u16 *)&node->unk52 & 8)) {
            node->flags |= NODE_VISIBLE;
            return 0;
        }
        func_800350C4(node->unk58, 0);
        func_800350F0(node->unk58);
    }
    *(u16 *)&node->unk52 &= ~8;
    return 1;
}

/* What becomes of a part in a frame. */
#define PART_SKIPPED 0x04 /* it was hidden before too */
#define PART_DRAWN 0x10
#define PART_RESET 0x80

/* Which animation a part of an object shows, and where in it. */
static __inline__ void GetPartPlace(Object *object, ObjectNode *node, s32 *frame, Anim **anim)
{
    *anim = object->unk7C;
    /* The loop keeps the load of unkA4 behind the store. */
    do {
        s32 places = object->unkA4.value;

        if (places & 1) {
            *frame = places >> 12;
            *anim = object->unk7C;
        } else {
            s32 index = node->anim.indices[0]; /* and then that of the animation */

            *frame = ((s32 *)places)[index] >> 12;
            index = (((s32 *)places)[index] >> 4) & 0xFF;
            *anim = ((Anim **)object->unk7C)[index];
        }
    } while (0);
}

/* Whether a part is hidden: by itself, with its parent, or by its animation. */
#define GET_HIDDEN(parent, node, frame, anim, index, hidden)                  \
    hidden = (node)->flags & NODE_VISIBLE;                                    \
    if (hidden == 0) {                                                        \
        hidden = (parent)->nodeFlags & 0x80;                                  \
        if (hidden == 0) {                                                    \
            s32 above = (parent)->nodeFlags & 4;                              \
                                                                              \
            if (anim != NULL && (index = (node)->anim.indices[2]) >= 0 &&     \
                (u8)func_8002E680(frame, &anim->tracks[2][index])) {          \
                hidden = above | 0x80;                                        \
            } else {                                                          \
                hidden = above;                                               \
            }                                                                 \
        }                                                                     \
    }

/* Moves and turns a part as its animation says. */
#define ANIMATE_PART(node, frame, anim, index)                                          \
    if (anim != NULL) {                                                                 \
        if ((index = (node)->anim.indices[0]) >= 0) {                                   \
            func_8002D78C(frame, &anim->tracks[0][index], &(node)->offset);             \
        }                                                                               \
        if (!((node)->flags & 8) && (index = (node)->anim.indices[1]) >= 0) {           \
            func_8002E170(frame, &anim->tracks[1][index], (Quaternion *)&(node)->turn); \
        }                                                                               \
    }

/* Notes in a part with a shape of its own which frame of which animation it has. */
#define SET_SHAPE_PLACE(node, frame)                                          \
    if ((s8)(node)->unk53 >= 0) {                                             \
        (node)->unk54.word &= 0xF;                                            \
        (node)->unk54.word |=                                                 \
            (frame << 12) |                                                   \
            (D_800DE70C->unkA4.value & 1                                      \
                 ? D_800DE70C->unkA4.value & 0xFF0                            \
                 : D_800DE70C->unkA4.array[(node)->anim.indices[0]] & 0xFF0); \
    }

#define DRAW_SPRITE_PART(node)                                                \
    if (UpdatePart(node)) {                                                   \
        for (i = 0, camera = D_80124764; i < 1; i++, camera++) {              \
            if (camera->flags & 2) {                                          \
                D_800DDD58 = camera;                                          \
                func_80093278(node);                                          \
            }                                                                 \
        }                                                                     \
    }

/* What the last track of a part gives: a size, a radius or a colour. */
#define GET_TRACK_VALUE(frame, anim, index, value)                            \
    func_8002D78C(frame < 0 ? 0 : frame, &anim->tracks[3][index], value)

/* Flags of an object whose parts fly off, all on their own: the first when they start to. */
#define FLAGS_APART 0x8000004

/* The offset of a part that has come off holds its turn, and how fast it turns. */
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 stepX;
    s16 stepY;
    s16 stepZ;
} Tumble;

/* Moves and draws the parts below another one of an object. */
void func_8001E6B8(Object *parent)
{
    Vec3 value;
    s32 frame;
    Anim *anim;
    ObjectNode **link;
    ObjectNode *node;
    s32 kind;
    s32 index;
    s32 state;
    s32 hidden;
    Camera *camera;
    s32 i;

    for (link = &parent->children; (node = *link) != NULL;) {
        kind = node->kind;
        if (kind == 0) {
            if ((s8)func_8001E40C((ObjectNode *)parent, (Object *)node)) {
                link = &node->next;
            } else {
                *link = node->next;
                if (!(parent->nodeFlags & 0x10) && parent->children == NULL) {
                    parent->nodeFlags |= 8;
                }
            }
            continue;
        }
        link = &node->next;
        if (D_800DE70C->flags & 4) {
            node->flags &= ~(NODE_VISIBLE | 4 | 0x80);
            state = PART_RESET;
            if (kind == 7) {
                func_800350C4(node->unk58, 1);
            } else if (kind == 4 && node->unk70 == 0) {
                func_80039448(D_800DE70C, (Light *)node);
            }
        } else {
            state = node->flags & PART_SKIPPED;
            if (state != 0) {
                if (D_800DE70C->nodeFlags & (NODE_DELETE | NODE_RELIGHT)) {
                    state = PART_RESET;
                }
            } else if ((node->flags & 0x91) == 0x10) {
                state = PART_DRAWN;
            }
        }
        GetPartPlace(D_800DE70C, node, &frame, &anim);
        GET_HIDDEN(parent, node, frame, anim, index, hidden)
        if (hidden != 0) {
            node->flags = node->flags | 4 | hidden;
            if (state & PART_SKIPPED) {
                continue;
            }
        } else {
            node->flags &= ~(4 | 0x80);
            ANIMATE_PART(node, frame, anim, index)
        }
        g_viewPosition = node->position;
        if (kind == 5) {
            if (state & PART_DRAWN) {
                STACK_TO_SCRATCHPAD();
                index = (s8)node->unk53;
                func_8001D494(D_800DE70C, node, (MeshPart *)&node->unk54, index);
                STACK_FROM_SCRATCHPAD();
            }
            SET_SHAPE_PLACE(node, frame)
        } else if (kind == 7) {
            if (state & PART_DRAWN) {
                STACK_TO_SCRATCHPAD();
                DRAW_SPRITE_PART(node)
                STACK_FROM_SCRATCHPAD();
            }
            if (anim != NULL && !(node->flags & 4) && (index = node->anim.indices[3]) >= 0) {
                GET_TRACK_VALUE(frame, anim, index, &value);
                node->unk5C = value.x >> 5;
                node->unk5E = value.y >> 5;
            }
        } else if (kind == 6) {
            HitSphere *sphere = (HitSphere *)node;

            if (anim != NULL && (index = node->anim.indices[3]) >= 0) {
                GET_TRACK_VALUE(frame, anim, index, &value);
                sphere->radius = value.x;
            }
            sphere->next = D_800DE70C->spheres;
            D_800DE70C->spheres = sphere;
        } else if (kind == 4) {
            if (anim != NULL && (index = node->anim.indices[3]) >= 0) {
                GET_TRACK_VALUE(frame, anim, index, &value);
                func_8003A218((Light *)node, &value);
            }
            node->flags |= NODE_RELIGHT;
        } else if (kind == 8) {
            if ((g_flags & 0x10) && !(node->flags & 4) && anim != NULL) {
                D_8011DFC0.from = node;
            }
            if (anim != NULL) {
                if ((index = (s8)node->unk52) >= 0) {
                    func_8002E79C(frame, &anim->tracks[5][index], &node->unk54.half[0]);
                }
                if ((index = (s8)node->unk53) >= 0) {
                    func_8002E79C(frame, &anim->tracks[5][index], &node->unk54.half[1]);
                }
            }
        } else if (kind == 9) {
            if ((g_flags & 0x10) && !(node->flags & 4) && anim != NULL) {
                D_8011DFC0.to = node;
            }
        }
        gte_SetRotMatrix(&parent->rotation);
        if ((D_800DE70C->flags & FLAGS_APART) == 0x8000000) {
            Tumble *tumble = (Tumble *)&node->offset;

            node->unk40.y -= 0x2AA;
            VEC_ADD(&node->position, &node->position, &node->unk40);
            tumble->x = (tumble->x + tumble->stepX) & 0xFFF;
            tumble->y = (tumble->y + tumble->stepY) & 0xFFF;
            tumble->z = (tumble->z + tumble->stepZ) & 0xFFF;
        } else {
            ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
            MOVE_WITH_PARENT(node, parent);
        }
        if ((D_800DE70C->flags & FLAGS_APART) == FLAGS_APART) {
            Tumble *tumble = (Tumble *)&node->offset;

            node->unk40.x = 0x800 - (func_8005BAE0() & 0xFFF);
            node->unk40.y = (func_8005BAE0() & 0xFFF) + 0x1000;
            node->unk40.z = 0x800 - (func_8005BAE0() & 0xFFF);
            tumble->x = func_8005BAE0() & 0xFFF;
            tumble->y = func_8005BAE0() & 0xFFF;
            tumble->z = func_8005BAE0() & 0xFFF;
            tumble->stepX = func_8005BAE0() & 0x3FF;
            tumble->stepY = func_8005BAE0() & 0x3FF;
            tumble->stepZ = func_8005BAE0() & 0x3FF;
        } else if (state & (PART_RESET | PART_SKIPPED)) {
            node->unk40.x = node->unk40.y = node->unk40.z = 0;
        } else {
            VEC_SUB(&node->unk40, &node->position, (Vec3 *)g_partMatrix.t);
        }
        if (!(node->flags & 8)) {
            if ((D_800DE70C->flags & FLAGS_APART) == 0x8000000) {
                Tumble *tumble = (Tumble *)&node->offset;

                func_8009DE98(&node->rotation, tumble->x, tumble->y, tumble->z);
            } else {
                func_8009E338((MATRIX *)&node->rotation, &node->turn);
            }
            if (kind == 5 && (index = node->unk52) != 0) {
                Object *found[2];
                ObjectChannel *channel = &D_800DE70C->channels[index - 1];

                if (D_800DE70C->unk92 == 0) {
                    index = 0;
                    found[0] = NULL;
                } else {
                    index = D_8011B78C[D_800DE70C->unk92](D_800DE70C, found, -index);
                }
                func_8002FBD4(channel, found[0], index);
            }
            func_8001E6B8((Object *)node);
        }
    }
}

/* How large a shadow is, for how high above it the object is: from 1 down to a half. */
#define GET_SHADOW_SCALE(height, scale)                                                       \
    do {                                                                                      \
        if ((height) <= 0xA000) {                                                             \
            scale = 0x1000;                                                                   \
        } else if ((height) <= 0x64000) {                                                     \
            scale = 0x1000 - FixedMul(FixedMul((height) - 0xA000, 45, 12), 0x800, 12);        \
        } else {                                                                              \
            scale = 0x800;                                                                    \
        }                                                                                     \
    } while (0)

/* The difference of two points, not in a loop of its own as VEC_SUB is. */
#define VEC_DIFFERENCE(to, a, b)                                               \
    {                                                                         \
        (to).x = (a).x - (b).x;                                               \
        (to).y = (a).y - (b).y;                                               \
        (to).z = (a).z - (b).z;                                               \
    }

/* The ground that a shadow falls on, if it is to be seen. */
static __inline__ Ground *GetShadowGround(ObjectNode *shadow, Object *object)
{
    if (shadow->flags & 5) {
        return NULL;
    }
    return object->ground;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8001D494", func_8001F108);
#else
/* What is left: 2 of 465 words: the branch for a shadow that is not to be seen goes to the test
 * for NULL, with 0 loaded in its delay slot, where the original goes past that with a nop.
 * A plain || or a yes/no helper matches the branch, but then the second test of shadow goes away or
 * a set of 0 and 1 is added. About 70 forms were tried. */
/* Gets an object ready to be drawn: whether it is in view, its colour, and its shadow. */
void func_8001F108(Object *object)
{
    Vec3 place;
    Camera *camera;
    ObjectNode *shadow;
    s8 visible;
    s32 i;
    s32 brightness;
    s32 ambient;
    s32 lit;
    u32 effect;
    s16 width;
    s16 length;
    CVECTOR *shade;

    shadow = NULL;
    visible = !(*(u8 *)&object->flags & 1);
    if (visible) {
        CVECTOR color;
        Vec3 ground;
        s32 height; /* then the size of the shadow */
        s32 rise;

        object->flags |= 1;
        VEC_DIFFERENCE(place, object->lastPosition, object->unk40);
        if ((s8)func_8001D090(&place, object->flags & 0x10 ? -1 : object->unk7A)) {
            if (object->flags & 0x4000000) {
                SCRATCHPAD->unkAC = D_8011D644[0].id;
            } else if ((object->flags & 0x10) && ((MoverData *)object->data)->unk10 > 0) {
                SCRATCHPAD->unkAC = func_80064A28();
            }
            if (object->flags & 0x100000) {
                if (object->flags & 0x8000) {
                    lit = *(s32 *)&object->red & 0xFFFFFF;
                } else if ((s8)func_800394C8(&place, object->unk7A, -1, -1, NULL)) {
                    lit = func_80038CA0((CVECTOR *)&object->red);
                } else {
                    visible = 0;
                    goto hidden;
                }
                effect = (((u32)object->flags >> 17) << 29) | 0x1000000;
                SCRATCHPAD->unkA4 = lit | effect;
            } else {
                if (object->flags & 0x1000) {
                    s32 level = (D_800DE93C >> 5) + 0x7F;

                    shade = &color;
                    if ((u32)level > 0xFF) {
                        level = 0xFF;
                    }
                    *(s32 *)&color = ((level & 0xFF) << 16) | ((level & 0xFF) << 8) | level;
                    brightness = 0x1000 - D_800DE93C;
                    ambient = 0x1000;
                } else {
                    shade = NULL;
                    if (object->flags & 0x80) {
                        brightness = 0;
                        ambient = -1;
                    } else if (!(object->flags & 0x8000)) {
                        brightness = -1;
                        ambient = -1;
                    } else {
                        brightness = 0x1000;
                        ambient = 0x1000;
                    }
                }
                if (!(s8)func_800394C8(&place, object->unk7A, brightness, ambient, shade)) {
                    visible = 0;
                    goto hidden;
                }
            }
            func_800350F0(object->unk60);
            object->flags &= ~1;
        }
        if (object->flags & 0x10) {
            if (object->ground == NULL) {
                object->unkC8->flags |= 4;
            } else {
                object->nodeFlags &= ~4;
                if (object->unkC8->flags & 4) {
                    object->unkC8->flags &= ~4;
                } else if (!(object->unkC8->flags & 1)) {
                    VEC_DIFFERENCE(ground, object->unkC8->position, object->unkC8->unk40);
                    rise = object->position.y - object->unk40.y - ground.y;
                    SCRATCHPAD->shadowCenter.vx = ground.x >> 5;
                    SCRATCHPAD->shadowCenter.vy = ground.y >> 5;
                    SCRATCHPAD->shadowCenter.vz = ground.z >> 5;
                    GET_SHADOW_SCALE(rise, SCRATCHPAD->shadowCenter.pad);
                    g_flags |= 0x20000;
                }
            }
        } else {
            shadow = object->unkC8;
            if (shadow != NULL) {
                if (GetShadowGround(shadow, object) == NULL) {
                    if (shadow != NULL) {
                        if (object->ground != NULL) {
                            shadow->flags &= ~4;
                        } else {
                            shadow->flags |= 4;
                        }
                        shadow = NULL;
                    }
                } else {
                    VEC_DIFFERENCE(g_viewPosition, shadow->position, shadow->unk40);
                    height = object->position.y - object->unk40.y - g_viewPosition.y;
                    shadow->unk60.half[1] = object->targetHeading;
                    width = shadow->unk5C;
                    length = shadow->unk5E;
                    if (height > 0xA000) {
                        if (height > 0x64000) {
                            height = 0x800;
                        } else {
                            height = FixedMul(height - 0xA000, 45, 12);
                            height = 0x1000 - FixedMul(height, 0x800, 12);
                        }
                        shadow->unk5C = width * height >> 12;
                        shadow->unk5E = length * height >> 12;
                    }
                }
            }
        }
    }
hidden:
    object->flags &= ~0x80;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        camera->unk02 = 0;
        if (!visible) {
            camera->unkB8 = 0;
            camera->flags &= ~2;
        } else {
            if (camera->flags & 2) {
                Vec3 delta;

                delta.x = g_eyePosition.x - place.x;
                delta.y = g_eyePosition.y - place.y;
                delta.z = g_eyePosition.z - place.z;
                if ((object->flags & 0x10) &&
                    func_8003524C(delta.x, delta.y, delta.z) > 0x50000) {
                    camera->unkB8 = (s32)((WarriorData *)object->data)->side->objects[1];
                }
                if (object->unk98.vx != 0 || object->unk98.vz != 0) {
                    if (VEC_DOT_SV(&delta, &object->unk98) < 0) {
                        camera->unk02 += 0x280;
                    } else {
                        camera->unk02 -= 0x140;
                    }
                }
            }
            if (shadow != NULL) {
                func_80092FD4(shadow);
            }
        }
    }
    if (shadow != NULL) {
        shadow->unk5C = width;
        shadow->unk5E = length;
    }
}
#endif

/* Draws an object with its trails. */
void func_8001F84C(Object *object)
{
    s32 i;
    Camera *camera;
    s32 left;
    ObjectTrack *track;

    STACK_TO_SCRATCHPAD();
    func_8001F108(object);
    STACK_FROM_SCRATCHPAD();
    if (!(object->flags & 1) || (object->nodeFlags & (NODE_RELIGHT | NODE_DELETE | 4)) != 4) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & (NODE_VISIBLE | NODE_DELETE))) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        object->spheres = NULL;
        D_800DE70C = object;
        func_8001E6B8(object);
        if (object->spheres != NULL) {
            object->spheres->flags |= 0x40;
        }
        if (object->flags & 4) {
            object->flags &= ~4;
            object->nodeFlags &= ~4;
            func_800350C4(object->unk60, 1);
        }
        object->nodeFlags &= ~NODE_RELIGHT;
    }
    STACK_TO_SCRATCHPAD();
    left = object->trackCount;
    if (left != 0) {
        track = object->tracks;
        do {
            if (track->unk0A != 0 && track->unk09 == 0
                && (s8)func_8001D2BC((Trail *)track, NULL, NULL, 0)) {
                for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
                    D_800DDD58 = camera;
                    func_800942EC((Trail *)track, NULL, NULL);
                }
            }
            track->unk09 = 0;
            track++;
        } while (--left != 0);
    }
    STACK_FROM_SCRATCHPAD();
    g_flags &= ~0x20000;
    SCRATCHPAD->unkA4 = 0;
    SCRATCHPAD->unkAC = 0;
}

/* Makes an object the next one in the scene after another, or the first one. */
#define LINK_AFTER(last, object)                                              \
    do {                                                                      \
        if ((last) == NULL) {                                                 \
            D_800DE8F0 = (object);                                            \
        } else {                                                              \
            (last)->next = (object);                                          \
        }                                                                     \
    } while (0)

/* Moves and draws all objects of the scene, and takes out the ones that are to go. */
void func_8001FA94(void)
{
    Object *last;
    Object *held;
    Object *object;
    Object *next;

    func_8005D1B4(0);
    STACK_TO_SCRATCHPAD();
    last = NULL;
    func_8004CFD8();
    STACK_FROM_SCRATCHPAD();
    object = D_800DE8F0;
    held = NULL;
    if (object != NULL) {
draw:
        next = object->next;
        if ((object->nodeFlags & NODE_DELETE) && !(object->flags & 0x2000)) {
            if (object->unk4C == NULL) {
                LINK_AFTER(last, next);
                if (object->flags & 0x10) {
                    object->flags &= ~0x10;
                } else {
                    func_80051C98(object);
                }
            }
        } else {
            func_8004D55C(object);
            if (object->unk4C != NULL && object->unk4C->unk50 == 0
                && (object->unk4C->flags & 0x2000)) {
                LINK_AFTER(last, next);
                object->next = held;
                held = object;
            } else {
                last = object;
                func_8001F84C(object);
            }
        }
        object = next;
        if (object != NULL) {
            goto draw;
        }
    }
    object = D_800DE988->objects;
    if (object != NULL) {
        D_800DE988->objects = NULL;
        LINK_AFTER(last, object);
        goto draw;
    }
    object = held;
    if (object != NULL) {
        LINK_AFTER(last, object);
        do {
            func_8001F84C(object);
            object = object->next;
        } while (object != NULL);
    }
}

/* Draws the faces of one part. */
void func_8001FC9C(ObjectNode *node)
{
    SVECTOR eye;
    Camera *camera;
    s32 i;
    NodeFaces *faces = (NodeFaces *)&node->unk54;

    if (faces->faceCount == 0) {
        return;
    }
    g_partMatrix = *(MATRIX *)&node->rotation;
    g_flags &= ~1;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        D_800DDD58 = camera;
        if (camera->flags & 2) {
            SET_PART_VIEW(eye);
            func_80092010(D_800DE70C->vertices,
                          &((ModelFace *)D_800DE70C->faces)[faces->firstFace], faces->faceCount);
        }
    }
}

/* Moves and draws the parts below another one. */
void func_8002009C(ObjectNode *parent)
{
    ObjectNode *node;
    s32 kind;
    Camera *camera;
    s32 i;

    for (node = parent->child; node != NULL; node = node->next) {
        node->flags &= ~(NODE_RELIGHT | 4);
        kind = node->kind;
        if (D_800DE70C->flags & 4) {
            node->flags |= NODE_RELIGHT;
            if (kind == 7) {
                func_800350C4(node->unk58, 1);
            }
        }
        node->flags |= parent->flags & (NODE_RELIGHT | 4);
        if ((node->flags & (NODE_RELIGHT | 4)) != 4) {
            gte_SetRotMatrix(&parent->rotation);
            ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
            MOVE_WITH_PARENT(node, parent);
            if (!(node->flags & 8)) {
                func_8009E338((MATRIX *)&node->rotation, &node->turn);
                func_8002009C(node);
            }
            if (kind == 5) {
                if ((node->flags & 0x14) == 0x10) {
                    func_8001FC9C(node);
                }
            } else if (kind == 7) {
                if ((node->flags & 0x14) == 0x10) {
                    g_viewPosition = node->position;
                    if (UpdatePart(node)) {
                        for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
                            if (camera->flags & 2) {
                                D_800DDD58 = camera;
                                func_80093278(node);
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Moves and draws an object, with its shadow. */
void func_80020318(Object *object)
{
    s32 inView;
    Camera *camera;
    s32 i;
    s32 color;
    s32 lit;
    /* Needed for a match: the original leaves room on its stack for it. Its purpose is unknown. */
    CVECTOR unused;

    if ((object->flags & 4) || (object->nodeFlags & NODE_RELIGHT)) {
        object->lastPosition = object->position;
    }
    object->flags |= 1;
    inView = func_8001D090(&object->lastPosition, object->unk7A);
    if ((s8)inView) {
        if (!(object->flags & 0x100000)) {
            *(s32 *)&object->red = 0x808080;
        }
        if (object->flags & 0x8000) {
            color = *(s32 *)&object->red & 0xFFFFFF;
        } else if (!(s8)func_800394C8(&object->lastPosition, object->unk7A, -1, -1, NULL)) {
            inView = 0;
            goto hidden;
        } else {
            color = func_80038CA0((CVECTOR *)&object->red);
        }
        lit = (((u32)object->flags >> 17) << 29) | 0x1000000;
        SCRATCHPAD->unkA4 = color | lit;
        func_800350F0(object->unk60);
        object->flags &= ~1;
    }
hidden:
    object->flags &= ~0x80;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        camera->unk02 = 0;
        if (!(s8)inView) {
            camera->unkB8 = 0;
            camera->flags &= ~2;
        }
    }
    if (!(object->flags & 1) || !(object->nodeFlags & 4)) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & NODE_VISIBLE)) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        D_800DE70C = object;
        func_8002009C((ObjectNode *)object);
        if ((object->flags & 4) || (object->nodeFlags & NODE_RELIGHT)) {
            object->flags &= ~4;
            object->nodeFlags &= ~(NODE_RELIGHT | 4);
            func_800350C4(object->unk60, 1);
        }
        if (!(object->nodeFlags & 5)) {
            if (object->unkC8 != NULL && !(object->unkC8->flags & NODE_VISIBLE)) {
                g_viewPosition = object->position;
                object->unkC8->unk60.half[0] = 0;
                object->unkC8->unk60.half[1] = object->heading;
                func_80092FD4(object->unkC8);
            }
        }
    }
    SCRATCHPAD->unkA4 = 0;
}

/* Gives a part the shape that a track has at a time. In a loop, and apart from the test of anim:
 * that is what the registers of func_80020600 need. */
#define SHAPE_PART(time, anim, track, part)                                               \
    do {                                                                                  \
        if (track >= 0 && D_800DE70C->unk80 != 0) {                                       \
            func_8002ECE0(time, &anim->tracks[4][track], (Mesh *)D_800DE70C, part);       \
        }                                                                                 \
    } while (0)

/* Draws the faces of one part of an object, with the shape that they have now. */
void func_80020600(ObjectNode *node, s32 track)
{
    SVECTOR eye;
    s32 time;
    Camera *camera;
    s32 i;
    Anim *anim;
    MeshPart *part = (MeshPart *)&node->unk54;

    if (((MeshPart *)&node->unk54)->faceCount == 0) {
        return;
    }
    anim = NULL;
    if (track >= 0) {
        anim = D_800DE70C->unk7C;
        time = node->unk54.word >> 12;
    }
    *(RotMatrix *)&g_partMatrix = node->rotation;
    g_flags &= ~1;
    for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
        D_800DDD58 = camera;
        if (camera->flags & 2) {
            if (anim != NULL) {
                SHAPE_PART(time, anim, track, part);
            }
            SET_PART_VIEW(eye);
            func_80092010(D_800DE70C->vertices, &((ModelFace *)D_800DE70C->faces)[part->firstFace],
                          part->faceCount);
        }
    }
}

/* func_80020A70 uses the vector of func_8009D838 for what it reads from tracks. */
#define TRACK_VALUE ((Vec3 *)&g_scratch.normal)

/* Moves and draws the parts below another one of an object that is not a warrior. */
void func_80020A70(Object *parent)
{
    s32 frame;
    Anim *anim;
    ObjectNode *node;
    s32 kind;
    s32 index;
    s32 state;
    s32 hidden;
    Camera *camera;
    s32 i;

    for (node = parent->children; node != NULL; node = node->next) {
        kind = node->kind;
        if (kind == 6) {
            continue;
        }
        if (D_800DE70C->flags & 4) {
            node->flags &= ~(NODE_VISIBLE | 4 | 0x80);
            state = PART_RESET;
            if (kind == 7) {
                func_800350C4(node->unk58, 1);
            }
        } else {
            state = node->flags & PART_SKIPPED;
            if (state != 0) {
                if (D_800DE70C->nodeFlags & NODE_DELETE) {
                    state = PART_RESET;
                }
            } else if ((node->flags & 0x91) == 0x10) {
                state = PART_DRAWN;
            }
        }
        GetPartPlace(D_800DE70C, node, &frame, &anim);
        GET_HIDDEN(parent, node, frame, anim, index, hidden)
        if (hidden != 0) {
            node->flags = node->flags | 4 | hidden;
            if (state & PART_SKIPPED) {
                continue;
            }
        } else {
            node->flags &= ~(4 | 0x80);
            ANIMATE_PART(node, frame, anim, index)
        }
        g_viewPosition = node->position;
        if (kind == 5) {
            if (state & PART_DRAWN) {
                func_80020600(node, (s8)node->unk53);
            }
            SET_SHAPE_PLACE(node, frame)
        } else if (kind == 7) {
            if (state & PART_DRAWN) {
                DRAW_SPRITE_PART(node)
            }
            if (anim != NULL && !(node->flags & 4) && (index = node->anim.indices[3]) >= 0) {
                GET_TRACK_VALUE(frame, anim, index, TRACK_VALUE);
                node->unk5C = TRACK_VALUE->x >> 5;
                node->unk5E = TRACK_VALUE->y >> 5;
            }
        } else if (kind == 6) { /* never: it was skipped */
            HitSphere *sphere = (HitSphere *)node;

            if (anim != NULL && (index = node->anim.indices[3]) >= 0) {
                GET_TRACK_VALUE(frame, anim, index, TRACK_VALUE);
                sphere->radius = TRACK_VALUE->x;
            }
            sphere->next = D_800DE70C->spheres;
            D_800DE70C->spheres = sphere;
        }
        gte_SetRotMatrix(&parent->rotation);
        ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
        MOVE_WITH_PARENT(node, parent);
        if (!(node->flags & 8)) {
            func_8009E338((MATRIX *)&node->rotation, &node->turn);
            func_80020A70((Object *)node);
        }
    }
}

/* Draws an object if it is in view, and keeps track of whether it is (0x01 in its flags: not). */
void func_8002100C(Object *object)
{
    s32 brightness;

    func_8002F3C4(object);
    if (object->unk4C != NULL) {
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = object->unk7A;
    }
    object->flags |= 1;
    if ((s8)func_8001D090(&object->lastPosition, object->unk7A)) {
        brightness = FIXED_ONE;
        if (!(object->flags & 0x8000)) {
            brightness = -1;
        }
        if ((s8)func_800394C8(&object->lastPosition, object->unk7A, brightness, brightness, NULL)) {
            func_800350F0(object->unk60);
            object->flags &= ~1;
        }
    }
    if (!(object->flags & 1) || !(object->nodeFlags & 4)) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & (NODE_VISIBLE | NODE_DELETE))) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        D_800DE70C = object;
        func_80020A70(object);
        if (object->flags & 4) {
            object->flags &= ~4;
            object->nodeFlags &= ~4;
            func_800350C4(object->unk60, 1);
            object->lastPosition = object->position;
        }
    }
}

/* Puts a part of the scene back as it is at the start. */
void func_800211B0(ObjectNode *node, ObjectNode *parent)
{
    node->unk40.x = node->unk40.y = node->unk40.z = 0;
    node->flags &= 0x7A;
    if (parent != NULL && (parent->flags & NODE_VISIBLE)) {
        node->flags |= NODE_VISIBLE;
    }
    if (node->kind == 1) {
        Object *object = (Object *)node;

        func_80051614(object);
        object->flags &= ~0x7E5E04;
        if (object->flags & 0x8000) {
            object->nodeFlags |= NODE_VISIBLE;
            object->flags |= 0x800;
        }
        if (object->flags & 0x10000) {
            object->flags |= 0x4000;
        }
        func_8003083C(object, 0);
    } else if (node->kind == 2) {
        node->flags |= NODE_RELIGHT;
        func_800350C4(((Prop *)node)->unk60, 0);
    } else if (node->kind == 7) {
        func_800350C4(node->unk58, 0);
        if (parent == NULL && node->anim.track != NO_TRACK) {
            node->anim.track->time = -0x80;
        }
    } else if (node->kind == 3) {
        if (node->unk53 < 12) {
            func_8005A74C((SoundEmitter *)node, -1);
        }
    }
}

/* Makes the model of a node ready to be drawn, from its start if bit 8 of unk52 is set. Returns 0
 * if there is nothing to draw. */
static __inline__ s8 StartModel(ObjectNode *node)
{
    if (!func_800350F0(node->unk58)) {
        if (!(*(u16 *)&node->unk52 & 8)) {
            node->flags |= NODE_VISIBLE;
            return 0;
        }
        func_800350C4(node->unk58, 0);
        func_800350F0(node->unk58);
    }
    *(u16 *)&node->unk52 &= ~8;
    return 1;
}

/* Updates and draws what hangs on a part or an object, with all parts below it. Object is the one
 * that the part belongs to. */
void func_8002130C(ObjectNode *parent, Object *object, s32 flags)
{
    ObjectNode *node;
    ObjectNode **link;
    Object *owner;
    s32 state; /* the flags for this node: NODE_, and 8 to start again */
    s32 kind;
    s32 bits; /* of the flags of the node: first the lowest one from before, then the new ones */
    s32 count;
    s32 i;
    Camera *camera;
    ObjectTrack *trail;

    flags &= ~0x32;
    link = &parent->child;
    for (node = *link; node != NULL; node = *link) {
        kind = node->kind;
        if (kind == 0) {
            if (!(s8)func_8001E40C(parent, (Object *)node)) {
                *link = node->next;
            } else {
                link = &node->next;
            }
            continue;
        }
        link = &node->next;
        owner = object;
        if (kind == 1) {
            owner = (Object *)node;
        }
        state = flags;
        if ((state & 0x81) == 1) {
            node->flags |= NODE_VISIBLE;
            goto show;
        }
        if (!(state & 0x80) && kind == 1) {
            state &= ~8;
            bits = node->flags & 1;
            if (!(node->flags & 0x81)) {
                node->flags &= ~4;
            }
            D_801246D8[owner->unk91](owner);
            if (owner->flags & 0x400) {
                state |= 0x80;
            } else if ((node->flags & 1) != bits) {
                if (bits) {
                    state |= 8;
                } else {
                    state |= 1;
                }
            } else {
                if (bits) {
                    goto done;
                }
                if ((owner->flags & 0x3000) == 0x3000) {
                    state |= 0x40;
                }
            }
        }
        if (state & 0x88) {
            func_800211B0(node, (ObjectNode *)object);
            func_800303A8(owner, parent, node);
            if (kind == 1) {
                if (!(state & 0x80) && (owner->flags & 0x8000)) {
                    node->flags &= ~NODE_VISIBLE;
                    owner->flags &= ~0x800;
                }
                state &= 0x84;
                if (node->flags & 1) {
                    state |= 1;
                } else {
                    state |= 8;
                    owner->flags |= 8;
                }
                VEC_ADD(&owner->lastPosition, (Vec3 *)&owner->unkA4, &owner->position);
            }
        }
        if (!(node->flags & 1)) {
            bits = parent->flags & 0x80;
            if (!bits && node->anim.indices[2] >= 0) {
                KeyTrack *track = &((Anim *)owner->unk7C)->tracks[2][node->anim.indices[2]];

                track->flags &= ~8;
                bits = ((u8)func_8002E680(track->time, track) != 0) << 7;
            }
            if (bits || (parent->flags & 4)) {
                bits |= 4;
            }
            if (state & 4) {
                node->flags |= bits;
            } else {
                s32 old = node->flags;

                state |= old & 0x66;
                if ((old & 0x90) == 0x10) {
                    state |= 0x10;
                }
                if ((old & 0x84) != (bits & 0x84)) {
                    state |= 0x40;
                    node->flags = old & ~0x84;
                    if (bits) {
                        node->flags |= bits;
                        if (state & 0x80) {
                            state &= ~0x10;
                        }
                    } else if ((state & 4) && node != (ObjectNode *)owner) {
                        func_800303A8(owner, parent, node);
                    }
                }
                state &= ~4;
            }
        }
        if (state) {
        show:
            g_viewPosition = node->position;
            if (kind == 1) {
                node->flags &= ~NODE_RELIGHT;
                if (state & 0x10) {
                    if (owner->flags & 0x100) {
                        state &= ~0x10;
                    }
                    if ((s8)func_8001D090(&owner->lastPosition, owner->unk7A) &&
                        (s8)func_800394C8(&owner->lastPosition, owner->unk7A, -1, -1, NULL)) {
                        owner->flags &= ~1;
                        if (state & 0x10) {
                            STACK_TO_SCRATCHPAD();
                            func_800350F0(owner->unk60);
                            func_8001D494(owner, node, (MeshPart *)&owner->spheres, state);
                            STACK_FROM_SCRATCHPAD();
                        }
                    } else {
                        state &= ~0x10;
                    unseen:
                        if (!(state & 0x40) || (owner->flags & 0x205) != 1) {
                            owner->flags |= 1;
                            state &= ~2;
                        } else {
                            state &= ~0x40;
                        }
                        owner->nodeFlags |= NODE_RELIGHT;
                    }
                    if (owner->flags & 1) {
                        owner->nodeFlags |= 4;
                    }
                } else {
                    if (object != NULL && (object->flags & 1)) {
                        goto unseen;
                    }
                    owner->flags &= ~1;
                }
            } else if (kind == 5) {
                if (state & 0x10) {
                    STACK_TO_SCRATCHPAD();
                    func_8001D494(owner, node, (MeshPart *)&node->unk54, state);
                    STACK_FROM_SCRATCHPAD();
                }
            } else if (kind == 7) {
                ObjectNode *sprite = node;

                if (owner != NULL && (owner->flags & 0x1000)) {
                    *(u16 *)&node->unk52 |= 8;
                }
                if (state & 0x10) {
                    if (owner == NULL) {
                        s16 size;

                        func_80030B44(sprite);
                        size = sprite->unk5C + sprite->unk5E;
                        if (!(s8)func_8001D090(&g_viewPosition, size) ||
                            !(s8)func_800394C8(&sprite->position, size, -1, -1, NULL)) {
                            state &= ~0x10;
                        }
                    } else if (owner->flags & 1) {
                        state &= ~0x10;
                    }
                    if (state & 0x10) {
                        STACK_TO_SCRATCHPAD();
                        if (StartModel(sprite)) {
                            for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
                                if (camera->flags & 2) {
                                    D_800DDD58 = camera;
                                    func_80093278(sprite);
                                }
                            }
                        }
                        STACK_FROM_SCRATCHPAD();
                        if (sprite->flags & 1) {
                            state = 1;
                        }
                    }
                }
                if (*(u16 *)&sprite->unk52 & 8) {
                    StartModel(sprite);
                }
            } else if (kind == 3) {
                node->unk52 |= 0x40;
            } else if (kind == 4) {
                if (state & 0xC9) {
                    node->unk52 |= 1;
                }
            }
            func_800303A8(owner, parent, node);
            node->unk40.x = node->position.x - g_viewPosition.x;
            node->unk40.y = node->position.y - g_viewPosition.y;
            node->unk40.z = node->position.z - g_viewPosition.z;
            if (state && node->child != NULL) {
                func_8002130C(node, owner, state);
            }
        }
    done:
        if (owner != object) {
            if ((owner->flags & 8) && (count = owner->trackCount) != 0) {
                trail = owner->tracks;
                do {
                    if (trail->unk0A != 0 && trail->unk09 == 0 &&
                        (s8)func_8001D2BC((Trail *)trail, NULL, NULL, 0)) {
                        for (i = 0, camera = D_80124764; i < 1; i++, camera++) {
                            D_800DDD58 = camera;
                            func_800942EC((Trail *)trail, NULL, NULL);
                        }
                    }
                    trail->unk09 = 0;
                    trail++;
                } while (--count != 0);
            }
            VEC_ADD(&owner->lastPosition, (Vec3 *)&owner->unkA4, &owner->position);
        }
    }
}
