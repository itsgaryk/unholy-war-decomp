#include "common.h"
#include "u_8002F7F4.h"
#include "u_8009D838.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002F7F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002FBD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_800303A8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8003083C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030B44);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030C04);
#else
/* What is left: 59 words: flat and rise sit in each other's registers, which shifts the middle. */
void func_80030C04(Orbit *orbit, s32 distance, s32 flat, s32 rise)
{
    s32 side;

    if (flat == 0x1000) {
        flat = func_8005BC24(0x400 - orbit->pitch) >> 2;
    }
    if (rise == 0x1000) {
        rise = func_8005BC24(orbit->pitch) >> 2;
    }
    side = FixedMul(func_8005BC24(orbit->yaw) >> 2, distance, 12);
    side = FixedMul(side, flat, 12);
    orbit->eye.x = orbit->target.x - side;
    orbit->eye.y = orbit->target.y + FixedMul(rise, distance, 12);
    side = FixedMul(func_8005BC24(0x400 - orbit->yaw) >> 2, distance, 12);
    side = FixedMul(side, flat, 12);
    orbit->eye.z = orbit->target.z - side;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030D60);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030EF0);

s16 func_800311E8(void)
{
    if (g_scratch.flags & 0x10) {
        return 1;
    }
    return D_800DFE58;
}

void func_80031210(s16 value)
{
    D_800DFE58 = value;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031220);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031B8C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80031F98);
