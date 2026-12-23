#ifndef U_800451F4_H
#define U_800451F4_H

#include "object.h"
#include "u_8009D0BC.h"

/* Guess: handlers that other code calls through these. */
extern void (*D_8011D660)();
extern void (*D_8011DCBC)();
extern void (*D_801246F0)();
extern void (*D_8011B780)();
extern void (*D_8011B798)();
extern void (*D_8011D664)();
extern void (*D_8011DCC0)();
extern void (*D_80124700)();

/* Defined in u_80040340. */
void func_80040C5C();
void func_80042B1C();

void func_80045B54();
void func_80046B54();
void func_80046CF0();
void func_80046F0C();
void func_800473A4();
void func_80046A1C(void);
Object *func_80046A7C(Object *object);
void func_80046AF8(Object *object);
Object *func_80048040(Object *source, Summon *summon);
void func_80048250(void);

s16 func_80046A54(Object *object);
s32 func_80046A70(void);
s32 func_80046ABC(Summon *summon);
s32 func_80046AE4(Object *object);
void func_80047E24(Object *object, Object *source);
void func_8004822C(Summon *summon);
void func_80048330(Object *object);
/* func_8009D514 is in u_8009D0BC.h. */

#endif
