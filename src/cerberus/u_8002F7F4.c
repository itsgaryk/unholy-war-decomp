#include "common.h"
#include "fixed.h"
#include "sdk.h"
#include "u_8002F7F4.h"
#include "u_8009D838.h"
#include "u_8005BAE0.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002F7F4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8002FBD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_800303A8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_8003083C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8002F7F4", func_80030B44);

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

s32 func_80030D60(Orbit *orbit)
{
    Vec3 delta;
    s32 length;
    s32 angle;

    delta.x = orbit->target.x - orbit->eye.x;
    delta.y = orbit->target.y - orbit->eye.y;
    delta.z = orbit->target.z - orbit->eye.z;
    length = VEC_LENGTH(&delta);
    angle = func_8005BD64(delta.z, delta.x);
    if ((s16)angle != 0x1000) {
        orbit->yaw = angle;
    }
    angle = func_8005BE40(delta.y, length);
    if ((s16)angle != 0x1000) {
        orbit->pitch = -angle & 0xFFF;
    }
    return length;
}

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
