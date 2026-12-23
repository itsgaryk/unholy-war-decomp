#ifndef OBJECT_DRAW_H
#define OBJECT_DRAW_H

#include "u_8002B57C.h"
#include "world.h"

extern Object *g_drawnObject;

void DrawProps(void);
void DrawPart(Object *object, ObjectNode *node, MeshPart *part, s32 track);
s32 PlaceAttachedObject(ObjectNode *parent, Object *object);
void DrawChildParts(Object *object);
void PrepareObjectDraw(Object *object);
void DrawObject(Object *object);
void UpdateObjects(void);
void DrawPartFaces(ObjectNode *node);
void DrawChildNodes(ObjectNode *parent);
void DrawShadowedObject(Object *object);
void ReadControllers(s32 a);
void AdvanceAnimation(Object *object);
void DrawShapedPartFaces(ObjectNode *node, s32 track);
void DrawObjectChildParts(Object *object);
void DrawObjectIfInView(Object *object);
void ResetScenePart(ObjectNode *node, ObjectNode *parent);

/* Functions of other areas that no header declares yet. */
void func_8002E79C(s32 time, KeyTrack *track, s16 *value);
void func_8002FBD4(ObjectChannel *channel, Object *target, s32 a);
void func_8002ECE0(s32 time, KeyTrack *track, Mesh *mesh, MeshPart *part);
s32 func_8002E680(s32 time, KeyTrack *track);
void func_8002E170(s32 time, KeyTrack *track, Quaternion *turn);
void func_8002D78C(s32 time, KeyTrack *track, Vec3 *value);

#endif
