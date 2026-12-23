#ifndef U_800821EC_H
#define U_800821EC_H

#include "types.h"
#include "u_8005E2E4.h"

/* The message box: its frame, up to five lines and the text they point into. */
typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    s8 player;
    s8 kind; /* 2 adds the two answer lines */
    s8 unk0A;
    s8 lineCount;
    s16 lineHeight;
    s16 unk0E;
    s32 openTime;
    s32 unk14;
    char *source;
    char *lines[5];
    char text[0xCD];
    PingPong pulse;
} MessageBox;

/* Width and height of a line of text, as measured by func_800371D0. */
typedef struct {
    s16 width;
    s16 height;
} TextSize;

extern MessageBox D_800E09A8;
extern s32 D_800DE94C;
extern void *D_800DE9B0;
extern u8 D_8011BF48[];

void func_800371D0(char *text, TextSize *size, u8 *font);
void func_800821EC(char *text);

#endif
