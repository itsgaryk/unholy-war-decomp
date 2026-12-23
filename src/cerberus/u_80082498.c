#include "common.h"
#include "u_8002F7F4.h"
#include "u_8003427C.h"
#include "u_80037384.h"
#include "u_80038560.h"
#include "u_80038CA0.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "computer.h"
#include "u_800539F8.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_800821EC.h"
#include "u_80082498.h"
#include "u_8008ACB0.h"
#include "u_80098270.h"
#include "u_800991D4.h"
#include "u_8009A3DC.h"
#include "u_8009CAB8.h"
#include "u_8009CC78.h"
#include "u_80099C40.h"

/* Counts down the time of each button, and starts it for the ones that have just been pressed. */
static __inline__ s8 UpdateTimers(s8 *timers, s32 now, s32 before)
{
    s32 pressed = 0;
    s8 *time = timers;
    u32 bit = 0x8000;

    do {
        if (*time != 0) {
            (*time)--;
        } else if ((now & bit) && !(before & bit)) {
            *time = 15;
            pressed = 1;
        }
        bit >>= 1;
        time++;
    } while (bit != 0);
    return pressed;
}

s32 func_80082498(s32 index)
{
    s32 shown;

    if (!(g_flags & 0x20000000)) {
        s32 flags = g_flags2;
        char *text;

        D_800E09A8.kind = 0;
        D_800E09A8.answer = NULL;
        text = D_800C9DF0[index];
        g_flags2 = flags | 2;
        func_800821EC(text);
        shown = 1;
    } else {
        shown = 0;
    }
    return shown;
}

void func_80082510(s32 index, s32 kind, s8 *answer)
{
    D_800E09A8.kind = 2;
    D_800E09A8.choice = kind;
    D_800E09A8.answer = answer;
    g_flags |= 0x20000000;
    g_flags2 &= ~2;
    *answer = -1;
    func_800821EC(D_800C9DF0[index]);
}

s32 func_80082598(void)
{
    s32 result = 0;

    if (g_flags & 0x20000000) {
        result = D_800E09A8.kind == 2;
    }
    return result;
}

char *func_800825CC(s32 index)
{
    return D_800C9DF0[index];
}

void func_800825E8(void)
{
    g_flags &= ~0x20000000;
    g_flags2 &= ~2;
}

/* Starts the timers of the buttons that a side has just pressed. Every fifth press counts. */
s8 func_80082624(s8 *timers, s32 side)
{
    return UpdateTimers(timers, D_800DDD00[side] & USED_BUTTONS, D_800DDD08[side] & USED_BUTTONS)
               ? (u32)func_8005BAE0() % 5 == 0
               : 0;
}

/* The hits that a side has taken, flying off its bar. */
static __inline__ void DrawHits(HitLog *log, s32 x, s32 y)
{
    HitMark *mark;
    s32 mask;

    for (mark = &log->marks[7], mask = 0x80; mask != 0; mark--, mask >>= 1) {
        if (log->used & mask) {
            Picture *number;

            if (func_8004045C(&log->sheets[mark->side + 3], mark->frame, &number) == 0) {
                log->used &= ~mask;
            } else {
                mark->frame++;
                func_80098270(((x - (PICTURE_WIDTH(number) >> 1) - mark->x) & 0xFFFF) | (y << 16),
                              0, (s32)number, 2);
            }
        }
    }
}

void func_80082724(HitLog *log, s32 value, s32 step)
{
    Picture *picture;
    s32 x;
    s32 y;
    s32 left;

    func_8004045C(&log->sheets[0], 0, &picture);
    if (log->unk02 == 1) {
        x = (320 - PICTURE_WIDTH(picture)) >> 1;
        y = 180;
    } else {
        if (log->unk02 == 0) {
            x = 20;
        } else {
            x = 300 - PICTURE_WIDTH(picture);
        }
        y = 172;
    }
    func_80098270((x & 0xFFFF) | (180 << 16), 0, (s32)picture, 0);
    x += 103;
    left = x;
    func_8004045C(&log->sheets[1], 0, &picture);
    do {
        func_80098270((left & 0xFFFF) | ((y + log->unk03 + 13) << 16), 0, (s32)picture, 0);
        left -= 5;
        value -= step;
    } while (value > 0);
    left -= 4;
    func_8004045C(&log->sheets[2], 0, &picture);
    func_80098270((left & 0xFFFF) | ((y + log->unk03 + 13) << 16), 0, (s32)picture, 0);
    DrawHits(log, x - 2, y + 4);
}

void func_800829D8(HitLog *log, s32 side, s32 x)
{
    log->used |= 1 << log->next;
    log->marks[log->next].side = side;
    if (side == 0) {
        x -= 2;
    } else {
        x += 2;
    }
    log->marks[log->next].x = x * 5;
    log->marks[log->next].frame = 0;
    log->next++;
    if (log->next == 8) {
        log->next = 0;
    }
}

