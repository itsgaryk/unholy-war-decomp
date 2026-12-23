#ifndef WORLD_H
#define WORLD_H

#include "object.h"

/*
 * What the objects stand in: the lists of everything that is drawn, and the ground with its sectors.
 * Names are guesses from use, as in object.h.
 */

/* The word in front of a loaded model that has animated textures. */
typedef struct {
    u32 count : 8;
    u32 time : 24; /* when the animation was started */
} ModelHeader;

/* One corner of a face, in units of 32 (positions of objects are shifted right by 5 to compare). */
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u8 unk06[0xA];
} GroundVertex;

/* A quad that can be walked on. */
typedef struct {
    s32 *unk00;      /* flags of its material? */
    u16 vertices[4]; /* index into Ground.vertices */
    s32 distance;    /* of its plane from the origin, along the normal: unit 1 / 0x200 */
    s16 normalX;
    s16 normalY;
    s16 normalZ;
    s16 flags;
} GroundFace;

/* GroundFace.flags */
#define FACE_ALWAYS_WALKABLE 0x01 /* however steep it is (StepToNeighbourFace) */

/* One for each face, in an array right behind the faces. */
typedef struct {
    u8 unk00;
    u8 unk01;
    s8 sector; /* negative for none */
    u8 unk03;
    u16 neighbours[4]; /* over each edge: (face + 1) << 3 | edge of that face, or 0 */
} FaceLink;

/* The piece of ground that Object.ground points to. It starts like any other ObjectNode. */
typedef struct Ground {
    struct Ground *unk00; /* the next one in World.grounds */
    ObjectNode *next;
    ObjectNode *child;
    u8 unk0C[0x14];
    RotMatrix rotation;
    Vec3 position;
    Vec3 movement; /* how far it moves */
    u8 unk4C[4];
    u8 kind;
    u8 nodeFlags;
    u8 unk52;
    u8 unk53;
    s16 faceCount;
    s16 unk56;
    GroundFace *faces;
    GroundVertex *vertices;
    s32 unk60;
    s32 flags; /* with 0x12 set the vertices have to be rotated first */
    Vec3 center;
    u8 unk74[6];
    s16 radius;
} Ground;

#define GROUND_LINKS(ground) ((FaceLink *)&(ground)->faces[(ground)->faceCount])

/* The sector that an object with a ground stands in, negative for none. */
#define OBJECT_SECTOR(object)                                                 \
    (GROUND_LINKS((object)->ground)[&(object)->ground->faces[(object)->groundIndex] - \
                                    (object)->ground->faces].sector)

/* The sector of a face, negative for none. */
#define FACE_SECTOR(ground, face) (GROUND_LINKS(ground)[(face) - (ground)->faces].sector)

/* A way from one sector to others: an edge of its ground. */
typedef struct {
    u16 left; /* the ends of the edge: index into Ground.vertices */
    u16 right;
    u8 unk04[4];
    u8 sectors[4]; /* the ones that it leads to, 0xFF for none. All but the first need a jump? */
    u8 others[4];  /* the way back in that sector: index into its passages << 2, and two flags */
    u8 unk10[0x10];
} Passage;

/* A part of the level: what can be seen from it, and how it behaves. */
typedef struct {
    u8 unk00; /* the same for sectors that see each other? (CheckSameGround) */
    u8 passageCount;
    u8 visited; /* set while a way through it is searched (FindStraightPath) */
    u8 flags; /* 0xF8: nobody can be there */
    Ground *ground;
    Passage *passages;
    u16 (*links)[4]; /* a bit for each passage that leads to each sector, by GET_ANSWER */
    u16 (*routes)[4]; /* to each sector, by GET_ANSWER: index into Level.routes, 0xFFFF for none */
} Sector;

typedef struct {
    u8 unk00[4];
    struct Landing *landings; /* sorted by FindPath */
    struct LinkedNode *jumps;
    struct PathStep *nodes; /* corners that a way through the level can go around */
    u16 **ways; /* lists of nodes: the count, then the indices */
    u16 **routes; /* lists of ways between two sectors: the count, then the indices */
    u8 unk18[0x14];
    Sector sectors[1]; /* as many as the level has */
} Level;

/* A light. It starts like an ObjectNode. */
typedef struct Light {
    struct Light *next;
    ObjectNode *unk04;
    ObjectNode *child;
    u8 unk0C[0x14];
    RotMatrix rotation;
    Vec3 position;
    Vec3 offset; /* taken off position */
    u8 unk4C[4];
    u8 unk50;
    u8 nodeFlags;
    u8 unk52;
    u8 kind; /* kind: 1 shines everywhere, 2 from its position */
    u16 red;
    u16 green;
    u16 blue;
    u16 shownRed; /* the same, as last taken over by UpdateLights */
    u16 shownGreen;
    u16 shownBlue;
    SVECTOR direction; /* as the camera sees it, but as loaded for kind 1 (TurnLightsToView) */
    s32 range;
    s32 fadeDistance; /* closer to the end of the range than this, it fades out */
    Object *object; /* what it belongs to */
} Light;

/* Something with a model that stands in the level. It starts like an ObjectNode. */
typedef struct Prop {
    struct Prop *next;
    u8 unk04[0x1C];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x11];
    u8 nodeFlags;
    u16 unk52; /* its place in what World.unk98 is, times 4 */
    s16 faceCount; /* as in a Ground */
    s16 unk56;
    GroundFace *faces;
    void *vertices; /* if unk56 is not above 0: the Ground that has them */
    void *unk60;
    s32 flags;
    u16 radius;
} Prop;

/* What is drawn and updated each frame. It starts like an ObjectNode, for the camera. */
typedef struct {
    ObjectNode *unk00;
    ObjectNode *next;
    ObjectNode *child;
    u8 unk0C[0x14];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x10];
    u8 unk50;
    u8 nodeFlags;
    u8 sceneStarted; /* 1: the scene has been started (StartScene) */
    u8 unk53;
    u8 unk54[0xC];
    Ground *grounds;
    Prop *props;
    void *unk68[7]; /* lists of sound emitters, by kind? (StartScene) */
    Object *unk84;
    u8 unk88[8];
    Light *lights; /* the ones with unk53 == 2 come first (AddLight) */
    s32 unk94;
    u8 *unk98; /* the light on each face, for DrawPart? */
    Object *objects;
    SVECTOR ambientColor; /* copied to rotationX's place in the scratchpad (ResetSceneLighting) */
    CVECTOR unkA8;
    CVECTOR unkAC;
    CVECTOR unkB0;
    Vec3 least; /* the box around everything (PlaceOnGround) */
    Vec3 most;
    Level *level;
} World;

extern World *g_world;

#endif
