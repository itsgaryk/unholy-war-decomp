#ifndef CHARACTER_SELECT_H
#define CHARACTER_SELECT_H

#include "types.h"
#include "image_sheets.h"

extern s32 D_800C9144[];
extern s32 D_800C9150[];
extern s32 D_800C9160;
extern s32 D_800C9164;
extern s32 g_sideNames[];
extern s8 g_lastChoiceSide;
extern s8 g_lastChoiceEntry;

void RememberLastChoice(s32 index);
void GetRememberedChoice(s32 *a, s32 *b);
s32 GetCurrentChoice(s32 index);
void PickRandomFighters(void);
s32 GetSideName(s32 index);
void GetOpponentNames(s32 index, s32 *out);
/* Guess: a picture in a sprite bank. */
typedef struct {
    u32 flags;
    u8 unk04[4];
    u8 left;
    u8 top;
    u8 right;
    u8 bottom;
    u8 unk0C[6];
    u16 width;
    u8 unk14[2];
    u16 height;
} Picture;

extern SheetRef g_headingSheets[];
extern char g_retreatText[]; /* "Retreat" */
extern char g_zeroPercentText[]; /* "000%" */
extern char g_percentFormat[]; /* "%03d%" */
extern char g_modestText[]; /* "MODEST" */
extern char g_grandText[]; /* "GRAND" */
extern char D_800DDDA4[];
extern char D_800DDDAC[];

/* What the winner has left. */
extern s8 g_survivorCharacters[16];  /* the characters */
extern s16 g_survivorCosts[16]; /* and what they cost */

s32 GetSheetImage(SheetRef *sheet, s32 index, Picture **picture);
void DrawScreenHeading(s32 kind, s32 step, s32 offset);
s8 IsReadDone(void);
void StartPictureChoice(s32 index, s32 next);
s32 ChooseComputerFighter(s32 side, s32 current, s32 other, s32 step); /* Name guessed. */
void DrawCharacterList(s32 side);
s16 GetScenarioId(void);
s32 ShowMatchResults(s32 side);
void DrawConvergingImage(s32 step, s32 x, s32 y, s32 sprite);
/* As the list: every character that the player already has in it. */
#define SELECT_ALL ((s8 *)3)

void SetSelectableCharacters(s32 player, s8 *list, s32 *values);

#endif
