#ifndef CARD_MENU_H
#define CARD_MENU_H

#include "sdk.h"
#include "settings.h"
#include "strategy.h"
#include "types.h"
#include "image_sheets.h"
#include "u_8005E2E4.h"
#include "map_powers.h"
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
    s8 status; /* the card's answer: an index in g_cardStatusMessages, -1 while reading, -2 while unknown */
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

extern CardMenu g_cardMenu;
extern char *g_cardStatusMessages[]; /* the message for each status */
extern IconPixels g_saveIcon;
extern IconPalette g_saveIconPalette;
extern char g_yesText[]; /* "Yes" */
extern char g_noText[]; /* "No" */
extern char D_800DE6E4[]; /* "Load" */
extern char D_800DE6EC[]; /* "Save" */
extern char D_800DE6F4[]; /* "Accept" */
extern s32 g_drawColor;    /* the colour of the text, 0 for its own */
extern u8 *g_loadedFile;
extern u8 *g_backgroundPicture;

void UpdateLoadGameScreen(void);
void UpdateSaveGameScreen(void);

/* Sony's memory card library (libmcrd). */
void MemCardWriteData(void *buffer, s32 offset, s32 size);
void MemCardCallback(void (*callback)(u8, u8));
s32 MemCardCreateFile(s32 port, char *name, s32 blocks);
s32 MemCardFormat(s32 port);

/* Functions of other areas. Their own headers give some of these other types. */
s32 DrawShadowedText(s32 xy, char *text, s32 style, SheetRef *sheet);
void DrawShadowedImage(s32 xy, s32 a, DrawnImage *image, s32 c);
void StartFileLoad(s32 a, u8 *value);
void FadeOutScreen(s32 colour);
void DrawExitPrompt(s32 x);
s32 DrawAcceptPrompt(s32 x);
void AsciiToFontCodes(char *in, u16 *out, s32 length);
void GetSheetImage(SheetRef *sheet, s32 index, DrawnImage **image);
void StartScreenFade(s32 colour);
void UpdateFade(void);
void LoadMatch(SavedMatch *slots, s32 index);
void DrawSaveSlots(s32 colour);
void CloseCardScreen(void);
void PlayCardMenuSound(void);

#endif
