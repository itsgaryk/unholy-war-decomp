#ifndef U_8007EC44_H
#define U_8007EC44_H

#include "types.h"
#include "object.h"
#include "frontend_imports.h"
#include "u_8005E2E4.h"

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

extern s32 D_800DE634;
extern s32 D_800DE63C;
extern s32 D_800DE640;
extern s32 D_800DE648;
extern s32 D_800DE67C;
extern s32 D_800DE680;
extern s32 D_800DE688;
extern Move D_800C9850[][15];
extern s32 D_800DE66C;
extern s32 D_800DE670;
extern s32 D_800DE674;
extern s32 D_800DE678;
extern Move *D_800DE690;
extern Object *D_800DE7D8[2];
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
extern PingPong D_800DE7EC;
extern s32 D_800DE694;
extern s32 D_800DE654;
extern s32 D_800DE8C8;
extern s32 D_800DE8FC;
extern s32 D_800DE910;
extern s32 D_800DE974;

/* Guess: the view the menus are drawn with. */
typedef struct {
    u8 unk00[0x52];
    u8 unk52;
    u8 unk53[0x4D];
    s16 unkA0;
    s16 unkA2;
    s16 unkA4;
    u8 unkA6[2];
    u8 unkA8;
    u8 unkA9;
    u8 unkAA;
    u8 unkAB[5];
    u8 unkB0;
    u8 unkB1;
    u8 unkB2;
} View;

extern View *D_800DE988;
extern Widget D_80124764;
extern Vec3 D_80124780;
extern s32 D_80124818;
extern s32 D_8011DFC0;
extern s32 D_8011DFC4;
extern void (*D_80124830)();
extern void (*D_80124834)();

void func_8003427C(void);
void func_80038E54(void);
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
s32 func_800819D0(s32 result, s32 event, s32 step, Widget *w);

#endif
