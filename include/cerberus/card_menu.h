#ifndef CARD_MENU_H
#define CARD_MENU_H

#include "sdk.h"
#include "settings.h"
#include "strategy.h"
#include "types.h"
#include "u_80040028.h"
#include "u_8005E2E4.h"
#include "u_80079138.h"
#include "u_8009B4E0.h"

#define SAVE_SLOTS 4
#define SAVE_SIZE 0x2000 /* one block of the memory card */

typedef struct {
    u8 bytes[0x20];
} IconPalette;

typedef struct {
    u8 bytes[0x80];
} IconPixels;

/* What the console's own memory card screen shows of a file. */
typedef struct {
    u8 magic[2];
    u8 iconType; /* 0x11 for one picture */
    u8 blocks;
    u16 title[32];
    u8 unused[28];
    IconPalette palette;
    IconPixels icon;
} SaveHeader;

typedef struct {
    SaveHeader header;
    Settings settings;
    SavedMatch matches[SAVE_SLOTS];
} SaveBlock;

/* The load and save screens of the memory card. */
typedef struct {
    u16 flags;
    s8 player; /* whose controller works the menus */
    s8 status; /* the card's answer: an index in D_800CA0A0, -1 while reading, -2 while unknown */
    s8 choice; /* a slot, or the answer to the question whether to format the card */
    s8 timer;  /* frames until the screen closes, or the answer whether to overwrite a game */
    s8 event;  /* the command that has ended, with its result */
    s8 result;
    s8 unk08;
    s8 unk09;
    PingPong glow;
    SaveLabel labels[SAVE_SLOTS];
    SaveBlock *buffer;
} CardMenu;

/* The menu's flags. */
#define CARD_OPEN 0x1        /* the screen stays */
#define CARD_ANSWERED 0x2    /* event and result are new */
#define CARD_LISTED 0x4      /* the labels are known */
#define CARD_SAVE 0x8        /* the match goes in the chosen slot */
#define CARD_BUSY 0x10       /* the file is being read or written */
#define CARD_FORMAT 0x20     /* the player wants the card formatted */
#define CARD_ASK_FORMAT 0x40
#define CARD_ASK_OVERWRITE 0x80
#define CARD_SAVING 0x100
#define CARD_CREATING 0x200  /* the file is new */
#define CARD_LOADED 0x400    /* done: the screen closes when the timer runs out */
#define CARD_SAVED 0x800     /* the same for the save screen */
#define CARD_FULL 0x1000

extern CardMenu D_800E0AF8;
extern char *D_800CA0A0[]; /* the message for each status */
extern IconPixels D_800CA000;
extern IconPalette D_800CA080;
extern char D_800DE6DC[]; /* "Yes" */
extern char D_800DE6E0[]; /* "No" */
extern char D_800DE6E4[]; /* "Load" */
extern char D_800DE6EC[]; /* "Save" */
extern char D_800DE6F4[]; /* "Accept" */
extern s32 D_800DE994;    /* the colour of the text, 0 for its own */
extern u8 *D_800DE998;
extern u8 *D_800DE9A8;
extern u8 D_800DE9BC;
extern SheetRef D_8011BF50[];

void func_80095D20(void);
void func_8009646C(void);

/* Unnamed library functions. */
void func_800C1D5C(void *buffer, s32 offset, s32 size);
void func_800C25A4(void (*callback)(u8, u8));
s32 func_800C26C8(s32 port, char *name, s32 blocks);
s32 func_800C2950(s32 port);

/* Functions of other areas. Their own headers give some of these other types. */
s32 func_80037384(s32 xy, char *text, s32 style, SheetRef *sheet);
void func_800374C0(s32 xy, s32 a, DrawnImage *image, s32 c);
void func_80037600(s32 a, u8 *value);
void func_80037710(s32 colour);
void func_80037848(s32 x);
void func_80037EBC(s32 x);
void func_800383C4(char *in, u16 *out, s32 length);
void func_8004045C(SheetRef *sheet, s32 index, DrawnImage **image);
void func_8005AFEC(s32 colour);
void func_8005B010(void);
void func_80079A88(SavedMatch *slots, s32 index);
void func_800957C4(s32 colour);
void func_800959F4(void);
void func_80095B5C(void);

#endif
