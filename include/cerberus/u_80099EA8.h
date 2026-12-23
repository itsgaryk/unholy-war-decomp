#ifndef U_80099EA8_H
#define U_80099EA8_H

#include "types.h"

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

#define HEAP_START ((u8 *)0x801258B0)
#define HEAP_SIZE 0xD8750
#define BIG_BUFFER_SIZE 0x91800

extern u8 *D_800DE9A4;     /* heap, then the big load buffer */
extern u32 D_800DE868;     /* vertical blank count when the last frame ended */
extern s32 D_800DE86C;     /* thirds of a blank left before one extra is waited */
extern s32 D_800DE8F4;     /* time the last frame took */
extern s32 D_800DE9C0;
extern u8 *D_8001C268;     /* data copied to the scratchpad at start-up */
extern u8 *D_8001C26C;     /* pointer into that data, moved with it */

/* Functions of other areas. */
void func_80083ADC(void *arg0);
void func_80097738(s32 arg0);
void func_8009794C(void);
void func_80097924(void);
void func_80097AD8(s32 arg0, s32 color, s32 arg2);
void func_800991D4(s8 clear);
void func_8005B0D4();
s32 func_8005D800(void);
void func_8005DA04(void);
void func_8009D0B4(void);

void func_80099EA8(s8 demo);
s8 func_8009A070(void);

#endif
