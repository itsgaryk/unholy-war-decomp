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

extern Question D_800C9FB4;
extern char D_800DE6C0[];
extern char D_800DE6C4[];
extern s32 D_800DE9C0;
extern s16 D_800DE9AC;

s8 func_80087CCC(char *question, s32 player);
void func_80088050(void);
void func_80088104(void);

/* Functions of other areas that no header declares yet. */
void func_800342E8(void);
void func_800386AC(s32 a);
s16 func_800387F8(void);
void func_80037EBC(s32 a);
void func_80095CDC(s32 a);
void func_8009646C(void);

#endif
