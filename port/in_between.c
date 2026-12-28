/*
 * Where the corners of the game's drawing packets are halfway between two pictures: see in_between.h.
 *
 * A corner is noted with its vertex and the matrix that brings it to the view. The corner a turn earlier is
 * - for a thing that has moved: its vertex and its matrix of that time;
 * - for all else, as the ground and what is new: the same place in the world, seen by the camera of
 *   that time.
 * Halfway is the middle of both before the projection. The game's whole-number places on the screen are only
 * shifted by the difference, so what doesn't move stays exactly where it is.
 */
#include <math.h>
#include <string.h>

#include "in_between.h"
#include "object.h"
#include "scratch.h"
#include "cerberus/frame.h"
#include "cerberus/render.h"

#define MOST_VIEWS 16
#define MOST_THINGS 2048 /* a power of 2, as are the next two */
#define MOST_POINTS 32768
#define MOST_VERTICES 32768
#define MOST_MATRICES 4096
#define MOST_FACES 8192

#define RAM_START 0x80000000
#define RAM_WORDS 0x80000
#define ADDRESS_BITS 0xFFFFFF
#define UNIT 32.0 /* of the positions of objects, in one of the view */

/* A camera that turns or moves more than this in a turn has jumped to another place. */
#define MOST_TURN 0.8 /* the cosine */
#define MOST_CAMERA_STEP 4000.0
/* A thing that moves more than this (in the units of the view) has been put somewhere else. */
#define MOST_THING_STEP 1200.0
/* After a longer stop the picture before has nothing to do with this one. */
#define LONGEST_TURN 100000

typedef struct {
    double x, y, z;
} Point3;

typedef struct {
    s16 rotation[9];
    s32 translation[3];
} CameraView;

typedef struct {
    const void *id; /* its node or prop; NULL: what is drawn doesn't move */
    s32 position[3];
    s16 rotation[9];
    s32 matrices[4]; /* the first ones that it was drawn with, but not the view; -1 for none */
    s32 matrixCount;
} Thing;

typedef struct {
    s16 rotation[9];
    s32 translation[3];
    s32 screenDistance;
    s32 offset[2];
    s32 thing;
    s32 view;
    s32 isView; /* its vertices are places in the world */
    s32 number; /* in Thing.matrices */
} Matrix;

typedef struct {
    s16 vertex[3];
    s16 x, y; /* on the screen */
    s32 matrix;
    const void *from;
    s32 across; /* another point, which has the right x, or -1; as this one has only y */
    s32 isReady; /* the shift is known */
    float shiftX, shiftY;
} Point;

typedef struct {
    const void *from;
    s32 thing;
    s32 point;
} Vertex;

/* A face with the place in the drawing order that it has */
typedef struct {
    u32 *tag;
    s32 slot;
    u32 key;
} Face;

typedef struct {
    u32 firstPoint; /* the number in g_pointAt of points[0] */
    u64 time;
    s32 viewCount, thingCount, matrixCount, pointCount, faceCount;
    CameraView views[MOST_VIEWS];
    Thing things[MOST_THINGS];
    s16 thingAt[MOST_THINGS * 2]; /* by the hash of the id: index + 1 */
    Matrix matrices[MOST_MATRICES];
    Point points[MOST_POINTS];
    Vertex vertices[MOST_VERTICES * 2]; /* by the hash */
    Face faces[MOST_FACES];
    u32 keys[MOST_FACES * 2]; /* of the faces, by the hash */
} Picture;

s32 g_inBetween;

static Picture g_pictures[2];
static Picture *g_now = &g_pictures[0]; /* being drawn by the game */
static Picture *g_last = &g_pictures[1];
static s32 g_lastIsGood; /* g_last is from the turn before */
static u32 g_nextPoint = 1; /* numbers of all points, so that an old one is never taken for new */
static u32 g_pointAt[RAM_WORDS]; /* the point that was stored last at an address */
static s32 g_thing; /* being drawn */

/* The latest points that were not stored in the game's memory but in local variables */
#define LOCAL_POINTS 64
static struct {
    const void *at;
    u32 point;
} g_localPoints[LOCAL_POINTS];
static u32 g_localCount;

