#ifndef U_8007EC44_H
#define U_8007EC44_H

#include "types.h"
#include "u_8009B4E0.h"
#include "object.h"
#include "world.h"
#include "frontend_imports.h"
#include "u_8001D088.h"
#include "u_8005E2E4.h"
#include "strategy.h"
#include "u_8005CCB0.h"
#include "u_8009CAB8.h"

/* Guess: one move of a character shown on the select screen. */
typedef struct {
    s32 from;
    s32 to;
    s32 anim;
    s32 startX;
    s32 x;
    s32 startZ;
    s32 z;
    s32 loop;
} Move;

extern Object *D_800DE7D8[2];
extern s32 D_800DE634;
extern s32 D_800DE63C;
extern s32 D_800DE640;
extern s32 D_800DE648;
extern s32 D_800DE658; /* the level of strategy mode */
extern s32 D_800DE65C; /* the question whether to play that level is shown */
extern s32 D_800DE664;
extern s32 D_800DE668; /* who plays: 0 to 8 */
extern s32 D_800DE67C;
extern s32 D_800DE680;
extern s32 D_800DE688;
extern Move D_800C9850[][15];
extern s32 D_800DE66C;
extern s32 D_800DE670;
extern s32 D_800DE674;
extern s32 D_800DE678;
extern Move *D_800DE690;
extern Object *D_800DE7E8;
extern s32 D_800DE9A0;
/* Guess: one picture of a menu sprite sheet. */
typedef struct {
    s32 image;
    s32 unk04;
} SheetEntry;

extern SheetEntry *D_8011CDD8[];
extern SheetEntry D_8011B454[];
extern SheetEntry D_8011C050[];
extern SheetEntry D_8011CDF0[];
extern SheetEntry D_8011DFD4[];
extern Model *D_800E0944[2][10];
extern PingPong D_800DE7EC;
extern s32 D_800DE694;
extern char D_800DE698[]; /* "All" */
extern char D_800DE69C[]; /* "%d: %s" */
extern s8 D_800DE6A3;
extern s8 D_800DE6A4;
extern s8 D_800DE6A5;
extern s8 D_800DE8B8;
extern s8 D_800DE8C0;
extern s8 D_800DE99C;
extern s8 D_800DE9B8;
extern s32 D_800DE654;
extern s32 D_800DE8C8;
extern s32 D_800DE8FC;
extern s32 D_800DE910;
extern s32 D_800DE974;

extern s32 D_80124818;
extern void (*D_80124830)();
extern void (*D_80124834)();

void func_8003427C(void);
void func_80038E54(void);
void func_80038EB0(s32 a, s32 b);
s32 func_80038CA0(CVECTOR *color);
s32 func_800394C8(Vec3 *position, s32 radius, s32 brightness, s32 ambient, CVECTOR *color);
void func_8009ED08(RotMatrix *rotation, s16 a, s16 b);
void func_8007FEC4(void);
void func_80081B7C(void);
void func_80081688(void);
s32 func_8007F500(s32 t, s32 from, s32 to);
void func_8007EC44(s32 id);
void func_8007ECE4(void);
void func_8007F3E4(s32 to, s32 from);
void func_8007F0B4(s32 menu);
void func_8007F1E0(void);
void func_8007F7B0(void);
void func_8007F8A8(void);
void func_8007F868(void);
void func_8007FD24(s32 menu);
void func_8008199C(void);
s32 func_800819D0(s32 frame, s32 kind, s32 speed, BankImage *image);

#endif
