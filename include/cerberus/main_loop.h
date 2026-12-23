#ifndef MAIN_LOOP_H
#define MAIN_LOOP_H

#include "types.h"
#include "card_screens.h"
#include "movie.h"

#ifndef PORT /* the port has it in port_gte.h */
/* PSY-Q's gte_SetGeomOffset: the screen position of the projection centre. */
#define gte_SetGeomOffset(r1, r2) \
    __asm__ volatile( \
        "sll $12, %0, 16\n" \
        "sll $13, %1, 16\n" \
        "ctc2 $12, $24\n" \
        "ctc2 $13, $25\n" \
        : \
        : "r"(r1), "r"(r2) \
        : "$12", "$13")
#endif

#define HEAP_START ((u8 *)0x801258B0)
#define HEAP_SIZE 0xD8750
#define BIG_BUFFER_SIZE 0x91800

extern u8 *g_loadBuffer;     /* heap, then the big load buffer */
extern u32 g_lastFrameTicks;     /* vertical blank count when the last frame ended */
extern s32 g_frameRemainder;     /* thirds of a blank left before one extra is waited */
extern s32 g_updateDuration;     /* time the last frame took */
extern s32 g_fadeColor;
extern u8 *D_8001C268;     /* data copied to the scratchpad at start-up */

/* Functions of other areas. */
void ApplySettings(void *arg0);
void func_8009794C(void);
void StartDisplay(s8 clear);
void RunGameTurn();
s32 InstallObjectHandlers(void);
void LoadCommonFiles(void);
void func_8009D0B4(void);

void InitGame(s8 demo);
s8 RunFrame(void);

#endif