static s32 g_leaving[MOST_FACES]; /* faces of g_last */
static s32 g_leavingCount;
static s32 g_nextLeaving;

static u32 Hash(u32 value)
{
    value *= 0x9E3779B1;
    return value ^ value >> 15;
}

static void Clear(Picture *picture)
{
    picture->firstPoint = g_nextPoint;
    picture->viewCount = picture->matrixCount = picture->pointCount = picture->faceCount = 0;
    memset(picture->thingAt, 0, sizeof(picture->thingAt));
    memset(picture->vertices, 0, sizeof(picture->vertices));
    memset(picture->keys, 0, sizeof(picture->keys));
    memset(&picture->things[0], 0, sizeof(picture->things[0]));
    picture->things[0].matrices[0] = -1;
    picture->thingCount = 1;
    g_thing = 0;
}

/* Things */

static s32 FindThing(Picture *picture, const void *id, s32 add)
{
    u32 at = Hash((u32)id);
    s32 i;

    if (id == NULL) {
        return 0;
    }
    while ((i = picture->thingAt[at %= MOST_THINGS * 2]) != 0) {
        if (picture->things[i - 1].id == id) {
            return i - 1;
        }
        at++;
    }
    if (!add || picture->thingCount == MOST_THINGS) {
        return 0;
    }
    i = picture->thingCount++;
    picture->thingAt[at] = i + 1;
    memset(&picture->things[i], 0, sizeof(picture->things[i]));
    picture->things[i].id = id;
    picture->things[i].matrices[0] = -1;
    return i;
}

void Port_MarkThing(const void *node)
{
    Thing *thing;

    if (!g_inBetween) {
        return;
    }
    g_thing = FindThing(g_now, node, 1);
    thing = &g_now->things[g_thing];
    if (g_thing != 0) {
        memcpy(thing->position, &g_viewPosition, sizeof(thing->position));
        memcpy(thing->rotation, &((const ObjectNode *)node)->rotation, sizeof(thing->rotation));
    }
}

/* Points */

s32 InBetween_GetMatrix(const s16 *rotation, const s32 *translation, s32 screenDistance,
                        const s32 *offset)
{
    Matrix *matrix = &g_now->matrices[g_now->matrixCount - 1];
    CameraView *view = &g_now->views[g_now->viewCount - 1];
    Thing *thing = &g_now->things[g_thing];

    if (g_now->viewCount == 0 ||
        memcmp(view->rotation, &g_worldToView, sizeof(view->rotation)) != 0 ||
        memcmp(view->translation, g_worldToView.t, sizeof(view->translation)) != 0) {
        if (g_now->viewCount < MOST_VIEWS) {
            view = &g_now->views[g_now->viewCount++];
        }
        memcpy(view->rotation, &g_worldToView, sizeof(view->rotation));
        memcpy(view->translation, g_worldToView.t, sizeof(view->translation));
    }
    if (g_now->matrixCount != 0 && matrix->thing == g_thing &&
        matrix->view == g_now->viewCount - 1 &&
        memcmp(matrix->rotation, rotation, sizeof(matrix->rotation)) == 0 &&
        memcmp(matrix->translation, translation, sizeof(matrix->translation)) == 0 &&
        memcmp(matrix->offset, offset, sizeof(matrix->offset)) == 0 &&
        matrix->screenDistance == screenDistance) {
        return g_now->matrixCount - 1;
    }
    if (g_now->matrixCount == MOST_MATRICES) {
        return -1;
    }
    matrix = &g_now->matrices[g_now->matrixCount++];
    memcpy(matrix->rotation, rotation, sizeof(matrix->rotation));
    memcpy(matrix->translation, translation, sizeof(matrix->translation));
    memcpy(matrix->offset, offset, sizeof(matrix->offset));
    matrix->screenDistance = screenDistance;
    matrix->thing = g_thing;
    matrix->view = g_now->viewCount - 1;
    matrix->isView = memcmp(rotation, view->rotation, sizeof(view->rotation)) == 0 &&
                     translation[0] == view->translation[0] >> 5 &&
                     translation[1] == view->translation[1] >> 5 &&
                     translation[2] == view->translation[2] >> 5;
    matrix->number = -1;
    if (!matrix->isView && thing->matrixCount < 4) {
        matrix->number = thing->matrixCount++;
        thing->matrices[matrix->number] = g_now->matrixCount - 1;
    }
    return g_now->matrixCount - 1;
}

