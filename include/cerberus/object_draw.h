#ifndef OBJECT_DRAW_H
#define OBJECT_DRAW_H

#include "computer_fighter.h"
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
void GetTrackValue(s32 time, KeyTrack *track, s16 *value);
void AimChannelAt(ObjectChannel *channel, Object *target, s32 a);
void MorphPart(s32 time, KeyTrack *track, Mesh *mesh, MeshPart *part);
s32 IsKeyedOn(s32 time, KeyTrack *track);
void GetTrackTurn(s32 time, KeyTrack *track, Quaternion *turn);
void GetTrackPosition(s32 time, KeyTrack *track, Vec3 *value);

#endif
