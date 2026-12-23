#ifndef COMPUTER_FIGHTER_H
#define COMPUTER_FIGHTER_H

#include "object.h"
#include "u_8001D088.h"

s32 GetAnimIndex(Object *object);
void SetAnimFrame(Object *object, u32 frame, s32 anim);
void PlaceOnGround(void *object, void *source, s32 (*place)(), ...);
s8 IsShotClear(Object *projectile, Object *object);
s32 GetAnimProgress(Object *object);
/* In path_find: finds the way to a sector, into g_objectPath. */
void FindPath(Object *object, s32 sector, s32 answer, Vec3 *target, s32 targetSector,
                   s32 targetAnswer);
s16 DirectionToButtons(Vec3 *direction, s32 *buttons);

/* A step on the way that the computer player walks. */
typedef struct PathStep {
    Vec3 position;
    u8 flags;
    u8 sector;
    u16 count; /* of the first one: how many there are. In Level.nodes: the side of the way that the
                * corner is on, 0 or 1 */
} PathStep;

extern PathStep g_objectPath[];
extern s32 (*g_characterHandlers[])(Object *object, s32 event, s32 arg);

/* In shots. */
s8 IsWithinSweep(Object *object, Vec3 *position, Vec3 *step, s32 radius);

/* The points and faces that a shape is made of. */
typedef struct {
    u8 unk00[4];
    u16 vertices[4]; /* index into Mesh.vertices */
    s32 distance;
    SVECTOR normal;
} MeshFace;

typedef struct {
    u8 unk00[0x58];
    MeshFace *faces;
    ModelVertex *vertices;
    u8 unk60[0x20];
    SVECTOR **shapes; /* the places of the points of a part, one list for each shape it can take */
} Mesh;

/* Some of the points and faces of a Mesh. */
typedef struct {
    s32 place; /* as in Object.unkA4; the lower four bits are the number of its trail, or 0 */
    s16 firstVertex;
    s16 vertexCount;
    s16 firstFace;
    s16 faceCount;
} MeshPart;

/* The animation data an object's unk7C points to, and where in it the object is. */
typedef struct Anim {
    s8 counts[6]; /* of each of tracks; [1] is also that of the words in Object.unkA4.array */
    u8 flags; /* 0x08: see BindAnimTracks */
    u8 unk07;
    s32 frameCount;
    KeyTrack *tracks[6]; /* a part names its own in each (BindAnimTracks) */
} Anim;

/* A key of a value that follows a curve. */
typedef struct {
    u32 time; /* see KEY_TIME */
    s32 value;
    s32 leave; /* the slope of the curve after the key, */
    s32 enter; /* and before it */
} CurveKey;

/* A key of a shape. */
typedef struct {
    u32 time;
    s32 shape; /* index into Mesh.shapes */
} ShapeKey;

/* A turn around any axis, in 14 bits. */
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 w;
} Quaternion;

typedef struct {
    u32 time;
    s16 angle; /* from the key before to this one, */
    s16 spins; /* and how many half turns more */
    Quaternion turn;
} TurnKey;

/* A key of a place, which moves along a curve. */
typedef struct {
    u32 time;
    Vec3 place;
    Vec3 leave; /* as in CurveKey */
    Vec3 enter;
} PlaceKey;

/* How fast to start from a key and to stop at one. A track has them in front of its keys. */
typedef struct {
    s16 stopAt; /* 5 bits: the part of the time at which it begins to stop, */
    s16 startUntil; /* and to which it starts */
    s32 stop;
    s32 start;
} Ease;

extern u32 g_reciprocals[]; /* 0x100000 divided by the index, up to 0x100 */

s32 GetKeyBlend(s32 time, u32 when, u32 from, u32 to, u32 *keys);

/* What a part of an object is playing: frame << 12 | animation << 4. */
typedef struct {
    s32 place;
} AnimChannel;

/* unkA4 holds the place itself, or with bit 0 clear points to one for each part. */
#define GET_ANIM_PLACE(object, index, frame, anim)                                             \
    do {                                                                                       \
        s32 value_ = (object)->unkA4.value;                                                    \
                                                                                               \
        if (value_ & 1) {                                                                      \
            *(frame) = value_ >> 12;                                                           \
            *(anim) = (object)->animData;                                                         \
        } else {                                                                               \
            /* the order of the sum is that of the original */                                 \
            AnimChannel *channel_ = (AnimChannel *)((index) * sizeof(AnimChannel) + value_);   \
                                                                                               \
            *(frame) = channel_->place >> 12;                                                  \
            *(anim) = ((Anim **)(object)->animData)[(channel_->place >> 4) & 0xFF];               \
        }                                                                                      \
    } while (0)

/* Changes some bits of one entry of unkA4, or of unkA4 itself if it holds the only one. */
#define SET_CHANNEL(object, index, mask, bits)                                \
    do {                                                                      \
        s32 *channel_ = (object)->unkA4.array;                                \
                                                                              \
        if ((s32)channel_ & 1) {                                              \
            channel_ = &(object)->unkA4.value;                                \
        } else {                                                              \
            channel_ += (index);                                              \
        }                                                                     \
        *channel_ = (*channel_ & (mask)) | (bits);                            \
    } while (0)

s32 GetAnimProgress(Object *object);
/* In path_find: finds the way to a sector, into g_objectPath. */
void FindPath(Object *object, s32 sector, s32 answer, Vec3 *target, s32 targetSector,
                   s32 targetAnswer);

/* A place that the computer player may walk to. A character's handler gets each with event 0. */
typedef struct LinkedNode {
    struct LinkedNode *unk00;
    u8 unk04[0x30];
    Vec3 position;
    u8 unk40[0x1D];
    u8 unk5D; /* the least answer to GET_ANSWER of an object that can use it */
    u8 unk5E; /* its sector */
    struct LinkedNode *partner; /* where one comes out that goes there */
    u8 unk64[4];
    struct LinkedNode *next;
} LinkedNode;

typedef struct {
    u32 count;
    LinkedNode *first;
} NodeList;

/* The start of what WarriorData.unk4C0 points to, for every character. */
typedef struct {
    u8 unk00;
    u8 unk01; /* signed? 0xFF, 0, 2 */
    u8 unk02;
    s16 unk04; /* health of the opponent */
    u32 unk08;
    u32 until; /* g_time up to which the target is kept */
    u8 unk10[4];
    Object *target;
    u8 unk18[0xC];
    NodeList nodes;
} Chase;

LinkedNode *FindRetreatPlace(Object *object, Object *enemy, Chase *chase, s32 range);
Object *PickChaseTarget(Object *object, WarriorData *data, Chase *chase);

#endif