/* The point at an address of this picture or the last one, or NULL */
static Point *GetPoint(Picture *picture, const void *at)
{
    u32 number = 0;
    u32 word = ((u32)at - RAM_START) / 4;
    u32 i;

    if (word < RAM_WORDS) {
        number = g_pointAt[word];
    } else {
        for (i = 1; i <= LOCAL_POINTS && i <= g_localCount; i++) {
            if (g_localPoints[(g_localCount - i) % LOCAL_POINTS].at == at) {
                number = g_localPoints[(g_localCount - i) % LOCAL_POINTS].point;
                break;
            }
        }
    }
    number -= picture->firstPoint;
    return number < (u32)picture->pointCount ? &picture->points[number] : NULL;
}

static Point *AddPoint(const void *at)
{
    u32 word = ((u32)at - RAM_START) / 4;

    if (g_now->pointCount == MOST_POINTS) {
        return NULL;
    }
    if (word < RAM_WORDS) {
        g_pointAt[word] = g_nextPoint;
    } else {
        g_localPoints[g_localCount % LOCAL_POINTS].at = at;
        g_localPoints[g_localCount++ % LOCAL_POINTS].point = g_nextPoint;
    }
    g_nextPoint++;
    return &g_now->points[g_now->pointCount++];
}

static Vertex *FindVertex(Picture *picture, s32 thing, const void *from)
{
    u32 at = Hash((u32)from + thing * 0x10001);

    while (1) {
        Vertex *vertex = &picture->vertices[at % (MOST_VERTICES * 2)];

        if (vertex->from == NULL || (vertex->from == from && vertex->thing == thing)) {
            return vertex;
        }
        at++;
    }
}

void InBetween_StorePoint(void *to, const PointSource *source)
{
    Point *point;
    const s16 *place = to;

    if (source->matrix < 0 || source->matrix >= g_now->matrixCount ||
        (point = AddPoint(to)) == NULL) {
        return;
    }
    memcpy(point->vertex, source->vertex, sizeof(point->vertex));
    point->x = place[0];
    point->y = place[1];
    point->matrix = source->matrix;
    point->from = NULL;
    point->across = -1;
    point->isReady = 0;
    /* Only the vertices of a model stay at their addresses. */
    if ((u32)source->from - RAM_START < RAM_WORDS * 4) {
        Vertex *vertex = FindVertex(g_now, g_now->matrices[point->matrix].thing, source->from);

        point->from = source->from;
        vertex->from = source->from;
        vertex->thing = g_now->matrices[point->matrix].thing;
        vertex->point = point - g_now->points;
    }
}

void Port_CopyPoint(void *to, const void *fromX, const void *fromY)
{
    Point *across;
    Point *down;
    Point *point;

    if (!g_inBetween) {
        return;
    }
    across = GetPoint(g_now, fromX);
    down = GetPoint(g_now, fromY);
    if (across == NULL || down == NULL || (point = AddPoint(to)) == NULL) {
        return;
    }
    *point = *down;
    point->x = across->x;
    if (across != down) {
        point->across = across - g_now->points;
    }
}

/* Geometry */

static Point3 TurnPoint(const s16 *rotation, double x, double y, double z)
{
    Point3 result;

    result.x = (rotation[0] * x + rotation[1] * y + rotation[2] * z) / 4096.0;
    result.y = (rotation[3] * x + rotation[4] * y + rotation[5] * z) / 4096.0;
    result.z = (rotation[6] * x + rotation[7] * y + rotation[8] * z) / 4096.0;
    return result;
}

