#ifndef MESSAGE_BOX_H
#define MESSAGE_BOX_H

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
    s8 choice; /* the answer the pad is on */
    s8 lineCount;
    s16 lineHeight;
    s16 unk0E;
    u32 openTime;
    s8 *answer; /* where the chosen answer goes when the box closes */
    char *source;
    char *lines[5];
    char text[0xCD];
    PingPong pulse;
} MessageBox;

/* Width and height of a line of text, as measured by MeasureText. */
typedef struct {
    s16 width;
    s16 height;
} TextSize;

extern MessageBox g_messageBox;
extern s32 D_800DE94C;
extern void *g_strategySounds;

void MeasureText(char *text, TextSize *size, u8 *font);
void OpenMessageBox(char *text);

#endif
