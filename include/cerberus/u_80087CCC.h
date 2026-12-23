#ifndef U_80087CCC_H
#define U_80087CCC_H

#include "u_8005E2E4.h"
#include "u_80082498.h"

/* The yes or no question on the screen. */
typedef struct {
    s8 answer; /* 0 yes, 1 no, -1 when there is none */
    s8 player; /* who may answer, -1 for both */
    PingPong pulse;
} Question;

extern Question g_question;
extern char D_800DE6C0[];
extern char D_800DE6C4[];
extern s32 g_fadeColor;
extern s16 g_levelId;

s8 AskYesNo(char *question, s32 player);
void AskSaveProgress(void);
void AskRetry(void);

/* Functions of other areas that no header declares yet. */
void func_800342E8(void);
s32 DrawAcceptPrompt(s32 a);
void func_80095CDC(s32 a);
void UpdateSaveGameScreen(void);

#endif