static Point3 TurnBack(const s16 *rotation, Point3 p)
{
    Point3 result;

    result.x = (rotation[0] * p.x + rotation[3] * p.y + rotation[6] * p.z) / 4096.0;
    result.y = (rotation[1] * p.x + rotation[4] * p.y + rotation[7] * p.z) / 4096.0;
    result.z = (rotation[2] * p.x + rotation[5] * p.y + rotation[8] * p.z) / 4096.0;
    return result;
}

static Point3 ToView(const Matrix *matrix, const s16 *vertex)
{
    Point3 result = TurnPoint(matrix->rotation, vertex[0], vertex[1], vertex[2]);

    result.x += matrix->translation[0];
    result.y += matrix->translation[1];
    result.z += matrix->translation[2];
    return result;
}

/* Where a point of one picture is in the view of another */
static Point3 Carry(Picture *from, Picture *to, const Point *point, Point3 here)
{
    const Matrix *matrix = &from->matrices[point->matrix];
    const Thing *thing = &from->things[matrix->thing];
    s32 otherIndex = FindThing(to, thing->id, 0);
    const Thing *other = &to->things[otherIndex];
    const CameraView *view = &from->views[matrix->view];
    const CameraView *otherView = &to->views[matrix->view < to->viewCount ? matrix->view : 0];
    const s16 *otherVertex = point->vertex;
    Point3 step = {0, 0, 0};
    Point3 place;

    if (point->from != NULL && (thing->id == NULL || otherIndex != 0)) {
        const Vertex *vertex = FindVertex(to, otherIndex, point->from);

        if (vertex->from != NULL) {
            otherVertex = to->points[vertex->point].vertex;
        }
    }
    if (otherIndex != 0 &&
        (memcmp(thing->position, other->position, sizeof(thing->position)) != 0 ||
         memcmp(thing->rotation, other->rotation, sizeof(thing->rotation)) != 0)) {
        step.x = (other->position[0] - thing->position[0]) / UNIT;
        step.y = (other->position[1] - thing->position[1]) / UNIT;
        step.z = (other->position[2] - thing->position[2]) / UNIT;
        if (step.x * step.x + step.y * step.y + step.z * step.z >
            MOST_THING_STEP * MOST_THING_STEP) {
            step.x = step.y = step.z = 0;
        } else if (matrix->number >= 0 && matrix->number < other->matrixCount) {
            return ToView(&to->matrices[other->matrices[matrix->number]], otherVertex);
        }
    } else if (!matrix->isView) {
        /* It stays where it is, but its shape can change. */
        Point3 change = TurnPoint(matrix->rotation, otherVertex[0] - point->vertex[0],
                             otherVertex[1] - point->vertex[1], otherVertex[2] - point->vertex[2]);

        here.x += change.x;
        here.y += change.y;
        here.z += change.z;
    }
    here.x -= view->translation[0] / UNIT;
    here.y -= view->translation[1] / UNIT;
    here.z -= view->translation[2] / UNIT;
    place = TurnBack(view->rotation, here);
    place = TurnPoint(otherView->rotation, place.x + step.x, place.y + step.y, place.z + step.z);
    place.x += otherView->translation[0] / UNIT;
    place.y += otherView->translation[1] / UNIT;
    place.z += otherView->translation[2] / UNIT;
    return place;
}

/* As the coprocessor does it: what is too near is at a fixed distance. */
static void ProjectPoint(const Matrix *matrix, Point3 p, double *x, double *y)
{
    double nearest = matrix->screenDistance / 2.0 + 1;
    double scale = matrix->screenDistance / (p.z > nearest ? p.z : nearest);

    *x = fmax(-1024, fmin(1023, matrix->offset[0] / 65536.0 + p.x * scale));
    *y = fmax(-1024, fmin(1023, matrix->offset[1] / 65536.0 + p.y * scale));
}

