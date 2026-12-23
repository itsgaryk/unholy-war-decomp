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

World *D_800DE988;

void func_8003427C(void)
{
    func_80098F48((u8 *)&D_800DFEAC, 0, sizeof(World));
    D_800DE988 = &D_800DFEAC;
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
    object = D_800DE988->objects;
    if (object != NULL) {
        do {
            next = object->next;
            if (!(object->flags & 0x10)) {
                func_80051C98(object);
            }
        } while ((object = next) != NULL);
        D_800DE988->objects = NULL;
    }
    FREE_OBJECTS(D_800DE9C8, object, next)
    FREE_OBJECTS(D_800DE9CC, object, next)
}

/* Ends the scene. */
void func_80034480(void)
{
    func_800342E8();
    if (D_800DE988 != NULL && D_800DE988->unk52 & 1) {
        func_8005A640();
        D_800DE988->unk52 &= ~1;
    }
    if (!(g_flags2 & 0x4000000)) {
        func_8009A884();
        func_8009A92C(&D_8011B7A4);
    }
    func_8009D514(D_800DE918);
    D_800DE918 = NULL;
    func_80038610();
    D_80124834 = NULL;
    D_80124830 = NULL;
}

/* Starts the scene the first time, and then the fight or the map. */
void func_80034544(void)
{
    SoundEmitter *emitter;
    Object *object;
    Prop *prop;
    s32 i;

    if (!(D_800DE988->unk52 & 1)) {
        g_time = 0;
        func_80098F48(D_80123DD8, 0, 0x19);
        D_80123E3B = 0;
        func_80038E54();
        D_800DE988->unk52 |= 1;
        for (i = 0; i < 7; i++) {
            for (emitter = D_800DE988->unk68[i]; emitter != NULL; emitter = (SoundEmitter *)((ObjectNode *)emitter)->unk00) {
                if ((emitter->unk52 & 0x80) && (u8)emitter->unk53 < 12) {
                    func_8005A74C(emitter, -1);
                }
            }
        }
        for (prop = D_800DE988->props; prop != NULL; prop = prop->next) {
            func_800350C4(prop->unk60, 0);
        }
        func_8002130C(D_800DE988, 0, 0x84);
        D_80124764[0].range = 0x7FFFF000;
        func_8005F01C((Widget *)&D_80124764[0], func_8005F124((Widget *)&D_80124764[0]));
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
        func_8009A5B8(&D_8011B7A4);
    }
}
