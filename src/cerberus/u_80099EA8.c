#include "common.h"
#include "u_80099EA8.h"
#include "sdk.h"
#include "scratch.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_80098270.h"
#include "u_800991D4.h"
#include "u_80099C40.h"
#include "u_8009CC78.h"
#include "u_8009D0BC.h"
#include "u_8009D6A8.h"

u32 D_800DE868;
s32 D_800DE86C;
s32 D_800DE8F4;
u8 *D_800DE9A4;

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80099EA8", func_80099EA8);
#else
/* What is left: the original branches to set mode; cc1 turns it into sltiu/negu. */
void func_80099EA8(s8 demo)
{
    s32 mode;

    SCRATCHPAD->flags = 0;
    mode = -1;
    if (demo != 0) {
        mode = 1;
    }
    FlushCache();
    ResetCallback();
    if (D_800DE9A4 == NULL) {
        D_800DE9A4 = HEAP_START;
        printf("memory available: %d bytes at %08x\n", HEAP_SIZE, HEAP_START);
        EnterCriticalSection();
        InitHeap3(D_800DE9A4, HEAP_SIZE);
        ExitCriticalSection();
    }
    InitGeom();
    gte_SetGeomOffset(160, 146);
    func_8009D60C();
    func_80099140(mode);
    CdInit();
    func_8009D6A8();
    func_80099C40();
    func_80097924();
    func_8005BBA8(GetRCnt(RCntCNT2));
    D_800DE9A4 = malloc3(BIG_BUFFER_SIZE);
    printf("big buffer: %d bytes at %08x\n", BIG_BUFFER_SIZE, D_800DE9A4);
    if (demo != 0) {
        func_80097738(0);
        func_800991D4(1);
        func_80097AD8(1, 0, 0);
        func_80097AD8(0, 0, 0);
        func_80097AD8(2, 0xFFFFFF, 1);
    } else {
        func_80083ADC((void *)0x80018458);
    }
    func_8009CF4C();
    if (demo == 0) {
        func_800991D4(1);
    }
    func_8005D800();
    func_8005DA04();
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80099EA8", func_8009A070);
#else
/* What is left: two scratchpad loads are scheduled one add later than in the original. */
s8 func_8009A070(void)
{
    u32 last = D_800DE868;
    s32 blanks = 4;
    s32 count;
    s32 count2;
    u32 start;

    D_800DE86C -= 8;
    if (D_800DE86C <= 0) {
        blanks = 5;
        D_800DE86C += 30;
    }
    while (SCRATCHPAD->ticks < last + blanks) {
    }
    SCRATCHPAD->ticks;
    D_800DE868 = SCRATCHPAD->ticks;
    do {
        count = GetRCnt(RCntCNT2);
    } while (count < 0);
    start = ((u32)(count * 1000) >> 12) + ((SCRATCHPAD->ticks * 15625) >> 1);
    func_8005B0D4();
    do {
        count2 = GetRCnt(RCntCNT2);
    } while (count2 < 0);
    D_800DE8F4 = ((u32)(count2 * 1000) >> 12) + ((SCRATCHPAD->ticks * 15625) >> 1) - start;
    if (SCRATCHPAD->flags & 0x40000000) {
        return 0;
    }
    return 1;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80099EA8", main);
#else
/* What is left: register choice in the pointer adjustment and the start-up flag. */
int main(int argc, s32 *argv)
{
    s8 demo;

    memcpy(SCRATCHPAD, D_8001C268, 0x400);
    D_8001C26C = (u8 *)((s32)D_8001C26C - ((s32)D_8001C268 - 0x1F800000));
    printf("The Unholy War: %d,%d\n", argc, argv[0]);
    demo = argv[0] == 0;
    if (demo) {
        D_800DE9C0 = 0xFFFFFF;
    } else {
        D_800DE9C0 = 0;
    }
    func_80099EA8(demo);
    D_800DE86C = 30;
    SCRATCHPAD->flags |= 0x8000;
    D_800DE868 = SCRATCHPAD->ticks;
    while (func_8009A070()) {
    }
    func_8009D164();
    func_8005DB54();
    func_8005D8BC();
    func_8009D0B4();
    free3(D_800DE9A4);
    func_8009794C();
    func_80099C80();
    func_8009D724();
    CdControlB(9, NULL, NULL);
    CdSync(0, NULL);
    func_800992B8();
    func_8009D65C();
    StopCallback();
    printf("The Unholy War: end of demo\n");
    return 0;
}
#endif