static void FindShift(Picture *picture, Point *point)
{
    Picture *other = picture == g_now ? g_last : g_now;
    const Matrix *matrix = &picture->matrices[point->matrix];
    Point3 here = ToView(matrix, point->vertex);
    Point3 there = Carry(picture, other, point, here);
    Point3 middle;
    double x, y, middleX, middleY;

    middle.x = (here.x + there.x) / 2;
    middle.y = (here.y + there.y) / 2;
    middle.z = (here.z + there.z) / 2;
    ProjectPoint(matrix, here, &x, &y);
    ProjectPoint(matrix, middle, &middleX, &middleY);
    point->shiftX = middleX - x;
    point->shiftY = middleY - y;
    if (point->across >= 0) {
        Point *across = &picture->points[point->across];

        if (!across->isReady) {
            FindShift(picture, across);
        }
        point->shiftX = across->shiftX;
    }
    point->isReady = 1;
}

static Point *FindPoint(const u32 *corner, Picture **picture)
{
    Point *point = GetPoint(*picture = g_now, corner);

    if (point == NULL) {
        point = GetPoint(*picture = g_last, corner);
    }
    /* Something else may have been written there since. */
    if (point != NULL && (point->x != (s16)*corner || point->y != (s16)(*corner >> 16))) {
        return NULL;
    }
    return point;
}

s32 InBetween_GetShift(const u32 *corner, float *x, float *y)
{
    Picture *picture;
    Point *point = FindPoint(corner, &picture);

    if (point == NULL) {
        return 0;
    }
    if (!point->isReady) {
        FindShift(picture, point);
    }
    *x = point->shiftX;
    *y = point->shiftY;
    return 1;
}

/* Faces */

#define POLYGON_SHADED 0x10
#define POLYGON_QUAD 0x08
#define POLYGON_TEXTURED 0x04
#define POLYGON_BLENDED 0x02

static u32 *NextPacket(const u32 *tag)
{
    return (*tag & ADDRESS_BITS) == ADDRESS_BITS ? NULL
                                                 : (u32 *)(RAM_START | (*tag & ADDRESS_BITS));
}

/* Finds the corners of a packet that has one solid face. Returns how many it has, or 0. */
static s32 GetCorners(u32 *tag, Picture *picture, Point **corners)
{
    s32 bits = tag[1] >> 24;
    s32 count = bits & POLYGON_QUAD ? 4 : 3;
    s32 step = 1 + ((bits & POLYGON_TEXTURED) != 0) + ((bits & POLYGON_SHADED) != 0);
    s32 i;

    if (*tag >> 24 < 4 || bits >> 5 != 1 || (bits & POLYGON_BLENDED)) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        corners[i] = GetPoint(picture, &tag[2 + i * step]);
        if (corners[i] == NULL) {
            return 0;
        }
    }
    return count;
}

static s32 HasKey(Picture *picture, u32 key, s32 add)
{
    u32 at = key;

    while (picture->keys[at %= MOST_FACES * 2] != 0) {
        if (picture->keys[at] == key) {
            return 1;
        }
        at++;
    }
    if (add) {
        picture->keys[at] = key;
    }
    return 0;
}

/* Which place of the ordering table is it? -1 if it is none */
static s32 GetSlot(const u32 *tag)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        u32 slot = tag - g_frameBuffers[i].orderTable;

        if (slot < ORDER_TABLE_LENGTH) {
            return slot;
        }
    }
    return -1;
}

static void ListFaces(u32 *tag)
{
    s32 slot = ORDER_TABLE_LENGTH;

    for (; tag != NULL && g_now->faceCount < MOST_FACES; tag = NextPacket(tag)) {
        Point *corners[4];
        s32 found = GetSlot(tag);
        s32 count;
        u32 key;
        s32 i;

        if (found >= 0) {
            slot = found;
        }
        count = GetCorners(tag, g_now, corners);
        if (count == 0) {
            continue;
        }
        key = (u32)g_now->things[g_now->matrices[corners[0]->matrix].thing].id;
        for (i = 0; i < count; i++) {
            key = Hash(key + (u16)corners[i]->vertex[0]);
            key = Hash(key + (u16)corners[i]->vertex[1]);
            key = Hash(key + (u16)corners[i]->vertex[2]);
        }
        key |= 1;
        g_now->faces[g_now->faceCount].tag = tag;
        g_now->faces[g_now->faceCount].slot = slot;
        g_now->faces[g_now->faceCount++].key = key;
        HasKey(g_now, key, 1);
    }
}

