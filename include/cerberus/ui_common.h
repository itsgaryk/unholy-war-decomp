#ifndef UI_COMMON_H
#define UI_COMMON_H

#include "types.h"
#include "image_sheets.h"

/* Guess: a lookup table from an id to a string or resource. */
typedef struct {
    s32 value;
    s16 key;
    u8 unk06[6];
} KeyValue;

extern KeyValue g_textTable[];

/* A run of characters whose two-byte codes follow each other. */
typedef struct {
    u16 code;
    u16 first;
} CharRange;

extern CharRange g_fontCodeRanges[];
extern u16 g_punctuationCodes[]; /* codes of the punctuation, one by one */
extern SheetRef g_exitButton; /* more pictures of buttons */
extern SheetRef g_selectButton;
extern SheetRef D_8011BF78;
extern char g_exitText[]; /* "Exit" */
extern char g_selectText[]; /* "Select" */
extern char g_acceptText[]; /* "Accept" */
extern s32 g_drawColor;
extern s32 g_loadedFile;
extern s32 g_backgroundPicture;

/* One pixel to the left and one down. */
#define SHADOW_POSITION(xy) ((((xy) - 1) & 0xFFFF) | ((((xy) >> 16) + 1) << 16))

s32 DrawShadowedText(s32 xy, s32 text, s32 style, s32 sheet);
void DrawShadowedImage(s32 xy, s32 size, s32 picture, s32 mode);
void AsciiToFontCodes(u8 *in, u16 *out, s32 length);
void StartFileLoad(s32 a, s32 value);
void ForgetLoadedFile(void);
void FadeOutPicture(s32 a, s32 b);
void FadeOutScreen(s32 colour);
s32 FindText(s32 key);
void DrawExitPrompt(s32 x);
s32 DrawSelectPrompt(s32 x);
s32 DrawAcceptPrompt(s32 x);
void DrawContinuePrompt(s32 x);

#endif
