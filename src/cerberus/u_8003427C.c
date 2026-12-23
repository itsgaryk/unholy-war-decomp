#include "common.h"
#include "u_8003427C.h"
#include "u_8001D088.h"
#include "u_80034748.h"
#include "u_80038610.h"
#include "u_80038CA0.h"
#include "u_8004D55C.h"
#include "u_8005242C.h"
#include "u_8005CCB0.h"
#include "u_80098270.h"

World *g_world;

void func_8003427C(void)
{
    FillData((u8 *)&D_800DFEAC, 0, sizeof(World));
    g_world = &D_800DFEAC;
    SET_IDENTITY(&D_800DFEAC.rotation);
}

/* Frees a list of objects. Macros, not functions: all lists share the same two registers. */
#define FREE_OBJECTS(list, object, next)                                      \
    object = list;                                                            \
    if (object != NULL) {                                                     \
        do {                                                                  \
            next = object->next;                                              \
            func_80051C98(object);                                            \
        } while ((object = next) != NULL);                                    \
        list = NULL;                                                          \
    }

/* The same, taking each one off the list first. */
#define UNLINK_AND_FREE_OBJECTS(list, object, next)                           \
    object = list;                                                            \
    if (object != NULL) {                                                     \
        do {                                                                  \
            next = object->next;                                              \
            func_80052454(object, &list, NULL);                               \
            func_80051C98(object);                                            \
        } while ((object = next) != NULL);                                    \
        list = NULL;                                                          \
    }

/* Frees every object that nothing else keeps. */
void func_800342E8(void)
{
    Object *object;
    Object *next;

    for (object = D_800DE8F0; object != NULL; object = next) {
        next = object->next;
        if (!(object->flags & 0x10)) {
            func_80045930(object);
            func_8005242C(object);
            func_80051C98(object);
        }
    }
    UNLINK_AND_FREE_OBJECTS(D_800DE930, object, next)
    UNLINK_AND_FREE_OBJECTS(D_800DE928, object, next)
    object = g_world->objects;
    if (object != NULL) {
        do {
            next = object->next;
            if (!(object->flags & 0x10)) {
                func_80051C98(object);
            }
        } while ((object = next) != NULL);
        g_world->objects = NULL;
    }
    FREE_OBJECTS(D_800DE9C8, object, next)
    FREE_OBJECTS(D_800DE9CC, object, next)
}

/* Ends the scene. */
void func_80034480(void)
{
    func_800342E8();
    if (g_world != NULL && g_world->unk52 & 1) {
        func_8005A640();
        g_world->unk52 &= ~1;
    }
    if (!(g_flags2 & 0x4000000)) {
        StopMusic();
        CloseMusic(&D_8011B7A4);
    }
    StopBankSfx(g_levelSounds);
    g_levelSounds = NULL;
    func_80038610();
    g_drawMenuCallback = NULL;
    g_drawPromptsCallback = NULL;
}

/* Starts the scene the first time, and then the fight or the map. */
void func_80034544(void)
{
    SoundEmitter *emitter;
    Prop *prop;
    s32 i;

    if (!(g_world->unk52 & 1)) {
        g_time = 0;
        FillData(D_80123DD8, 0, 0x19);
        D_80123E3B = 0;
        func_80038E54();
        g_world->unk52 |= 1;
        for (i = 0; i < 7; i++) {
            for (emitter = g_world->unk68[i]; emitter != NULL; emitter = (SoundEmitter *)((ObjectNode *)emitter)->unk00) {
                if ((emitter->unk52 & 0x80) && (u8)emitter->unk53 < 12) {
                    func_8005A74C(emitter, -1);
                }
            }
        }
        for (prop = g_world->props; prop != NULL; prop = prop->next) {
            func_800350C4(prop->unk60, 0);
        }
        func_8002130C((ObjectNode *)g_world, NULL, 0x84);
        g_cameras[0].range = 0x7FFFF000;
        SetCameraScreenDistance(&g_cameras[0], GetDefaultScreenDistance(&g_cameras[0]));
    } else {
        func_80038E54();
    }
    if (!(g_flags & 0xC00)) {
        if (g_flags & 2) {
            func_8003B394();
        } else {
            if (!(g_flags & 0x40000)) {
                g_flags = (g_flags & ~0x1000) | 0x2000;
                g_unkBA = -1;
            }
            func_8005861C();
        }
        D_80123E3B = 1;
        g_flags &= ~0x100080;
        StartMusic(&D_8011B7A4);
    }
}
