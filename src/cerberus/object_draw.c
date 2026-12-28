#include "common.h"
#include "gte.h"
#include "render.h"
#include "u_8001D088.h"
#include "object_draw.h"
#include "computer_fighter.h"
#include "u_80034748.h"
#include "u_800634F0.h"
#include "image_sheets.h"
#include "u_800539F8.h"
#include "scene.h"
#include "lighting.h"
#include "object_update.h"
#include "u_8005CCB0.h"
#include "effects.h"
#include "u_8009D838.h"

Object *g_drawnObject; /* the one that is drawn */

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
        if (g_drawnObject->unkA4.value & 1) {                                                    \
            anim = g_drawnObject->animData;                                                         \
        } else {                                                                              \
            anim = ((Anim **)g_drawnObject->animData)[((part)->place >> 4) & 0xFF];                 \
        }                                                                                     \
        frame = (part)->place >> 12;                                                          \
    } while (0)

/* Gives a part of a model the shape that a track has. The number of the track is copied: without
 * that its offset would be moved out of the loop over the cameras. */
#define SHAPE_MODEL_PART(frame, anim, track, index, model, part)                              \
    index = track;                                                                            \
    if (index >= 0 && (model)->unk80 != 0) {                                                  \
        MorphPart(frame, &anim->tracks[4][index], (Mesh *)(model), part);                 \
    }

/* Draws the faces of one part of an object, or its trail, for each camera, and its shadow. */
void DrawPart(Object *object, ObjectNode *node, MeshPart *part, s32 track)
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
    draw = DrawFacesKeepingColors;
    if (object->unk50 == 0) {
        draw = DrawModelFaces;
        if (track >= 0) {
            GET_PART_ANIM(part, frame, anim);
        }
    } else {
        if (!(track & 0x40)) {
            draw = DrawFacesWithKeptColors;
        }
        SCRATCHPAD->partColors =
            (s32)(g_world->faceColors + *(u16 *)&object->unk52 * 4 + part->firstFace * 16);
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
        if (!(s8)UpdateTrail((Trail *)trail, object->vertices,
                               &((ModelFace *)object->faces)[part->firstFace], active)) {
            return;
        }
    }
    MARK_THING(node);
    g_flags &= ~1;
    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
        g_drawCamera = camera;
        if (part->place & 0xF) {
            DrawTrail((Trail *)trail, object->vertices,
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
                draw = DrawFacesWithKeptColors;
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
                DrawPartShadow(model->vertices, &((ModelFace *)model->faces)[shown->firstFace],
                              shown->faceCount);
            }
        }
    }
}

/* Draws the props that a camera sees. A prop can have more parts, which follow it in the list with
 * an unk56 not above 0. */
