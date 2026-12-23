#ifndef U_8001D494_H
#define U_8001D494_H

#include "u_8002B57C.h"
#include "world.h"

extern Object *D_800DE70C;

void func_8001DBAC(void);
void func_8001D494(Object *object, ObjectNode *node, MeshPart *part, s32 track);
s32 func_8001E40C(ObjectNode *parent, Object *object);
void func_8001E6B8(Object *object);
void func_8001F108(Object *object);
void func_8001F84C(Object *object);
void func_8001FA94(void);
void func_8001FC9C(ObjectNode *node);
void func_8002009C(ObjectNode *parent);
void func_80020318(Object *object);
void ReadControllers(s32 a);
void AdvanceAnimation(Object *object);
void func_80020600(ObjectNode *node, s32 track);
void func_80020A70(Object *object);
void func_8002100C(Object *object);
void func_800211B0(ObjectNode *node, ObjectNode *parent);

/* Functions of other areas that no header declares yet. */
void func_8002E79C(s32 time, KeyTrack *track, s16 *value);
void func_8002FBD4(ObjectChannel *channel, Object *target, s32 a);
void func_8002ECE0(s32 time, KeyTrack *track, Mesh *mesh, MeshPart *part);
s32 func_8002E680(s32 time, KeyTrack *track);
void func_8002E170(s32 time, KeyTrack *track, Quaternion *turn);
void func_8002D78C(s32 time, KeyTrack *track, Vec3 *value);

#endif
