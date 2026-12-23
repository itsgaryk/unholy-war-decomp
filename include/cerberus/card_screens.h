#ifndef CARD_SCREENS_H
#define CARD_SCREENS_H

#include "settings.h"
#include "types.h"


/* An entry of the memory card's directory. */
typedef struct {
    char name[20];
    s32 attributes;
    s32 size;
    void *next;
    s32 head;
    char system[4];
} CardFile;

typedef struct {
    u8 header[0x100];
    Settings settings;
    u8 unused[0x70];
} SaveFile;

extern char *g_saveFileName;  /* name of the save file */
extern char g_allFilesPattern[]; /* "*" */

/* Unnamed library functions. */
void func_800C1470(s32 arg0);
void func_800C14BC(void);

s32 func_800C1554(s32 port);
s32 func_800C1770(s32 port);
s32 func_800C19F8(s32 port, char *file, s32 mode);
void func_800C1B28(void);
s32 func_800C1B70(void *buffer, s32 offset, s32 size);
s32 func_800C2398(s32 port, char *name, CardFile *files, s32 *count, s32 skip, s32 max);
s32 func_800C25B8(s32 mode, s32 *command, s32 *result);

/* Functions of other areas that no header declares yet. */
void DrawContinuePrompt(s32 a);
void ReadControllers(s32 a);
void DrawString(s32 xy, char *text, s32 a, u8 *b);
void EndFrame(void);

void ShowMemoryCardWarning(void);
void LoadSavedGame(s8 merge);
void InitMemoryCard(void);

#endif
