#include "common.h"
#include "fixed.h"
#include "gte.h"
#include "frontend_imports.h"
#include "u_8009D838.h"
#include "u_8005E2E4.h"
#include "u_80078CD4.h"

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
/* What is left: 11 words: the original copies half to $a0 before the zero test and lays out
 * the return 0 path differently. */
s32 func_8005F054(Widget *w, s16 step)
{
    s16 half = step >> 1;
    s32 scale;
    s32 width;

    if (half == 0) {
        return 0;
    }
    scale = 0x40000000 / (func_8005BC24(half) >> 2);
    width = FixedMul(func_8005BC24(0x400 - half) >> 2, w->width << 11, 12);
    return FixedMul(width, scale, 18);
}
#endif

s32 func_8005F124(Widget *w)
{
    s32 scale;
    s32 width;

    scale = 0x40000000 / (func_8005BC24(0x187) >> 2);
    width = FixedMul(func_8005BC24(0x279) >> 2, w->width << 11, 12);
    return FixedMul(width, scale, 18);
}

/* Sets the view rectangle and, when the projection distance it gives changes, recomputes the
 * matrices that depend on it. */
#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F1D0);
#else
/* What is left: the original loads D_8012478C.width again through its own address after the calls (here through the register that holds the struct), which changes the register allocation. */
void func_8005F1D0(s32 x, s32 y, s32 width, s32 height)
{
    s16 size[2];
    s32 inverse;
    s32 distance;

    D_8012478C.x = x;
    D_8012478C.y = y;
    D_8012478C.width = width;
    D_8012478C.height = height;
    inverse = 0x40000000 / (func_8005BC24(0x187) >> 2);
    distance = FixedMul(func_8005BC24(0x279) >> 2, D_8012478C.width << 11, 12);
    distance = FixedMul(distance, inverse, 18);
    if (D_80124770 != distance) {
        D_80124770 = distance;
        func_8005EAF8(D_8012478C.unk08, &D_8012478C.width, distance);
    }
    size[0] = width;
    size[1] = height - 0x34;
    func_8005EAF8(D_8011DF84, size, D_80124770);
    gte_SetGeomScreen(D_80124770 >> 12);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_8005F31C);

/* Guess: what it costs a piece to go from one cell to another, or 0 if it cannot. */
#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005E2E4", func_800601F0);
#else
/* What is left: 4 words: the original loads mover->info before setting cost = 1, and multiplies into $a3 rather than $v1. */
s32 func_800601F0(CellRef *from, CellRef *to, Mover *mover)
{
    u32 steps;
    s32 cost;
    s32 count;

    if (to == NULL) {
        goto none;
    }
    if (to == from) {
none:
        return 0;
    }
    steps = func_8003D9F4(mover->paths, to);
    if (steps <= mover->stats->range) {
        cost = 1;
        if (func_8007B93C(to, mover->info, -1) >= 0) {
            if (steps != mover->stats->range) {
                goto done;
            }
            if (mover->info
                    ->terrain[D_800DE97C[to->x][to->y + (to->x >> 1) + (to->x & 1)].terrain]
                    .effect == 7) {
                return 0x32000;
            }
            count = func_80078604(to, -1);
            if (count != 0) {
                cost = (mover->info->power << 12) * ((count + 1) >> 1) + 1;
            }
            cost += 0x1000;
        }
        if (steps == mover->stats->range) {
            cost += mover->info->power << 12;
        }
done:
        return cost;
    }
    return func_800A8698(from, to, mover);
}
#endif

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
