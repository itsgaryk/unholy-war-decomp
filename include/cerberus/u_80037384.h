#ifndef U_80037384_H
#define U_80037384_H

#include "types.h"
#include "u_80040028.h"

/* Guess: a lookup table from an id to a string or resource. */
typedef struct {
    s32 value;
    s16 key;
    u8 unk06[6];
} KeyValue;

extern KeyValue D_800C5E14[];

/* A run of characters whose two-byte codes follow each other. */
typedef struct {
    u16 code;
    u16 first;
} CharRange;

extern CharRange D_800C5DC4[];
extern u16 D_800C5DD0[]; /* codes of the punctuation, one by one */
extern SheetRef D_8011BF60; /* more pictures of buttons */
extern SheetRef D_8011BF70;
extern SheetRef D_8011BF78;
extern char D_800DDCA8[]; /* "Exit" */
extern char D_800DDCB0[]; /* "Select" */
extern char D_800DDCB8[]; /* "Accept" */
extern s32 D_800DE994;
extern s32 D_800DE998;
extern s32 D_800DE9A8;

/* One pixel to the left and one down. */
#define SHADOW_POSITION(xy) ((((xy) - 1) & 0xFFFF) | ((((xy) >> 16) + 1) << 16))

s32 func_80037384(s32 xy, s32 text, s32 style, s32 sheet);
void func_800374C0(s32 xy, s32 size, s32 picture, s32 mode);
void func_800383C4(u8 *in, u16 *out, s32 length);
void func_80037600(s32 a, s32 value);
void func_80037624(void);
void func_80037644(s32 a, s32 b);
void func_80037710(s32 colour);
s32 func_80038504(s32 key);
void func_80037848(s32 x);
s32 func_80037AD8(s32 x);
void func_80037EBC(s32 x);
void func_8003814C(s32 x);

#endif
