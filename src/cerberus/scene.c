#include "common.h"
#include "scene.h"
#include "u_8001D088.h"
#include "u_80034748.h"
#include "u_80038610.h"
#include "lighting.h"
#include "object_update.h"
#include "fighters.h"
#include "u_8005CCB0.h"
#include "draw_2d.h"

World *g_world;

void ResetWorld(void)
{
    FillData((u8 *)&g_worldData, 0, sizeof(World));
    g_world = &g_worldData;
    SET_IDENTITY(&g_worldData.rotation);
}

/* Frees a list of objects. Macros, not functions: all lists share the same two registers. */
#define FREE_OBJECTS(list, object, next)                                      \
    object = list;                                                            \
    if (object != NULL) {                                                     \
        do {                                                                  \
            next = object->next;                                              \
            FreeObject(object);                                            \
        } while ((object = next) != NULL);                                    \
        list = NULL;                                                          \
    }

/* The same, taking each one off the list first. */
#define UNLINK_AND_FREE_OBJECTS(list, object, next)                           \
    object = list;                                                            \
    if (object != NULL) {                                                     \
        do {                                                                  \
            next = object->next;                                              \
            MoveObjectToList(object, &list, NULL);                               \
            FreeObject(object);                                            \
        } while ((object = next) != NULL);                                    \
        list = NULL;                                                          \
    }

/* Frees every object that nothing else keeps. */
void FreeSceneObjects(void)
{
    Object *object;
    Object *next;

    for (object = g_objectList; object != NULL; object = next) {
        next = object->next;
        if (!(object->flags & 0x10)) {
            func_80045930(object);
            UnlinkObject(object);
            FreeObject(object);
        }
    }
    UNLINK_AND_FREE_OBJECTS(g_shadowedObjects, object, next)
    UNLINK_AND_FREE_OBJECTS(g_unshadowedObjects, object, next)
    object = g_world->objects;
    if (object != NULL) {
        do {
            next = object->next;
            if (!(object->flags & 0x10)) {
                FreeObject(object);
            }
        } while ((object = next) != NULL);
        g_world->objects = NULL;
    }
    FREE_OBJECTS(g_unshadowedObjectsTail, object, next)
    FREE_OBJECTS(g_shadowedObjectsTail, object, next)
}

/* Ends the scene. */
void EndScene(void)
{
    FreeSceneObjects();
    if (g_world != NULL && g_world->sceneStarted & 1) {
        func_8005A640();
        g_world->sceneStarted &= ~1;
    }
    if (!(g_flags2 & 0x4000000)) {
        StopMusic();
        CloseMusic(&g_sceneMusic);
    }
    StopBankSfx(g_levelSounds);
    g_levelSounds = NULL;
    FreeSceneData();
    g_drawMenuCallback = NULL;
    g_drawPromptsCallback = NULL;
}

/* Starts the scene the first time, and then the fight or the map. */
void StartScene(void)
{
    SoundEmitter *emitter;
    Prop *prop;
    s32 i;

    if (!(g_world->sceneStarted & 1)) {
        g_time = 0;
        FillData(g_counters, 0, 0x19);
        g_sceneHasStarted = 0;
        ResetSceneLighting();
        g_world->sceneStarted |= 1;
        for (i = 0; i < 7; i++) {
            for (emitter = g_world->places[i]; emitter != NULL; emitter = (SoundEmitter *)((ObjectNode *)emitter)->unk00) {
                if ((emitter->unk52 & 0x80) && (u8)emitter->unk53 < 12) {
                    TriggerEmitter(emitter, -1);
                }
            }
        }
        for (prop = g_world->props; prop != NULL; prop = prop->next) {
            StartModelAnimation(prop->model, 0);
        }
        DrawAttachments((ObjectNode *)g_world, NULL, 0x84);
        g_cameras[0].range = 0x7FFFF000;
        SetCameraScreenDistance(&g_cameras[0], GetDefaultScreenDistance(&g_cameras[0]));
    } else {
        ResetSceneLighting();
    }
    if (!(g_flags & 0xC00)) {
        if (g_flags & 2) {
            SetUpMap();
        } else {
            if (!(g_flags & 0x40000)) {
                g_flags = (g_flags & ~0x1000) | 0x2000;
                g_unkBA = -1;
            }
            FinishFighterLoads();
        }
        g_sceneHasStarted = 1;
        g_flags &= ~0x100080;
        StartMusic(&g_sceneMusic);
    }
}