void DrawProps(void)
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

    prop = g_world->props;
    while (prop != NULL) {
        next = prop->next;
        prop->flags |= SHAPE_UNSEEN;
        if (prop->flags & SHAPE_HAS_PARTS) {
            /* the parts are hidden with the prop, or shown again */
            if (prop->nodeFlags & 0x81) {
                if (!(next->nodeFlags & 1)) {
                    prop = next;
                    do {
                        prop->nodeFlags |= 1;
                        prop = prop->next;
                    } while (prop != NULL && prop->vertexCount < 0);
                }
            } else {
                prop = next;
                if (next->nodeFlags & 1) {
                    do {
                        prop->nodeFlags &= ~1;
                        prop = prop->next;
                    } while (prop != NULL && prop->vertexCount < 0);
                }
            }
        } else if (!(prop->nodeFlags & 0x81) && (s8)IsInView(&prop->position, prop->radius)) {
            model = prop;
            if (prop->vertexCount <= 0) {
                model = prop->vertices;
            }
            i = 0;
            camera = g_cameras;
            AnimateModel(model->model);
            g_partMatrix = *(MATRIX *)&model->rotation;
            MARK_THING(model);
            do {
                g_drawCamera = camera;
                ready = 0;
                part = prop;
                for (;;) {
                    if ((camera->flags & 2) &&
                        (s8)SetLightLevels(&part->position, (s16)part->radius, -1, -1, NULL)) {
                        s32 flags = part->flags;

                        part->flags = flags & ~SHAPE_UNSEEN;
                        if (!(flags & SHAPE_INVISIBLE)) {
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
                            SCRATCHPAD->partColors =
                                (s32)(g_world->faceColors + part->colorsStart * 4);
                            if ((g_flags & 2) && (model->flags & 0x40)) {
                                DrawLitFaces(model->vertices, (ModelFace *)part->faces,
                                              part->faceCount);
                            } else if (!(part->nodeFlags & 0x40)) {
                                DrawFacesWithKeptColors(model->vertices, (ModelFace *)part->faces,
                                              part->faceCount);
                            } else {
                                DrawFacesKeepingColors(model->vertices, (ModelFace *)part->faces,
                                              part->faceCount);
                                part->nodeFlags &= ~0x40;
                            }
                        }
                    }
                    next = part->next;
                    if (next == NULL || next->vertexCount > 0) {
                        break;
                    }
                    part = next;
                    if (camera == g_cameras) {
                        next->flags |= SHAPE_UNSEEN;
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
s32 PlaceAttachedObject(ObjectNode *parent, Object *object)
{
    Ground *part = (Ground *)object->holder;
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
        object->lastStep = parent->unk40;
    } else {
        VEC_SUB(&object->lastStep, &parent->unk40, &part->movement);
    }
    if (object->unk98.pad & 1) {
        ApplyTurn((MATRIX *)&object->rotation, &object->turn);
    }
    if ((object->nodeFlags & NODE_DELETE) || (part->kind == 0 && (part->nodeFlags & NODE_DELETE))) {
        DetachObject(object);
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
    if (!(s8)AnimateModel(node->unk58)) {
        if (!(*(u16 *)&node->unk52 & 8)) {
            node->flags |= NODE_HIDDEN;
            return 0;
        }
        StartModelAnimation(node->unk58, 0);
        AnimateModel(node->unk58);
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
    *anim = object->animData;
    /* The loop keeps the load of unkA4 behind the store. */
    do {
        s32 places = object->unkA4.value;

        if (places & 1) {
            *frame = places >> 12;
            *anim = object->animData;
        } else {
            s32 index = node->anim.indices[0]; /* and then that of the animation */

            *frame = ((s32 *)places)[index] >> 12;
            index = (((s32 *)places)[index] >> 4) & 0xFF;
            *anim = ((Anim **)object->animData)[index];
        }
    } while (0);
}

/* Whether a part is hidden: by itself, with its parent, or by its animation. */
#define GET_HIDDEN(parent, node, frame, anim, index, hidden)                  \
    hidden = (node)->flags & NODE_HIDDEN;                                    \
    if (hidden == 0) {                                                        \
        hidden = (parent)->nodeFlags & 0x80;                                  \
        if (hidden == 0) {                                                    \
            s32 above = (parent)->nodeFlags & 4;                              \
                                                                              \
            if (anim != NULL && (index = (node)->anim.indices[2]) >= 0 &&     \
                (u8)IsKeyedOn(frame, &anim->tracks[2][index])) {          \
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
            GetTrackPosition(frame, &anim->tracks[0][index], &(node)->offset);             \
        }                                                                               \
        if (!((node)->flags & 8) && (index = (node)->anim.indices[1]) >= 0) {           \
            GetTrackTurn(frame, &anim->tracks[1][index], (Quaternion *)&(node)->turn); \
        }                                                                               \
    }

/* Notes in a part with a shape of its own which frame of which animation it has. */
#define SET_SHAPE_PLACE(node, frame)                                          \
    if ((s8)(node)->unk53 >= 0) {                                             \
        (node)->unk54.word &= 0xF;                                            \
        (node)->unk54.word |=                                                 \
            (frame << 12) |                                                   \
            (g_drawnObject->unkA4.value & 1                                      \
                 ? g_drawnObject->unkA4.value & 0xFF0                            \
                 : g_drawnObject->unkA4.array[(node)->anim.indices[0]] & 0xFF0); \
    }

#define DRAW_SPRITE_PART(node)                                                \
    if (UpdatePart(node)) {                                                   \
        for (i = 0, camera = g_cameras; i < 1; i++, camera++) {              \
            if (camera->flags & 2) {                                          \
                g_drawCamera = camera;                                          \
                DrawBillboard(node);                                          \
            }                                                                 \
        }                                                                     \
    }

/* What the last track of a part gives: a size, a radius or a colour. */
#define GET_TRACK_VALUE(frame, anim, index, value)                            \
    GetTrackPosition(frame < 0 ? 0 : frame, &anim->tracks[3][index], value)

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
void DrawChildParts(Object *parent)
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
            if ((s8)PlaceAttachedObject((ObjectNode *)parent, (Object *)node)) {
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
        if (g_drawnObject->flags & 4) {
            node->flags &= ~(NODE_HIDDEN | 4 | 0x80);
            state = PART_RESET;
            if (kind == 7) {
                StartModelAnimation(node->unk58, 1);
            } else if (kind == 4 && node->unk70 == 0) {
                AddLight(g_drawnObject, (Light *)node);
            }
        } else {
            state = node->flags & PART_SKIPPED;
            if (state != 0) {
                if (g_drawnObject->nodeFlags & (NODE_DELETE | NODE_RELIGHT)) {
                    state = PART_RESET;
                }
            } else if ((node->flags & 0x91) == 0x10) {
                state = PART_DRAWN;
            }
        }
        GetPartPlace(g_drawnObject, node, &frame, &anim);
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
                DrawPart(g_drawnObject, node, (MeshPart *)&node->unk54, index);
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
            sphere->next = g_drawnObject->spheres;
            g_drawnObject->spheres = sphere;
        } else if (kind == 4) {
            if (anim != NULL && (index = node->anim.indices[3]) >= 0) {
                GET_TRACK_VALUE(frame, anim, index, &value);
                SetLightRgb((Light *)node, &value);
            }
            node->flags |= NODE_RELIGHT;
        } else if (kind == 8) {
            if ((g_flags & 0x10) && !(node->flags & 4) && anim != NULL) {
                g_shownView.from = node;
            }
            if (anim != NULL) {
                if ((index = (s8)node->unk52) >= 0) {
                    GetTrackValue(frame, &anim->tracks[5][index], &node->unk54.half[0]);
                }
                if ((index = (s8)node->unk53) >= 0) {
                    GetTrackValue(frame, &anim->tracks[5][index], &node->unk54.half[1]);
                }
            }
        } else if (kind == 9) {
            if ((g_flags & 0x10) && !(node->flags & 4) && anim != NULL) {
                g_shownView.to = node;
            }
        }
        gte_SetRotMatrix(&parent->rotation);
        if ((g_drawnObject->flags & FLAGS_APART) == 0x8000000) {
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
        if ((g_drawnObject->flags & FLAGS_APART) == FLAGS_APART) {
            Tumble *tumble = (Tumble *)&node->offset;

            node->unk40.x = 0x800 - (NextRandom() & 0xFFF);
            node->unk40.y = (NextRandom() & 0xFFF) + 0x1000;
            node->unk40.z = 0x800 - (NextRandom() & 0xFFF);
            tumble->x = NextRandom() & 0xFFF;
            tumble->y = NextRandom() & 0xFFF;
            tumble->z = NextRandom() & 0xFFF;
            tumble->stepX = NextRandom() & 0x3FF;
            tumble->stepY = NextRandom() & 0x3FF;
            tumble->stepZ = NextRandom() & 0x3FF;
        } else if (state & (PART_RESET | PART_SKIPPED)) {
            node->unk40.x = node->unk40.y = node->unk40.z = 0;
        } else {
            VEC_SUB(&node->unk40, &node->position, (Vec3 *)g_partMatrix.t);
        }
        if (!(node->flags & 8)) {
            if ((g_drawnObject->flags & FLAGS_APART) == 0x8000000) {
                Tumble *tumble = (Tumble *)&node->offset;

                TurnLoadedMatrixXYZ(&node->rotation, tumble->x, tumble->y, tumble->z);
            } else {
                ApplyTurn((MATRIX *)&node->rotation, &node->turn);
            }
            if (kind == 5 && (index = node->unk52) != 0) {
                Object *found[2];
                ObjectChannel *channel = &g_drawnObject->channels[index - 1];

                if (g_drawnObject->kind == 0) {
                    index = 0;
                    found[0] = NULL;
                } else {
                    index = g_nearHandlers[g_drawnObject->kind](g_drawnObject, found, -index);
                }
                AimChannelAt(channel, found[0], index);
            }
            DrawChildParts((Object *)node);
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
INCLUDE_ASM("build/cerberus/asm/nonmatchings/object_draw", PrepareObjectDraw);
#else
/* What is left: 2 of 465 words: the branch for a shadow that is not to be seen goes to the test
 * for NULL, with 0 loaded in its delay slot, where the original goes past that with a nop.
 * A plain || or a yes/no helper matches the branch, but then the second test of shadow goes away or
 * a set of 0 and 1 is added. About 70 forms were tried. */
/* Gets an object ready to be drawn: whether it is in view, its colour, and its shadow. */
void PrepareObjectDraw(Object *object)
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
        VEC_DIFFERENCE(place, object->lastPosition, object->lastStep);
        if ((s8)IsInView(&place, object->flags & 0x10 ? -1 : object->unk7A)) {
            if (object->flags & 0x4000000) {
                SCRATCHPAD->unkAC = D_8011D644[0].id;
            } else if ((object->flags & 0x10) && ((MoverData *)object->data)->unk10 > 0) {
                SCRATCHPAD->unkAC = GetPortraitSheetId();
            }
            if (object->flags & 0x100000) {
                if (object->flags & 0x8000) {
                    lit = *(s32 *)&object->red & 0xFFFFFF;
                } else if ((s8)SetLightLevels(&place, object->unk7A, -1, -1, NULL)) {
                    lit = GetFlatLitColor((CVECTOR *)&object->red);
                } else {
                    visible = 0;
                    goto hidden;
                }
                effect = (((u32)object->flags >> 17) << 29) | 0x1000000;
                SCRATCHPAD->unkA4 = lit | effect;
            } else {
                if (object->flags & 0x1000) {
                    s32 level = (g_darkness >> 5) + 0x7F;

                    shade = &color;
                    if ((u32)level > 0xFF) {
                        level = 0xFF;
                    }
                    *(s32 *)&color = ((level & 0xFF) << 16) | ((level & 0xFF) << 8) | level;
                    brightness = 0x1000 - g_darkness;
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
                if (!(s8)SetLightLevels(&place, object->unk7A, brightness, ambient, shade)) {
                    visible = 0;
                    goto hidden;
                }
            }
            AnimateModel(object->unk60);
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
                    rise = object->position.y - object->lastStep.y - ground.y;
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
                    height = object->position.y - object->lastStep.y - g_viewPosition.y;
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
    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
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
                    EstimateLength(delta.x, delta.y, delta.z) > 0x50000) {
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
                DrawSquareShadow(shadow);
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
void DrawObject(Object *object)
{
    s32 i;
    Camera *camera;
    s32 left;
    ObjectTrack *track;

    STACK_TO_SCRATCHPAD();
    PrepareObjectDraw(object);
    STACK_FROM_SCRATCHPAD();
    if (!(object->flags & 1) || (object->nodeFlags & (NODE_RELIGHT | NODE_DELETE | 4)) != 4) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & (NODE_HIDDEN | NODE_DELETE))) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        object->spheres = NULL;
        g_drawnObject = object;
        DrawChildParts(object);
        if (object->spheres != NULL) {
            object->spheres->flags |= 0x40;
        }
        if (object->flags & 4) {
            object->flags &= ~4;
            object->nodeFlags &= ~4;
            StartModelAnimation(object->unk60, 1);
        }
        object->nodeFlags &= ~NODE_RELIGHT;
    }
    STACK_TO_SCRATCHPAD();
    left = object->trackCount;
    if (left != 0) {
        track = object->tracks;
        do {
            if (track->unk0A != 0 && track->unk09 == 0
                && (s8)UpdateTrail((Trail *)track, NULL, NULL, 0)) {
                for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
                    g_drawCamera = camera;
                    DrawTrail((Trail *)track, NULL, NULL);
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
            g_objectList = (object);                                            \
        } else {                                                              \
            (last)->next = (object);                                          \
        }                                                                     \
    } while (0)

/* Moves and draws all objects of the scene, and takes out the ones that are to go. */
void UpdateObjects(void)
{
    Object *last;
    Object *held;
    Object *object;
    Object *next;

    ReadControllers(0);
    STACK_TO_SCRATCHPAD();
    last = NULL;
    TestHits();
    STACK_FROM_SCRATCHPAD();
    object = g_objectList;
    held = NULL;
    if (object != NULL) {
draw:
        next = object->next;
        if ((object->nodeFlags & NODE_DELETE) && !(object->flags & 0x2000)) {
            if (object->holder == NULL) {
                LINK_AFTER(last, next);
                if (object->flags & 0x10) {
                    object->flags &= ~0x10;
                } else {
                    FreeObject(object);
                }
            }
        } else {
            MoveObject(object);
            if (object->holder != NULL && object->holder->unk50 == 0
                && (object->holder->flags & 0x2000)) {
                LINK_AFTER(last, next);
                object->next = held;
                held = object;
            } else {
                last = object;
                DrawObject(object);
            }
        }
        object = next;
        if (object != NULL) {
            goto draw;
        }
    }
    object = g_world->objects;
    if (object != NULL) {
        g_world->objects = NULL;
        LINK_AFTER(last, object);
        goto draw;
    }
    object = held;
    if (object != NULL) {
        LINK_AFTER(last, object);
        do {
            DrawObject(object);
            object = object->next;
        } while (object != NULL);
    }
}

/* Draws the faces of one part. */
void DrawPartFaces(ObjectNode *node)
{
    SVECTOR eye;
    Camera *camera;
    s32 i;
    NodeFaces *faces = (NodeFaces *)&node->unk54;

    if (faces->faceCount == 0) {
        return;
    }
    g_partMatrix = *(MATRIX *)&node->rotation;
    MARK_THING(node);
    g_flags &= ~1;
    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
        g_drawCamera = camera;
        if (camera->flags & 2) {
            SET_PART_VIEW(eye);
            DrawModelFaces(g_drawnObject->vertices,
                          &((ModelFace *)g_drawnObject->faces)[faces->firstFace], faces->faceCount);
        }
    }
}

/* Moves and draws the parts below another one. */
void DrawChildNodes(ObjectNode *parent)
{
    ObjectNode *node;
    s32 kind;
    Camera *camera;
    s32 i;

    for (node = parent->child; node != NULL; node = node->next) {
        node->flags &= ~(NODE_RELIGHT | 4);
        kind = node->kind;
        if (g_drawnObject->flags & 4) {
            node->flags |= NODE_RELIGHT;
            if (kind == 7) {
                StartModelAnimation(node->unk58, 1);
            }
        }
        node->flags |= parent->flags & (NODE_RELIGHT | 4);
        if ((node->flags & (NODE_RELIGHT | 4)) != 4) {
            gte_SetRotMatrix(&parent->rotation);
            ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
            MOVE_WITH_PARENT(node, parent);
            if (!(node->flags & 8)) {
                ApplyTurn((MATRIX *)&node->rotation, &node->turn);
                DrawChildNodes(node);
            }
            if (kind == 5) {
                if ((node->flags & 0x14) == 0x10) {
                    DrawPartFaces(node);
                }
            } else if (kind == 7) {
                if ((node->flags & 0x14) == 0x10) {
                    g_viewPosition = node->position;
                    if (UpdatePart(node)) {
                        for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
                            if (camera->flags & 2) {
                                g_drawCamera = camera;
                                DrawBillboard(node);
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Moves and draws an object, with its shadow. */
void DrawShadowedObject(Object *object)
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
    inView = IsInView(&object->lastPosition, object->unk7A);
    if ((s8)inView) {
        if (!(object->flags & 0x100000)) {
            *(s32 *)&object->red = 0x808080;
        }
        if (object->flags & 0x8000) {
            color = *(s32 *)&object->red & 0xFFFFFF;
        } else if (!(s8)SetLightLevels(&object->lastPosition, object->unk7A, -1, -1, NULL)) {
            inView = 0;
            goto hidden;
        } else {
            color = GetFlatLitColor((CVECTOR *)&object->red);
        }
        lit = (((u32)object->flags >> 17) << 29) | 0x1000000;
        SCRATCHPAD->unkA4 = color | lit;
        AnimateModel(object->unk60);
        object->flags &= ~1;
    }
hidden:
    object->flags &= ~0x80;
    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
        camera->unk02 = 0;
        if (!(s8)inView) {
            camera->unkB8 = 0;
            camera->flags &= ~2;
        }
    }
    if (!(object->flags & 1) || !(object->nodeFlags & 4)) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & NODE_HIDDEN)) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        g_drawnObject = object;
        DrawChildNodes((ObjectNode *)object);
        if ((object->flags & 4) || (object->nodeFlags & NODE_RELIGHT)) {
            object->flags &= ~4;
            object->nodeFlags &= ~(NODE_RELIGHT | 4);
            StartModelAnimation(object->unk60, 1);
        }
        if (!(object->nodeFlags & 5)) {
            if (object->unkC8 != NULL && !(object->unkC8->flags & NODE_HIDDEN)) {
                g_viewPosition = object->position;
                object->unkC8->unk60.half[0] = 0;
                object->unkC8->unk60.half[1] = object->heading;
                DrawSquareShadow(object->unkC8);
            }
        }
    }
    SCRATCHPAD->unkA4 = 0;
}

/* Gives a part the shape that a track has at a time. In a loop, and apart from the test of anim:
 * that is what the registers of DrawShapedPartFaces need. */
#define SHAPE_PART(time, anim, track, part)                                               \
    do {                                                                                  \
        if (track >= 0 && g_drawnObject->unk80 != 0) {                                       \
            MorphPart(time, &anim->tracks[4][track], (Mesh *)g_drawnObject, part);       \
        }                                                                                 \
    } while (0)

/* Draws the faces of one part of an object, with the shape that they have now. Name guessed. */
void DrawShapedPartFaces(ObjectNode *node, s32 track)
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
        anim = g_drawnObject->animData;
        time = node->unk54.word >> 12;
    }
    *(RotMatrix *)&g_partMatrix = node->rotation;
    MARK_THING(node);
    g_flags &= ~1;
    for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
        g_drawCamera = camera;
        if (camera->flags & 2) {
            if (anim != NULL) {
                SHAPE_PART(time, anim, track, part);
            }
            SET_PART_VIEW(eye);
            DrawModelFaces(g_drawnObject->vertices,
                           &((ModelFace *)g_drawnObject->faces)[part->firstFace], part->faceCount);
        }
    }
}

/* DrawObjectChildParts uses the vector of NormalizeToScratch for what it reads from tracks. */
#define TRACK_VALUE ((Vec3 *)&g_scratch.normal)

/* Moves and draws the parts below another one of an object that is not a warrior. */
void DrawObjectChildParts(Object *parent)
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
        if (g_drawnObject->flags & 4) {
            node->flags &= ~(NODE_HIDDEN | 4 | 0x80);
            state = PART_RESET;
            if (kind == 7) {
                StartModelAnimation(node->unk58, 1);
            }
        } else {
            state = node->flags & PART_SKIPPED;
            if (state != 0) {
                if (g_drawnObject->nodeFlags & NODE_DELETE) {
                    state = PART_RESET;
                }
            } else if ((node->flags & 0x91) == 0x10) {
                state = PART_DRAWN;
            }
        }
        GetPartPlace(g_drawnObject, node, &frame, &anim);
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
                DrawShapedPartFaces(node, (s8)node->unk53);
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
            sphere->next = g_drawnObject->spheres;
            g_drawnObject->spheres = sphere;
        }
        gte_SetRotMatrix(&parent->rotation);
        ApplyRotMatrixLV((VECTOR *)&node->offset, (VECTOR *)&node->position);
        MOVE_WITH_PARENT(node, parent);
        if (!(node->flags & 8)) {
            ApplyTurn((MATRIX *)&node->rotation, &node->turn);
            DrawObjectChildParts((Object *)node);
        }
    }
}

/* Draws an object if it is in view, and keeps track of whether it is (0x01 in its flags: not). */
void DrawObjectIfInView(Object *object)
{
    s32 brightness;

    AdvanceAnimation(object);
    if (object->holder != NULL) {
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = object->unk7A;
    }
    object->flags |= 1;
    if ((s8)IsInView(&object->lastPosition, object->unk7A)) {
        brightness = FIXED_ONE;
        if (!(object->flags & 0x8000)) {
            brightness = -1;
        }
        if ((s8)SetLightLevels(&object->lastPosition, object->unk7A, brightness, brightness,
                               NULL)) {
            AnimateModel(object->unk60);
            object->flags &= ~1;
        }
    }
    if (!(object->flags & 1) || !(object->nodeFlags & 4)) {
        if ((object->flags & 5) == 1 || (object->nodeFlags & (NODE_HIDDEN | NODE_DELETE))) {
            object->nodeFlags |= 4;
        } else {
            object->nodeFlags &= ~4;
        }
        g_drawnObject = object;
        DrawObjectChildParts(object);
        if (object->flags & 4) {
            object->flags &= ~4;
            object->nodeFlags &= ~4;
            StartModelAnimation(object->unk60, 1);
            object->lastPosition = object->position;
        }
    }
}

/* Puts a part of the scene back as it is at the start. Name guessed. */
void ResetScenePart(ObjectNode *node, ObjectNode *parent)
{
    node->unk40.x = node->unk40.y = node->unk40.z = 0;
    node->flags &= 0x7A;
    if (parent != NULL && (parent->flags & NODE_HIDDEN)) {
        node->flags |= NODE_HIDDEN;
    }
    if (node->kind == 1) {
        Object *object = (Object *)node;

        RestartModelAnim(object);
        object->flags &= ~0x7E5E04;
        if (object->flags & 0x8000) {
            object->nodeFlags |= NODE_HIDDEN;
            object->flags |= 0x800;
        }
        if (object->flags & 0x10000) {
            object->flags |= 0x4000;
        }
        StepObjectAnim(object, 0);
    } else if (node->kind == 2) {
        node->flags |= NODE_RELIGHT;
        StartModelAnimation(((Prop *)node)->model, 0);
    } else if (node->kind == 7) {
        StartModelAnimation(node->unk58, 0);
        if (parent == NULL && node->anim.track != NO_TRACK) {
            node->anim.track->time = -0x80;
        }
    } else if (node->kind == 3) {
        if (node->unk53 < 12) {
            TriggerEmitter((SoundEmitter *)node, -1);
        }
    }
}

/* Makes the model of a node ready to be drawn, from its start if bit 8 of unk52 is set. Returns 0
 * if there is nothing to draw. */
static __inline__ s8 StartModel(ObjectNode *node)
{
    if (!AnimateModel(node->unk58)) {
        if (!(*(u16 *)&node->unk52 & 8)) {
            node->flags |= NODE_HIDDEN;
            return 0;
        }
        StartModelAnimation(node->unk58, 0);
        AnimateModel(node->unk58);
    }
    *(u16 *)&node->unk52 &= ~8;
    return 1;
}

/* Updates and draws what hangs on a part or an object, with all parts below it. Object is the one
 * that the part belongs to. */
void DrawAttachments(ObjectNode *parent, Object *object, s32 flags)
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
            if (!(s8)PlaceAttachedObject(parent, (Object *)node)) {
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
            node->flags |= NODE_HIDDEN;
            goto show;
        }
        if (!(state & 0x80) && kind == 1) {
            state &= ~8;
            bits = node->flags & 1;
            if (!(node->flags & 0x81)) {
                node->flags &= ~4;
            }
            g_updateHandlers[owner->updateIndex](owner);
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
            ResetScenePart(node, (ObjectNode *)object);
            PoseNode(owner, parent, node);
            if (kind == 1) {
                if (!(state & 0x80) && (owner->flags & 0x8000)) {
                    node->flags &= ~NODE_HIDDEN;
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
                KeyTrack *track = &((Anim *)owner->animData)->tracks[2][node->anim.indices[2]];

                track->flags &= ~8;
                bits = ((u8)IsKeyedOn(track->time, track) != 0) << 7;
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
                        PoseNode(owner, parent, node);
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
                    if ((s8)IsInView(&owner->lastPosition, owner->unk7A) &&
                        (s8)SetLightLevels(&owner->lastPosition, owner->unk7A, -1, -1, NULL)) {
                        owner->flags &= ~1;
                        if (state & 0x10) {
                            STACK_TO_SCRATCHPAD();
                            AnimateModel(owner->unk60);
                            DrawPart(owner, node, (MeshPart *)&owner->spheres, state);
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
                    DrawPart(owner, node, (MeshPart *)&node->unk54, state);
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

                        ScrollNodeTexture(sprite);
                        size = sprite->unk5C + sprite->unk5E;
                        if (!(s8)IsInView(&g_viewPosition, size) ||
                            !(s8)SetLightLevels(&sprite->position, size, -1, -1, NULL)) {
                            state &= ~0x10;
                        }
                    } else if (owner->flags & 1) {
                        state &= ~0x10;
                    }
                    if (state & 0x10) {
                        STACK_TO_SCRATCHPAD();
                        if (StartModel(sprite)) {
                            for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
                                if (camera->flags & 2) {
                                    g_drawCamera = camera;
                                    DrawBillboard(sprite);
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
            PoseNode(owner, parent, node);
            node->unk40.x = node->position.x - g_viewPosition.x;
            node->unk40.y = node->position.y - g_viewPosition.y;
            node->unk40.z = node->position.z - g_viewPosition.z;
            if (state && node->child != NULL) {
                DrawAttachments(node, owner, state);
            }
        }
    done:
        if (owner != object) {
            if ((owner->flags & 8) && (count = owner->trackCount) != 0) {
                trail = owner->tracks;
                do {
                    if (trail->unk0A != 0 && trail->unk09 == 0 &&
                        (s8)UpdateTrail((Trail *)trail, NULL, NULL, 0)) {
                        for (i = 0, camera = g_cameras; i < 1; i++, camera++) {
                            g_drawCamera = camera;
                            DrawTrail((Trail *)trail, NULL, NULL);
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
