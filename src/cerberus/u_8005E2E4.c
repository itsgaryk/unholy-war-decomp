#include "common.h"
#include "frontend_imports.h"
#include "u_8009D838.h"
#include "u_8005E2E4.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005E2E4);

void func_8005E9FC(PingPong *p, s32 speed, u32 delays, u32 limits)
{
    p->min = limits;
    p->max = limits >> 16;
    p->minDelay = delays;
    p->delay = 0;
    p->speed = speed;
    p->maxDelay = delays >> 16;
    p->value = p->min;
    p->step = (p->max - p->min + speed - 1) / speed;
}

s32 func_8005EA70(PingPong *p)
{
    s32 next;

    if (p->delay != 0) {
        p->delay--;
        return p->value;
    }
    next = p->value + p->step;
    if (next >= p->max) {
        next = p->max;
        p->delay = p->maxDelay;
        p->step = -p->step;
    } else if (next <= p->min) {
        next = p->min;
        p->delay = p->minDelay;
        p->step = -p->step;
    }
    return p->value = next;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005EAF8);

void func_8005F01C(Widget *w, s32 value)
{
    if (w->value != value) {
        w->value = value;
        func_8005EAF8(w->unk30, &w->width, value);
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F054);
#else
/* What is left: the original multiplies with mflo before mfhi into $v0/$v1; long long gives another
 * register order and a dead shift. Probably a fixed-point macro. */
s32 func_8005F054(Widget *w, s16 step)
{
    s32 half = step >> 1;
    s32 scale;
    s32 width;

    if (half == 0) {
        return 0;
    }
    scale = 0x40000000 / (func_8005BC24(half) >> 2);
    width = ((long long)(func_8005BC24(0x400 - half) >> 2) * (w->width << 11)) >> 12;
    return ((long long)width * scale) >> 18;
}
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F124);
#else
/* What is left: the original multiplies with mflo before mfhi into $v0/$v1; long long gives another
 * register order and a dead shift. Probably a fixed-point macro. */
s32 func_8005F124(Widget *w)
{
    s32 scale;
    s32 width;

    scale = 0x40000000 / (func_8005BC24(0x187) >> 2);
    width = ((long long)(func_8005BC24(0x279) >> 2) * (w->width << 11)) >> 12;
    return ((long long)width * scale) >> 18;
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F1D0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F31C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_800601F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_800603A0);

s32 func_80060784(s32 index)
{
    return D_800E06FC[index].flags == 0;
}

s32 func_800607A8(s32 index, s32 bit)
{
    return ((D_800E06FC[index].flags >> bit) ^ 1) & 1;
}

void func_800607D8(s32 index)
{
    s32 current = D_800E06FC[index].current;
    u16 flags = D_800E06FC[index].flags;

    D_800E06FC[index].flags = flags & ~(1 << current);
}