void func_80082A88(Camera *unused)
{
    Picture *picture;

    if (D_800C9F84.time > 60) {
        func_8004045C(&D_800C9F84.sheets[D_800C9F84.current], 0, &picture);
        if (D_800C9F84.time < 75) {
            s32 level = ((D_800C9F84.time - 60) << 12) / 15;

            D_800DE994 = GREY((u32)(level * 0x80) >> 12);
            func_80098270(XY(123, 29), 0, (s32)picture, 3);
            func_80098270(XY(123, 31), 0, (s32)picture, 3);
            func_80098270(XY(125, 29), 0, (s32)picture, 3);
            func_80098270(XY(125, 31), 0, (s32)picture, 3);
            D_800DE994 = RGB((u32)(level * 0x60) >> 12, (u32)(level * 0xB0) >> 12,
                             (u32)(level * 0xB0) >> 12);
            func_80098270(XY(124, 30), 0, (s32)picture, 2);
        } else {
            Picture *button;
            s32 value; /* a level of grey, then the position of the text */

            D_800DE994 = 0x80808080;
            func_80098270(XY(123, 29), 0, (s32)picture, 3);
            func_80098270(XY(123, 31), 0, (s32)picture, 3);
            func_80098270(XY(125, 29), 0, (s32)picture, 3);
            func_80098270(XY(125, 31), 0, (s32)picture, 3);
            D_800DE994 = 0x8060B0B0;
            func_80098270(XY(124, 30), 0, (s32)picture, 2);
            D_800DE994 = 0;
            if (D_800C9F84.time < 90) {
                value = (D_800C9F84.time - 75) * 127 / 15;
                D_800DE994 = GREY(value);
            }
            button = (Picture *)D_8011BF50[0].id;
            func_800374C0(XY(200, 213), 0, (s32)button, 2);
            value = PICTURE_WIDTH(button) + 202;
            value = (value & 0xFFFF) | (215 << 16);
            func_80037384(value, (s32) "Continue", 8, (s32)D_8011BF38);
        }
        D_800DE994 = 0;
    }
}

void func_80082D90(void)
{
    if (D_800C9F84.current == -1) {
        s32 index = D_800C9FA4.unk03 - 1;

        if (g_flags & 0x8000) {
            D_800DE944 = D_800DE9A4 + 0x26800;
        } else {
            D_800DE944 = D_800DE9A4 + 0x42000;
        }
        func_8009CC78(index + 0x3E, D_800DE944, 0);
        func_80037710(0);
        while (!(s8)func_8009CDA0()) {
        }
        D_800DE998 = (s32)D_800DE944;
        D_800DE9A8 = D_800DE998 + func_8009CED0(0);
        func_80098E9C(D_800DE944 + func_8009CED0(2), 13, 1);
        D_800DE920 = (ImageBank *)(D_800DE944 + func_8009CED0(1));
        func_8009CAB8((s32)D_800DE920, 13);
        func_800401E4(0, D_800DE920);
        func_80040028(D_800C9F84.sheets, 1, 0);
        D_800C9F84.current = 0;
        func_8005AFEC(0);
        D_800C9F84.time = 0;
    }
    func_800992E4();
    func_8009978C((u32 *)D_800DE9A8);
    func_80082A88(D_80124764);
    if (D_800DE9BD != 0) {
        func_8005B010();
    }
    func_800993E4();
    if (D_800DE9BD == 0) {
        func_8005D1B4(1);
        if (PRESSED(0) & PAD_CROSS) {
            func_8005CBDC(D_800DE8E4, 2);
            func_8005CA00();
            if (D_800C9F84.time < 75) {
                D_800C9F84.time = 75;
            } else {
                D_800C9F84.current = -1;
                func_800401DC(D_800C9F84.sheets, 1);
                func_80037624();
                if (g_flags & 0x8000) {
                    func_80037600(0x21, (s32)(D_800DE9A4 + 0x26800));
                }
                func_80037710(0);
                g_flags2 &= ~0x200000;
                if (g_flags & 0x8000) {
                    func_8005AFEC(0);
                    while (!(s8)func_8009CDA0()) {
                    }
                    D_800DE9A8 = D_800DE998 + func_8009CED0(0);
                }
                if (g_flags2 & 0x4000000) {
                    g_flags2 &= ~0x4000000;
                    func_8009A884();
                    func_8009A92C(&D_8011B7A4);
                    if (!(g_flags2 & 0x80000)) {
                        g_flags |= 0x8040;
                    }
                }
            }
        } else {
            D_800C9F84.time++;
        }
    }
}