#define SLOT_DEPTH 32.0 /* what is one slot of the ordering table apart */

/* Is a face of the last picture outside of this one? The game leaves those out, but halfway their edge
 * can still be seen. Moves the face to the slot that it would have now. */
static s32 HasLeft(Face *face)
{
    Point *corners[4];
    s32 count = GetCorners(face->tag, g_last, corners);
    s32 outside = 15;
    s32 isNear = 0;
    double farther = 0;
    s32 i;

    for (i = 0; i < count; i++) {
        const Matrix *matrix = &g_last->matrices[corners[i]->matrix];
        Point3 here = ToView(matrix, corners[i]->vertex);
        Point3 there = Carry(g_last, g_now, corners[i], here);
        double x, y;

        /* Halfway it goes through the camera: no place on the screen is right. */
        if ((here.z + there.z) / 2 <= matrix->screenDistance / 2.0 + 1) {
            return 0;
        }
        farther += (there.z - here.z) / count;
        isNear |= there.z <= matrix->screenDistance / 2.0;
        ProjectPoint(matrix, there, &x, &y);
        outside &= (x <= 1) | (x >= 319) << 1 | (y <= 1) << 2 | (y >= 239) << 3;
    }
    face->slot += (s32)floor(farther / SLOT_DEPTH + 0.5);
    return count != 0 && (outside != 0 || isNear);
}

/* Did the camera jump? */
static s32 IsCut(void)
{
    const CameraView *from = &g_last->views[0];
    const CameraView *to = &g_now->views[0];
    double cosine = 0;
    double distance = 0;
    Point3 eyes[2];
    s32 i;

    if (g_last->viewCount == 0 || g_now->viewCount == 0) {
        return 1;
    }
    for (i = 0; i < 2; i++) {
        const CameraView *view = i == 0 ? from : to;
        Point3 back = {view->translation[0] / UNIT, view->translation[1] / UNIT,
                       view->translation[2] / UNIT};

        eyes[i] = TurnBack(view->rotation, back);
    }
    distance = (eyes[0].x - eyes[1].x) * (eyes[0].x - eyes[1].x) +
               (eyes[0].y - eyes[1].y) * (eyes[0].y - eyes[1].y) +
               (eyes[0].z - eyes[1].z) * (eyes[0].z - eyes[1].z);
    for (i = 6; i < 9; i++) {
        cosine += from->rotation[i] * (double)to->rotation[i] / (4096.0 * 4096.0);
    }
    return cosine < MOST_TURN || distance > MOST_CAMERA_STEP * MOST_CAMERA_STEP;
}

s32 InBetween_Prepare(u32 *list)
{
    s32 i;
    s32 at;

    g_leavingCount = g_nextLeaving = 0;
    g_now->time = Port_GetTime();
    if (g_now->pointCount == 0) {
        return 0;
    }
    ListFaces(list);
    if (!g_lastIsGood || g_now->time - g_last->time > LONGEST_TURN || IsCut()) {
        return 0;
    }
    for (i = 0; i < g_last->faceCount; i++) {
        if (!HasKey(g_now, g_last->faces[i].key, 0) && HasLeft(&g_last->faces[i])) {
            /* From the back to the front */
            for (at = g_leavingCount++;
                 at > 0 && g_last->faces[g_leaving[at - 1]].slot < g_last->faces[i].slot; at--) {
                g_leaving[at] = g_leaving[at - 1];
            }
            g_leaving[at] = i;
        }
    }
    return 1;
}

u32 *InBetween_GetLeaving(const u32 *tag)
{
    s32 slot = GetSlot(tag);
    const Face *face;

    if (slot < 0 || g_nextLeaving == g_leavingCount) {
        return NULL;
    }
    face = &g_last->faces[g_leaving[g_nextLeaving]];
    if (face->slot < slot) {
        return NULL;
    }
    g_nextLeaving++;
    return face->tag;
}

void InBetween_Finish(void)
{
    Picture *picture = g_last;

    g_lastIsGood = g_now->pointCount != 0;
    if (g_lastIsGood) {
        g_last = g_now;
        g_now = picture;
    }
    Clear(g_now);
}
