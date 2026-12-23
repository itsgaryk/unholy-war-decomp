#ifndef U_8003427C_H
#define U_8003427C_H

#include "u_8005A098.h"
#include "u_8005E2E4.h"
#include "music_and_relocate.h"
#include "world.h"

extern World D_800DFEAC;
extern Object *D_800DE8F0; /* the objects in the scene, */
extern Object *D_800DE928; /* and other lists of them */
extern Object *D_800DE930;
extern Object *D_800DE9C8;
extern Object *D_800DE9CC;
extern u8 D_80123E3B; /* the scene has been started */
extern MusicHandle D_8011B7A4;
extern void (*g_drawPromptsCallback)();
extern void (*g_drawMenuCallback)();

void func_8003427C(void);
void func_800342E8(void);
void func_80034480(void);
void func_80034544(void);

/* Functions of other areas that no header declares yet. */
void func_8002130C(ObjectNode *parent, Object *object, s32 flags);
void func_8003B394(void);
void func_80045930();
void func_8005861C(void);

#endif