void func_8008310C(void)
{
    if (D_800C9F84.current == -1) {
        s32 level;
        Object *object;

        if (!(g_flags2 & 0x20000)) {
            g_flags2 |= 0x20000;
        }
        if (g_flags2 & 0x40000) {
            s32 number = func_8003C768();

            level = number - 0xC6;
            if (g_flags & 4) {
                level = number - 0xBA;
            }
        } else {
            level = 0;
        }
        D_800DE944 = D_800DE9A4 + 0x42000;
        func_8009CC78(0x24, D_800DE944, 0);
        func_80037710(0);
        while (!(s8)func_8009CDA0()) {
        }
        func_80098E9C(D_800DE944 + func_8009CED0(2), 11, 1);
        D_800DE920 = (ImageBank *)(D_800DE944 + func_8009CED0(1));
        func_8009CAB8((s32)D_800DE920, 11);
        func_800401E4(4, D_800DE920);
        D_800DE91C = 0;
        func_8003517C(&D_800C9F84.object, 1, 0);
        D_800DE944 += func_8009CED0(2);
        func_8009CC78(level + 0x25, D_800DE944, 1);
        D_800DE998 = (s32)D_800DE944;
        D_800DE9A8 = D_800DE998 + func_8009CED0(0);
        D_800DE920 = (ImageBank *)(D_800DE944 + func_8009CED0(1));
        if (level == 0) {
            func_80098E9C(D_800DE944 + func_8009CED0(2), 12, 1);
        } else {
            func_80098E9C(D_800DE944 + func_8009CED0(2), 13, 1);
        }
        func_8009CAB8((s32)D_800DE920, 12);
        func_800401E4(0, D_800DE920);
        if (level == 0) {
            func_80040028(&D_800C9F84.sheets[0], 1, 0);
        } else {
            func_80040028(&D_800C9F84.sheets[1], 1, 0);
        }
        if (level == 0) {
            D_800DE944 += func_8009CED0(2);
            D_800C9F84.current = 0;
            if (g_flags & 4) {
                func_8009CC78(0x32, D_800DE944, 1);
            } else {
                func_8009CC78(0x26, D_800DE944, 1);
            }
            func_80098E9C(D_800DE944 + func_8009CED0(1), 13, 0);
            D_800DE920 = (ImageBank *)(D_800DE944 + func_8009CED0(0));
            func_8009CAB8((s32)D_800DE920, 13);
            func_800401E4(1, D_800DE920);
            func_80040028(&D_800C9F84.sheets[1], 1, 0);
        } else {
            D_800C9F84.current = 1;
        }
        func_8003427C();
        D_800DE988->unkA0.vz = D_800DE988->unkA0.vy = D_800DE988->unkA0.vx = 0x100;
        func_80038E54();
        D_800DE988->unk52 |= 1;
        object = func_800518CC(D_800C9F84.object);
        if (object != NULL) {
            object->unk90 = -1;
            object->heading = object->unkB8 = 0;
            object->position = D_80124764[0].view.to;
            SET_IDENTITY(&object->rotation);
            object->lastPosition = object->position;
            object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x3200;
            object->flags |= 0x500;
        }
        D_80124834 = func_80083788;
        D_80124830 = func_80082A88;
        func_80031210(0);
        D_8011DFC0.from = NULL;
        D_8011DFC0.to = NULL;
        g_flags = (g_flags | 0x10) & ~0x17040;
        func_8005AFEC(0);
        D_800C9F84.time = 0;
    }
    if (D_800DE9BD == 0) {
        if (PRESSED(0) & PAD_CROSS) {
            func_8005CBDC(D_800DE8E4, 2);
            func_8005CA00();
            if (D_800C9F84.time < 75) {
                D_800C9F84.time = 75;
            } else if (D_800C9F84.current++ <= 0) {
                D_800C9F84.time = 0;
            } else {
                D_800C9F84.current = -1;
                func_80034480();
                func_8009A884();
                g_flags2 &= ~0x4000000;
                if (g_flags2 & 0x8000000) {
                    g_flags2 &= ~0x8000000;
                    func_8008ADB0();
                } else {
                    func_8009A92C(&D_8011B7A4);
                }
                D_80124834 = NULL;
                D_80124830 = NULL;
                if (D_800C9F84.object != NULL) {
                    func_800351FC(&D_800C9F84.object, 1);
                    D_800C9F84.object = NULL;
                }
                func_800401DC(&D_800C9F84.sheets[0], 1);
                if (D_800C9F84.sheets[1].id != 0) {
                    func_800401DC(&D_800C9F84.sheets[1], 1);
                }
                func_80037624();
                func_80037710(0);
                g_flags = (g_flags & ~0x10) | 0x10000;
                if (g_flags2 & 0x40000) {
                    D_800DE9AC = func_8003C768() + 1;
                    func_80038560();
                    g_flags |= 0x200000;
                }
                g_flags2 &= ~0x60000;
            }
        } else {
            D_800C9F84.time++;
        }
    }
}

void func_80083788(void)
{
    func_8009978C((u32 *)D_800DE9A8);
}
