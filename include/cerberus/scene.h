#ifndef SCENE_H
#define SCENE_H

#include "u_8005A098.h"
#include "u_8005E2E4.h"
#include "music_and_relocate.h"
#include "world.h"

extern World g_worldData;
extern Object *g_objectList; /* the objects in the scene, */
extern Object *g_unshadowedObjects; /* and other lists of them */
extern Object *g_shadowedObjects;
extern Object *g_unshadowedObjectsTail;
extern Object *g_shadowedObjectsTail;
extern u8 g_sceneReady; /* Name guessed. The scene has been started */
extern MusicHandle g_sceneMusic;
extern void (*g_drawPromptsCallback)();
extern void (*g_drawMenuCallback)();

void ResetWorld(void);
void FreeSceneObjects(void);
void EndScene(void);
void StartScene(void);

/* Functions of other areas that no header declares yet. */
void DrawAttachments(ObjectNode *parent, Object *object, s32 flags);
void SetUpMap(void);
void func_80045930();
void func_8005861C(void);

#endif
