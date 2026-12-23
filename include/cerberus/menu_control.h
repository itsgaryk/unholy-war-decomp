#ifndef MENU_CONTROL_H
#define MENU_CONTROL_H

#include "types.h"
#include "settings.h"
#include "music_and_relocate.h"

/* What is chosen in the menus while a game is set up. */
typedef struct {
    s8 mainMenu;
    s8 mainLine; /* 0 or 1: which of the two kinds of game (g_menuScreen - 1) */
    s8 unk02;
    s8 subMenu;
    u8 unk04[2]; /* the characters? 0xFF for none */
} MenuChoices;

extern MenuChoices g_menuChoices[];
extern s32 g_hurryState;
extern s32 g_nextMenuScreen;
extern s32 g_activeLine;
extern s32 g_nextAnim;

s32 GetFileOffset(s32 index);

extern s8 g_menuSoundsLoaded;
extern s8 g_menuSequences[4];
extern s8 g_menuItemCount;
extern MusicHandle g_titleMusic;
extern MusicHandle g_menuMusic;
extern s32 g_menuState;
extern s8 *g_menuChoice; /* the choice of the menu in use, in g_menuChoices */

extern s8 g_cheatProgress;
extern s32 g_cheatButtons[12]; /* a secret sequence of buttons */
extern Settings g_settingsBeforeOptions; /* as they were before the options */

void OpenMenuMusic(s32 a);
void CloseMenuMusic(void);
void UpdateMenus(void);
void MoveMapCursor(s8 *choice, s32 count);
s32 RunMenuFrame(void);
void ResetMenus(void);
u32 PickRandomMap(u32 previous);
void StartValueChange(s32 value);

#endif
