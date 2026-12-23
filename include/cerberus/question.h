#ifndef QUESTION_H
#define QUESTION_H

#include "u_8005E2E4.h"
#include "message_screens.h"

/* The yes or no question on the screen. */
typedef struct {
    s8 answer; /* 0 yes, 1 no, -1 when there is none */
    s8 player; /* who may answer, -1 for both */
    PingPong pulse;
} Question;

extern Question g_question;
extern char g_questionYesText[];
extern char g_questionNoText[];
extern s32 g_fadeColor;
extern s16 g_levelId;

s8 AskYesNo(char *question, s32 player);
void AskSaveProgress(void);
void AskRetry(void);

/* Functions of other areas that no header declares yet. */
void FreeSceneObjects(void);
s32 DrawAcceptPrompt(s32 a);
void OpenSaveMatchScreen(s32 a);
void UpdateSaveGameScreen(void);

#endif
