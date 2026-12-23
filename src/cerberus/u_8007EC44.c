#include "common.h"
#include "fixed.h"
#include "frontend_imports.h"
#include "u_8009CC78.h"
#include "u_8007EC44.h"
#include "scratch.h"
#include "u_80037384.h"
#include "u_80098270.h"
#include "u_8002F7F4.h"
#include "u_8004D55C.h"
#include "u_800821EC.h"
#include "u_80099C40.h"
#include "u_8009CAB8.h"
#include "u_8009D0BC.h"
#include "u_8008ACB0.h"
#include "u_80082498.h"

s32 D_800DE634;
s32 D_800DE638;
static Object *D_800DE7D0[2]; /* the two characters as loaded */
s32 D_800DE63C;
s32 D_800DE640;
s32 D_800DE644;
s32 D_800DE648;
s32 D_800DE654;
s32 D_800DE658;
s32 D_800DE65C;
s32 D_800DE660;
s32 D_800DE668;
s32 D_800DE680;
s32 D_800DE68C;
Move *D_800DE690;
s32 D_800DE694;
s8 D_800DE6A3; /* the pictures of the first two levels (cycle, random) */
s8 D_800DE6A4;
s8 D_800DE6A5;
static s8 D_800DE6A6[2]; /* how long they have been shown */
PingPong D_800DE7EC;
s32 D_800DE8C8;
s32 D_800DE8E8;
s32 D_800DE8FC;
s32 D_800DE910;
s32 D_800DE974;
s32 D_800DE66C;
s32 D_800DE670;
s32 D_800DE674;
s32 D_800DE678;
static Object *D_800DE7D8[2]; /* the two characters on show */
s32 D_800DE7E0[2];
Object *D_800DE7E8;
s32 D_800DE9A0;

void func_8007EC44(s32 id)
{
    s32 sound = 0;

    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(D_8011CDD8[id], sound);
    }
    D_800DE648 = -1;
}

void func_8007ECE4(void)
{
    s32 sound;
    s32 id;

    D_800DE634 = 0;
    g_flags &= ~0x10;
    func_80034480();
    sound = 0;
    id = D_800DE648;
    switch (id) {
    case 1:
        sound = 0x3F;
        break;
    case 2:
        sound = 0x52;
        break;
    case 3:
        sound = 0x1B;
        break;
    case 4:
        sound = 0x2B;
        break;
    }
    if (sound != 0) {
        func_800401DC(D_8011CDD8[id], sound);
    }
    D_800DE648 = -1;
    func_80037624();
    func_800401DC(D_8012487C, 6);
    D_800DE63C = 0;
}

/* Loads the pictures, characters and sounds of the screens. */
void func_8007EDC8(void)
{
    s32 screen;
    s32 i;
    s32 j;
    Object *object;
    u8 *bank;

    D_800DE634 = 1;
    D_800DE91C = 30;
    D_800DE944 = D_800DE9A4 + 0x5000;
    func_8009CC78(30, D_800DE944, 1);
    func_80098E9C(D_800DE944 + func_8009CED0(0), 6, 1);
    func_8009D0BC(8);
    screen = func_8009CEB8(1);
    bank = D_800DE944 + func_8009CED0(1);
    func_8009D5CC(bank, func_8009CEB8(1) + func_8009CEB8(2));
    while (!func_8009D5EC()) {
    }
    D_800DE91C++;
    func_8009CC78(D_800DE91C, D_800DE944, 1);
    D_800DE920 = (ImageBank *)(D_800DE944 + func_8009CED0(0));
    func_8009CAB8((s32)D_800DE920, 6);
    func_800401E4(4, D_800DE920);
    func_80040028((SheetRef *)D_8012487C, 6, 0);
    D_8011CDD8[0] = (SheetEntry *)D_8012487C;
    D_800DE91C = 1;
    for (i = 0; i < 2; i++) {
        object = (Object *)(D_800DE944 + func_8009CED0(D_800DE91C));
        func_8009CAF4(object, D_800DE920);
        func_8009CB14((s32 *)(D_800DE944 + func_8009CED0(D_800DE91C + 1)), D_800E0944[i], 10);
        D_800DE7E0[i] = 0;
        for (j = 0; j < 10; j++) {
            if (D_800E0944[i][j] == NULL) {
                break;
            }
            D_800DE7E0[i]++;
        }
        object->unk7C = D_800E0944[i];
        D_800DE7D0[i] = object;
        D_800DE91C += 2;
    }
    for (i = 1; i < 5; i++) {
        D_800E0994[i] = (s32)(D_800DE944 + func_8009CED0(D_800DE91C));
        func_8009CAB8(D_800E0994[i], i + 6);
        D_800DE91C++;
    }
    D_800DE8E0 = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C++)));
    func_8008ACB0(screen);
}

void func_8007F0B4(s32 menu)
{
    s32 index;
    s32 file;

    func_8009CC78(menu + 0x1F, D_800DE9A4 + 0x26800, 0);
    switch (menu) {
    case 1:
        D_8011CDD8[1] = D_8011CDF0;
        index = 0x3F;
        break;
    case 2:
        D_8011CDD8[2] = D_8011B454;
        index = 0x52;
        break;
    case 3:
        D_8011CDD8[3] = D_8011DFD4;
        index = 0x1B;
        break;
    case 4:
        D_8011CDD8[4] = D_8011C050;
        index = 0x2B;
        break;
    }
    file = D_800E0994[menu];
    D_800DE920 = (ImageBank *)file;
    func_800401E4(0, (ImageBank *)file);
    func_80040028(D_8011CDD8[menu], index, 0);
}

/* Moves the character on show on: starts the wanted animation, fades it and turns it. */
void func_8007F1E0(void)
{
    Object *model = D_800DE7D8[0];
    s32 time;
    s32 size;

    if (D_800DE638 == 2) {
        model->unk84 = 0x200;
        D_800DE638 = 3;
    }
    if (D_800DE8E8 != -1) {
        model->flags &= ~0x400000;
        func_8002F238(model, 0, D_800DE8E8);
        D_800DE8FC = D_800DE8E8;
        D_800DE8E8 = -1;
    }
    D_800DE644 = D_800DE640;
    time = func_8002F164(D_800DE7D8[0]);
    if (time >= 0xE66) {
        model->unk84 = 0x80;
    }
    if (D_800DE9A8 == 0 && D_800DE8FC >= 1 && D_800DE8FC <= 6) {
        if (D_800DE8FC & 1) {
            if (time < 0xC00) {
                size = 0;
            } else {
                size = (time - 0xC00) * 4;
                if (size > 0x1000) {
                    size = 0x1000;
                }
            }
            size = 0x1000 - size;
        } else if (time >= 0xC00) {
            size = 0x1000;
        } else {
            size = (0xC00 - time) * 4;
            size = 0x1000 - size;
        }
        func_80038EB0(size, size);
    }
    if (time >= 0x1000 && D_800DE8FC != 7) {
        D_800DE7D8[0]->flags |= 0x400000;
        D_800DE638 = 0;
        model->unk84 = 0x80;
        if (D_800DE654 == 1) {
            D_800DE654 = 2;
        }
    }
    if (time >= 0xE66 && D_800DE8FC == -1 && D_800DE910 == -2) {
        D_800DE910 = 0;
    }
    if (time >= 0x1000 && D_800DE8FC == -1) {
        D_800DE8E8 = 7;
        return;
    }
    if (D_800DE68C != 0) {
        D_800DE68C--;
        model->unkB8 &= 0xFFF;
        model->heading &= 0xFFF;
        func_8009ED08(&model->rotation, model->unkB8, model->heading);
    }
}

/* Starts the move of the character from one place of the menu to another. */
void func_8007F3E4(s32 to, s32 from)
{
    s32 anim = -1;
    s32 loop;
    s32 i = 0;
    s32 group = D_800DE648 - 1;

    while (1) {
        D_800DE690 = &D_800C9850[group][i];
        if (D_800DE690->from == -1) {
            break;
        }
        if (D_800DE690->from == from && D_800DE690->to == to) {
            anim = D_800DE690->anim;
            D_800DE9A0 = 1;
            D_800DE66C = D_800DE690->startZ;
            D_800DE670 = D_800DE690->z;
            D_800DE674 = D_800DE690->startX;
            D_800DE678 = D_800DE690->x;
            loop = D_800DE690->loop;
            if (loop == 0) {
                D_800DE680 = 6;
            } else {
                D_800DE680 = 8;
            }
            break;
        }
        i++;
    }
    if (anim != -1) {
        func_8002F238(D_800DE7E8, 0, anim);
        if (loop != 0) {
            D_800DE7E8->unk84 = 0x100;
        } else {
            D_800DE7E8->unk84 = 0xC0;
        }
        D_800DE7E8->flags |= 0x400000;
    }
}

/* Where something moving from `from` to `to` (tenths) is at time t of 0..0x1000: it speeds up over
 * the first third, moves evenly, and slows down over the last third. */
/* a / b, with 12 fraction bits. It was a macro: an inline function gives other registers. */
#define DIVIDE(a, b)                                                                               \
    ({                                                                                             \
        s32 scale_ = 0x40000000 / (b);                                                             \
        FixedMul(a, scale_, 18);                                                                   \
    })

/* Where something moving evenly from `from` to `to` (tenths) is at time t of 0..0x1000. */
static __inline__ s32 MoveEvenly(s32 t, s32 from, s32 to)
{
    from = (from << 12) / 10;
    to = (to << 12) / 10;
    return from + FixedMul(to - from, t, 12);
}

s32 func_8007F500(s32 t, s32 from, s32 to)
{
    s32 endEven;
    s32 rampUp;
    s32 startEven;
    s32 rampDown;
    s32 distance;
    s32 speed;
    s32 result;

    from = (from << 12) / 10;
    to = (to << 12) / 10;
    rampUp = FixedMul(0x1000, 0x555, 12);
    rampDown = 0x1000 - FixedMul(0x1000, 0x555, 12);
    distance = to - from;
    startEven = from + FixedMul(distance, 0x555, 12);
    endEven = to - FixedMul(distance, 0x555, 12);
    if (t <= rampUp) {
        speed = DIVIDE(startEven - from, FixedMul(rampUp, rampUp, 12));
        result = FixedMul(FixedMul(speed, t, 12), t, 12) + from;
    } else if (t >= rampDown) {
        speed = DIVIDE(startEven - from, FixedMul(rampUp, rampUp, 12));
        result = to - FixedMul(speed, FixedMul(0x1000 - t, 0x1000 - t, 12), 12);
    } else {
        s32 base;

        speed = DIVIDE(endEven - startEven, rampDown - rampUp);
        base = startEven - FixedMul(speed, rampUp, 12);
        result = FixedMul(speed, t, 12) + base;;
    }
    return result;
}

void func_8007F7B0(void)
{
    Move *move;

    func_8002F238(D_800DE7E8, 0, 3);
    D_800DE9A0 = 2;
    D_800DE7E8->flags &= ~0x400000;
    func_8005CBDC(D_800DE8E0, 4);
    move = D_800DE690;
    if (move != NULL) {
        Object *model = D_800DE7E8;

        model->position.x = (move->x << 12) / 10;
        model->position.y = 0;
        model->position.z = (move->z << 12) / 10;
    }
}

void func_8007F868(void)
{
    D_800DE9A0 = 0;
    D_800DE7E8->flags &= ~0x400000;
    func_8002F238(D_800DE7E8, 0, 0);
}

/* Moves the character along, and ends its move. */
void func_8007F8A8(void)
{
    s32 t = func_8002F164(D_800DE7E8);

    if (D_800DE9A0 != 1 && D_800DE9A0 != 3) {
        return;
    }
    if (t >= 0x1000) {
        if (D_800DE9A0 == 1) {
            D_800DE7E8->position.x = MoveEvenly(0x1000, D_800DE674, D_800DE678);
            D_800DE7E8->position.z = func_8007F500(0x1000, D_800DE66C, D_800DE670);
        }
        D_800DE9A0 = 0;
        D_800DE7E8->flags &= ~0x400000;
        func_8002F238(D_800DE7E8, 0, 0);
    } else if (D_800DE9A0 == 1) {
        D_800DE7E8->position.x = MoveEvenly(t, D_800DE674, D_800DE678);
        D_800DE7E8->position.z = func_8007F500(t, D_800DE66C, D_800DE670);
    }
}

/* Puts the camera and the second character where the menu starts. */
void func_8007FA38(void)
{
    Move *move;

    if (D_800DE7D8[0] != NULL) {
        D_800DE7D8[0]->nodeFlags |= 1;
    }
    if (D_800DE7D8[1] != NULL) {
        D_800DE7D8[1]->nodeFlags &= ~1;
    }
    D_80124764[0].view.to.x = D_80124764[0].view.to.y = D_80124764[0].view.to.z = 0;
    D_80124764[0].view.from.x = 0;
    D_80124764[0].view.from.y = 0x52000;
    D_80124764[0].view.from.z = 0;
    func_80030D60(&D_80124764[0].view);
    D_80124764[0].view.heading = 0x800;
    move = &D_800C9850[D_800DE648 - 1][0];
    D_800DE690 = move;
    D_800DE7E8->position.x = MoveEvenly(0x1000, 0, move->startX);
    D_800DE7E8->position.z = func_8007F500(0x1000, 0, move->startZ);
    D_800DE690 = NULL;
}

/* Looks a picture of a sheet up. */
#define GET_PICTURE(sheet, index, picture) (*(picture) = (sheet)[index].image)

/* Draws the moving mark beside a line of a menu, and its glow. */
static __inline__ void DrawCursor(s32 menu, s32 first, s32 x, s32 y, s32 shade)
{
    s32 frame;
    s32 next;
    s32 image;

    frame = first + (func_8005BAE0() & 7);
    GET_PICTURE(D_8011CDD8[menu], frame, &image);
    next = frame + 8;
    func_80098270(POSITION(x, y), 0, image, 2);
    D_800DE994 = GREY(shade);
    GET_PICTURE(D_8011CDD8[menu], next, &image);
    func_80098270(POSITION(x, y), 0, image, 2);
    D_800DE994 = 0;
}

void func_8007FB5C(s32 menu)
{
    s32 pulse = D_800DE694 % 400;
    s32 x;
    s32 y;
    s32 first;
    s32 choice;
    s32 shade;

    if (pulse > 200) {
        pulse = 400 - pulse;
    }
    shade = pulse + 0x30;
    choice = D_800DE640;
    if (menu == 1) {
        x = 0;
        y = choice * 21 + 125;
        first = 31;
    } else if (menu == 2) {
        x = 0;
        y = choice * 17 + 112;
        first = 50;
    } else if (menu == 3) {
        x = 0;
        y = choice * 19 + 36;
        if (choice == 4) {
            x = -7;
            y += 48;
        } else if (choice == 3) {
            y += 20;
        }
        first = 11;
    }
    DrawCursor(menu, first, x, y, shade);
}

void func_8007FD24(s32 menu)
{
    s32 pulse = D_800DE694 % 400;
    s32 x;
    s32 shade;
    s32 y;
    s32 first;
    s32 choice;

    if (pulse > 200) {
        pulse = 400 - pulse;
    }
    shade = pulse + 0x30;
    if (menu == 1) {
        x = 99;
        choice = D_800DE640;
        y = choice * 20 + 139;
        if (choice == 2) {
            x = 101;
            y -= 2;
        }
        first = 47;
    } else if (menu == 2) {
        x = 99;
        choice = D_800DE640;
        first = 66;
        y = choice * 17 + 129;
    } else if (menu == 3) {
        return;
    }
    DrawCursor(menu, first, x, y, shade);
}

/* The index of the level at a place of the menu that shows two rows of two at a time. */
static __inline__ s32 LevelAt(s32 row, s32 column)
{
    return (D_800DE660 + row) * 2 + column;
}

/* The next three were macros in the original: the compiler moves nothing across their loops. */
#define RESET_COLOR()                                                                              \
    do {                                                                                           \
        D_800DE994 = 0;                                                                            \
    } while (0)

/* Breaks a text at a space, and draws the second word 12 lines further down. */
#define DRAW_TWO_LINES(text, space, x, y)                                                          \
    do {                                                                                           \
        y -= 12;                                                                                   \
        *(space) = 0;                                                                              \
        func_80037384(POSITION(x, y), (s32)(text), 9, (s32)D_8011BF38);                            \
        y += 12;                                                                                   \
        *(space) = ' ';                                                                            \
        func_80037384(POSITION(x, y), (s32)((space) + 1), 9, (s32)D_8011BF38);                     \
    } while (0)

/* `space` is a variable of the caller: func_8007FEC4 has the level in it before. */
#define DRAW_NAME(name, x, y, space)                                                               \
    do {                                                                                           \
        space = (s32)strchr(name, ' ');                                                            \
        if (space != 0) {                                                                          \
            DRAW_TWO_LINES(name, (char *)space, x, y);                                             \
        } else {                                                                                   \
            func_80037384(POSITION(x, y), (s32)(name), 9, (s32)D_8011BF38);                        \
        }                                                                                          \
    } while (0)

/* Draws the menu: 1 is the choice of players, 2 the levels of a war, 3 the options, 4 the maps. */
void func_8007FEC4(void)
{
    s32 names[2];
    s32 image;
    s32 pulse;
    s32 shade;
    s32 menu;
    s32 x;
    s32 y;
    s32 i;
    s32 j;
    s32 frame;
    char *text;
    s32 count;

    if (D_800DE9A8 != 0) {
        func_8009978C(D_800DE9A8);
    } else {
        func_800394C8(NULL, 0, -1, -1, NULL);
        func_80098E50(func_80038CA0(&D_800DE988->unkA8), func_80038CA0(&D_800DE988->unkB0));
    }
    if (D_800DE648 == 1) {
        pulse = D_800DE694 % 400;
        D_800DE694 += 15;
        if (pulse > 200) {
            pulse = 400 - pulse;
        }
        shade = pulse + 48;
        menu = 1;
        if (D_800DE8C0 != 0) {
            func_800986F0(POSITION(304, 200), (s32) "All players", 2, (s32)D_8011BF38);
        }
        if (D_800DE99C != 0) {
            func_800986F0(POSITION(304, 210), (s32) "All levels", 2, (s32)D_8011BF38);
        }
        if (D_800DE668 == 0 || D_800DE668 == 2 || D_800DE668 == 6) {
            GET_PICTURE(D_8011CDD8[menu], 20, &image);
            func_80098270(POSITION(47, 73), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(D_8011CDD8[menu], 21, &image);
                func_80098270(POSITION(47, 94), 0, image, 0);
            }
            text = (char *)func_800609E8(0);
        } else if (D_800DE668 == 1 || D_800DE668 == 3 || D_800DE668 == 5) {
            GET_PICTURE(D_8011CDD8[menu], 22, &image);
            func_80098270(POSITION(47, 73), 0, image, 0);
            if (g_flags2 & 0x4000) {
                GET_PICTURE(D_8011CDD8[menu], 23, &image);
                func_80098270(POSITION(47, 94), 0, image, 0);
            }
            text = (char *)func_800609E8(1);
        } else {
            GET_PICTURE(D_8011CDD8[menu], 17, &image);
            func_80098270(POSITION(52, 72), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(D_8011CDD8[menu], 18, &image);
                func_80098270(POSITION(119, 87), 0, image, 0);
            }
            if (g_flags2 & 0x4000) {
                GET_PICTURE(D_8011CDD8[menu], 19, &image);
                func_80098270(POSITION(44, 87), 0, image, 0);
            }
            text = D_800DE698;
        }
        func_80060A04(D_800C9FA4.unk01[1], names);
        D_800DE994 = 0x80803C3C;
        func_800986F0(POSITION(88, 60), (s32)text, 9, (s32)D_8011BF38);
        func_800986F0(POSITION(88, 122), names[0], 9, (s32)D_8011BF38);
        D_800DE994 = 0;
        if (D_800DE668 == 1 || D_800DE668 == 2 || D_800DE668 == 8) {
            GET_PICTURE(D_8011CDD8[menu], 27, &image);
            func_80098270(POSITION(190, 73), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(D_8011CDD8[menu], 28, &image);
                func_80098270(POSITION(190, 94), 0, image, 0);
            }
            text = (char *)func_800609E8(0);
        } else if (D_800DE668 == 0 || D_800DE668 == 3 || D_800DE668 == 7) {
            GET_PICTURE(D_8011CDD8[menu], 29, &image);
            func_80098270(POSITION(190, 73), 0, image, 0);
            if (g_flags2 & 0x4000) {
                GET_PICTURE(D_8011CDD8[menu], 30, &image);
                func_80098270(POSITION(190, 94), 0, image, 0);
            }
            text = (char *)func_800609E8(1);
        } else {
            GET_PICTURE(D_8011CDD8[menu], 24, &image);
            func_80098270(POSITION(194, 72), 0, image, 0);
            if (g_flags2 & 0x2000) {
                GET_PICTURE(D_8011CDD8[menu], 25, &image);
                func_80098270(POSITION(187, 87), 0, image, 0);
            }
            if (g_flags2 & 0x4000) {
                GET_PICTURE(D_8011CDD8[menu], 26, &image);
                func_80098270(POSITION(262, 87), 0, image, 0);
            }
            text = D_800DE698;
        }
        D_800DE994 = 0x803C3C80;
        func_800986F0(POSITION(232, 60), (s32)text, 9, (s32)D_8011BF38);
        func_800986F0(POSITION(232, 122), names[1], 9, (s32)D_8011BF38);
        D_800DE994 = 0;
        for (i = 0; i < 3; i++) {
            j = i * 2 + 11; /* the picture of the line */

            y = i * 20 + 146;
            x = 104;
            if (i == 2) {
                x += 2;
                y -= 2;
            }
            if (D_800DE640 == i) {
                D_800DE994 = GREY(shade);
                GET_PICTURE(D_8011CDD8[menu], j + 1, &image);
                func_80098270(POSITION(x, y), 0, image, 2);
                D_800DE994 = 0;
                GET_PICTURE(D_8011CDD8[menu], j, &image);
                func_80098270(POSITION(x, y), 0, image, 2);
            }
        }
        if (D_800DE9A0 >= 2) {
            func_8007FD24(1);
            func_8007FB5C(1);
        }
    } else if (D_800DE648 == 3) {
        pulse = D_800DE694 % 400;
        D_800DE694 += 15;
        if (pulse > 200) {
            pulse = 400 - pulse;
        }
        shade = pulse + 48;
        menu = 3;
        if (D_800DE640 == 4) {
            D_800DE994 = GREY(shade);
            GET_PICTURE(D_8011CDD8[menu], 2, &image);
            func_80098270(POSITION(102, 178), 0, image, 2);
            D_800DE994 = 0;
            GET_PICTURE(D_8011CDD8[menu], 1, &image);
            func_80098270(POSITION(102, 178), 0, image, 2);
        }
        GET_PICTURE(D_8011CDD8[menu], 3, &image);
        x = 179;
        y = 65;
        count = (s16)(D_800C9FA4.unk0C / 455);
        for (i = 0; i < count; i++, x += 10) {
            func_80098270(POSITION(x, y), 0, image, 0);
        }
        x = 179;
        y = 83;
        count = (s16)(D_800C9FA4.musicVolume / 455);
        for (i = 0; i < count; i++, x += 10) {
            func_80098270(POSITION(x, y), 0, image, 0);
        }
        frame = 5;
        if (D_800C9FA4.mono) {
            frame = 4;
        }
        GET_PICTURE(D_8011CDD8[menu], frame, &image);
        func_80098270(POSITION(194, 102), 0, image, 0);
        if (D_800DE9A0 >= 2) {
            func_8007FD24(3);
            func_8007FB5C(3);
        }
    } else if (D_800DE648 == 2) {
        char title[40];

        pulse = D_800DE694 % 400;
        D_800DE694 += 15;
        if (pulse > 200) {
            pulse = 400 - pulse;
        }
        shade = pulse + 48;
        menu = 2;
        if (D_800DE9B8 != 0) {
            func_800986F0(POSITION(304, 200), (s32) "All maps", 2, (s32)D_8011BF38);
        } else if (D_800C9FA4.levels[D_800C9FA4.unk03] < D_800DE658 - 1) {
            D_800DE994 = 0x80202080;
        }
        frame = D_800DE658 * 3;
        x = 51;
        GET_PICTURE(D_8011CDD8[menu], frame, &image);
        func_80098270(POSITION(x, 67), 0, image, 0);
        x += PICTURE_WIDTH((Picture *)image);
        GET_PICTURE(D_8011CDD8[menu], frame + 1, &image);
        func_80098270(POSITION(x, 54), 0, image, 0);
        x += PICTURE_WIDTH((Picture *)image);
        GET_PICTURE(D_8011CDD8[menu], frame + 2, &image);
        func_80098270(POSITION(x, 67), 0, image, 0);
        D_800DE994 = 0;
        sprintf(title, D_800DE69C, D_800DE658 + 1, func_80038504(D_800DE658 + 200));
        func_80037384(POSITION(160, 90), (s32)title, 9, (s32)D_8011BF38);
        func_80060A04(D_800C9FA4.unk03, names);
        y = 67;
        if (D_800C9FA4.levels[1] >= D_800DE658) {
            GET_PICTURE(D_8011CDD8[menu], 36, &image);
            func_80098270(POSITION(52, 68), 0, image, 0);
        }
        if (D_800C9FA4.levels[2] >= D_800DE658) {
            GET_PICTURE(D_8011CDD8[menu], 37, &image);
            func_80098270(POSITION(52, 89), 0, image, 0);
        }
        if (D_800C9FA4.levels[3] >= D_800DE658) {
            GET_PICTURE(D_8011CDD8[menu], 38, &image);
            func_80098270(POSITION(59, 80), 0, image, 0);
        }
        text = (char *)func_800609E8(0);
        D_800DE994 = 0x80803C3C;
        func_800986F0(POSITION(88, 56), (s32)text, 9, (s32)D_8011BF38);
        func_800986F0(POSITION(88, 114), names[0], 9, (s32)D_8011BF38);
        D_800DE994 = 0;
        if (D_800C9FA4.levels[4] >= D_800DE658) {
            GET_PICTURE(D_8011CDD8[menu], 39, &image);
            func_80098270(POSITION(251, 68), 0, image, 0);
        }
        if (D_800C9FA4.levels[5] >= D_800DE658) {
            GET_PICTURE(D_8011CDD8[menu], 40, &image);
            func_80098270(POSITION(251, 89), 0, image, 0);
        }
        if (D_800C9FA4.levels[6] >= D_800DE658) {
            GET_PICTURE(D_8011CDD8[menu], 41, &image);
            func_80098270(POSITION(238, 80), 0, image, 0);
        }
        text = (char *)func_800609E8(1);
        D_800DE994 = 0x803C3C80;
        func_800986F0(POSITION(232, 56), (s32)text, 9, (s32)D_8011BF38);
        func_800986F0(POSITION(232, 114), names[1], 9, (s32)D_8011BF38);
        D_800DE994 = 0;
        if (D_800DE65C != 0) {
            char *lines[4] = {
                "To play this War against the AI,",
                "you must first complete all",
                "previous Wars at the current",
                "or higher difficulty setting.",
            };

            func_80098B2C(POSITION(20, 134), POSITION(280, 72), 0x31000, 0x808080);
            func_80098C78(POSITION(24, 138), POSITION(272, 64), 0x202080);
            y = 145;
            for (i = 0; i < 4U; i++, y += 14) {
                func_80037384(POSITION(160, y), (s32)lines[i], 9, (s32)D_8011BF38);
            }
            return;
        }
        i = D_800DE640;
        frame = i + 42;
        switch (i) {
        case 0:
            x = 102;
            y = 132;
            break;
        case 1:
            x = 104;
            y = 149;
            break;
        case 2:
            x = 104;
            y = 163;
            break;
        case 3:
            x = 104;
            y = 180;
            break;
        }
        D_800DE994 = GREY(shade);
        GET_PICTURE(D_8011CDD8[menu], frame + 4, &image);
        if (i == 0) {
            func_80098270(POSITION(x + 13, y - 2), 0, image, 2);
        } else if (i == 1) {
            func_80098270(POSITION(x + 1, y - 2), 0, image, 2);
        } else {
            func_80098270(POSITION(x, y), 0, image, 2);
        }
        D_800DE994 = 0;
        GET_PICTURE(D_8011CDD8[menu], frame, &image);
        func_80098270(POSITION(x, y), 0, image, 2);
        if (D_800DE9A0 >= 2) {
            func_8007FD24(2);
            func_8007FB5C(2);
        }
    } else if (D_800DE648 == 4) {
        s32 cursorRow;
        s32 cursorColumn;

        if (D_800DE6A4 == -1) {
            D_800DE6A4 = func_8008B52C(-1);
            D_800DE6A3 = func_8008B52C(D_800DE6A4);
        }
        if (D_800DE6A5 == -1) {
            D_800DE6A5 = func_8008B52C(-1);
        }
        pulse = D_800DE694 % 120;
        D_800DE694 += 3;
        if (pulse > 60) {
            pulse = 120 - pulse;
        }
        shade = pulse + 98;
        menu = 4;
        cursorRow = D_800DE640 / 2;
        cursorColumn = D_800DE640 % 2;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 2; j++) {
                s32 step;

                x = i * 110 + 55;
                frame = LevelAt(i - 1, j);
                /* 79 to a row. The product is taken apart like this in the original too. */
                step = j;
                step = step * 4 + j;
                y = j * 84 - step + 55;
                if (frame >= D_800DE8B8) {
                    continue;
                }
                if (cursorRow == i + D_800DE660 - 1 && cursorColumn == j) {
                    D_800DE994 = GREY(shade);
                }
                if (frame == 0) {
                    if (D_800DE6A6[0] < 30) {
                        s32 level = (30 - D_800DE6A6[0]) * 127 / 30;

                        GET_PICTURE(D_8011CDD8[4], D_800DE6A3, &image);
                        D_800DE994 = GREY(level);
                        func_80098270(POSITION(x, y), 0, image, 2);
                        level = 127 - level;
                        D_800DE994 = GREY(level);
                    }
                    GET_PICTURE(D_8011CDD8[4], D_800DE6A4, &image);
                    func_80098270(POSITION(x, y), 0, image, 2);
                    if (++D_800DE6A6[0] == 60) {
                        D_800DE6A6[0] = 0;
                        D_800DE6A3 = D_800DE6A4;
                        D_800DE6A4 = func_8008B52C(D_800DE6A4);
                    }
                } else {
                    if (frame == 1) {
                        GET_PICTURE(D_8011CDD8[4], D_800DE6A5, &image);
                        if (++D_800DE6A6[1] == 3) {
                            D_800DE6A6[1] = 0;
                            D_800DE6A5 = func_8008B52C(D_800DE6A5);
                        }
                    } else {
                        if (frame == 16 && D_800DE8B8 == 17 && (g_flags2 & 0x10000)) {
                            frame = 17;
                        }
                        GET_PICTURE(D_8011CDD8[4], frame - 2, &image);
                    }
                    func_80098270(POSITION(x, y), 0, image, 0);
                }
                RESET_COLOR();
                if (cursorRow == i + D_800DE660 - 1) {
                    y += 62;
                    if (cursorColumn == j) {
                        char *name;
                        s32 left = x + 48;

                        if (frame == 0) {
                            name = "Cycle Levels";
                        } else if (frame == 1) {
                            name = "Random Level";
                        } else {
                            name = (char *)func_80038504(frame - 2);
                        }
                        DRAW_NAME(name, left, y, frame);
                    }
                }
            }
        }
        GET_PICTURE(D_8011CDD8[menu], 18, &image);
        func_80098270(POSITION(54, 67), 0, image, 0);
        func_80098270(POSITION(55, 146), 0, image, 0);
        GET_PICTURE(D_8011CDD8[menu], 19, &image);
        func_80098270(POSITION(261, 67), 0, image, 0);
        func_80098270(POSITION(262, 146), 0, image, 0);
        x = 54;
        y = 54;
        frame = 20;
        for (i = 0; i < 2; i++) {
            if (cursorRow == D_800DE660 - 1 && cursorColumn == i) {
                D_800DE994 = GREY(shade);
            }
            GET_PICTURE(D_8011CDD8[menu], frame, &image);
            func_80098270(POSITION(x, y), 0, image, 0);
            D_800DE994 = 0;
            y += 79;
        }
        x = 164;
        y = 54;
        frame = 21;
        for (i = 0; i < 2; i++) {
            if (cursorRow == D_800DE660 && cursorColumn == i) {
                D_800DE994 = GREY(shade);
            }
            GET_PICTURE(D_8011CDD8[menu], frame, &image);
            func_80098270(POSITION(x, y), 0, image, 0);
            D_800DE994 = 0;
            y += 79;
        }
        if (D_800DE660 >= 2) {
            D_800DE994 = GREY(shade);
            GET_PICTURE(D_8011CDD8[menu], 23, &image);
            func_80098270(POSITION(19, 121), 0, image, 2);
            D_800DE994 = 0;
            GET_PICTURE(D_8011CDD8[menu], 22, &image);
            func_80098270(POSITION(19, 121), 0, image, 2);
        }
        if (D_800DE660 < (D_800DE8B8 - 1) / 2) {
            D_800DE994 = GREY(shade);
            GET_PICTURE(D_8011CDD8[menu], 25, &image);
            func_80098270(POSITION(284, 121), 0, image, 2);
            D_800DE994 = 0;
            GET_PICTURE(D_8011CDD8[menu], 24, &image);
            func_80098270(POSITION(284, 121), 0, image, 2);
        }
    }
}

/* Sets the screen up: the view, the two warriors on show and the callbacks. */
/* Puts one of the two warriors on show, `offset` away from where the camera looks. */
static __inline__ Object *ShowModel(s32 index, Object *type, s32 x, s32 y, s32 z)
{
    Object *model = func_800518CC(type);

    if (model == NULL) {
        return NULL;
    }
    model->position = D_80124764[0].view.to;
    x += model->position.x;
    y += model->position.y;
    z += model->position.z;
    model->position.x = x;
    model->position.y = y;
    model->position.z = z;
    model->lastPosition = model->position;
    model->heading = 0;
    model->unk74 = model->unk76 = model->unk78 = model->unk7A = 0x180;
    model->unkB8 = 0;
    func_8009ED08(&model->rotation, 0, model->heading);
    model->flags |= 0x500;
    model->unk90 = -1;
    D_800DE7D8[index] = model;
    return model;
}

void func_80081688(void)
{
    Object *model;
    s32 i;

    for (i = 0; i < 2; i++) {
        D_800DE7D8[i] = NULL;
    }
    func_8003427C();
    D_800DE988->unkA0.vx = 0x100;
    D_800DE988->unkA0.vy = 0x100;
    D_800DE988->unkA0.vz = 0x100;
    func_80038E54();
    D_800DE988->unk52 |= 1;
    func_80098F48((u8 *)&D_80124764[0].view, 0, sizeof(View));
    D_80124818 = 0x7FFFF000;
    func_8005F01C(D_80124764, func_8005F124(D_80124764));
    ShowModel(0, D_800DE7D0[0], 0, 0x5000, 0);
    model = ShowModel(1, D_800DE7D0[1], 0, 0, -0x800);
    model->nodeFlags |= 1;
    D_800DE7E8 = model;
    D_800DE988->unkA8.r = 2;
    D_800DE988->unkA8.g = 0;
    D_800DE988->unkA8.b = 0x2A;
    D_800DE988->unkB0.r = 0x4B;
    D_800DE988->unkB0.g = 0x2A;
    D_800DE988->unkB0.b = 7;
    D_800DE638 = 1;
    D_800DE8FC = -1;
    D_80124834 = func_8007FEC4;
    D_80124830 = func_80081B7C;
    func_80031210(0);
    D_8011DFC0 = 0;
    D_8011DFC4 = 0;
    g_flags = (g_flags | 0x10) & ~0x7000;
    func_8005E9FC(&D_800DE7EC, 7, 0x70000, 0x7F003F);
}

void func_8008199C(void)
{
    if (D_800DE9A0 == 2) {
        D_800DE9A0 = 3;
        D_800DE7E8->flags |= 0x400000;
    }
}

/* Picks the frame of an animated picture on this screen, or the brightness of a menu line. */
s32 func_800819D0(s32 frame, s32 kind, s32 speed, BankImage *image)
{
    s32 result = frame;

    if (kind == 2 || kind == 3 || kind == 4) {
        if (D_800DE974 == 0 || D_800DE654 != 0) {
            return 0;
        }
        if (kind == 2) {
            result = D_800DE640 == 0;
        } else if (kind == 3) {
            result = D_800DE640 == 1;
        } else if (kind == 4) {
            result = D_800DE640 == 2;
        } else {
            return result;
        }
        if (result == 1) {
            image->red = image->green = image->blue = func_8005EA70(&D_800DE7EC);
        } else {
            image->red = image->green = image->blue = 0x7F;
        }
    } else if (kind == 0x10) {
        if (D_800DE8FC == 7 && D_800DE8C8 >= 0) {
            D_800DE8C8++;
            result = FixedMul(D_800DE8C8, speed, 16);
            if (result == 15) {
                D_800DE8C8 = -1;
            }
        } else {
            result = 0;
        }
    } else if (kind == 0xF) {
        if (D_800DE974 != 0) {
            result = 14;
        } else if (D_800DE910 < 0) {
            result = 0;
        } else {
            D_800DE910++;
            result = FixedMul(D_800DE910, speed, 16);
            if (result == 14) {
                D_800DE974 = 1;
                D_800DE910--;
            }
        }
    }
    return result;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8007EC44", func_80081B7C);
#else
/* What is left: one word. The original leaves a nop in the delay slot of the branch that skips
 * screen 3; here the compiler fills it with the constant 2 of the next test. Tried 40 orders,
 * types and loop macros. */
/* Draws which buttons do something on this screen. */
void func_80081B7C(void)
{
    s32 grey;
    s32 x;

    if (D_800DE648 == 1) {
        grey = D_800DE640 != 2;
    } else if (D_800DE648 == 3) {
        grey = !(D_800DE640 == 3 || D_800DE640 == 4);
    } else if (D_800DE648 == 2) {
        if (D_800DE65C != 0) {
            func_8003814C(0x78);
            return;
        }
        grey = !(D_800DE640 == 2 || D_800DE640 == 3);
    } else {
        grey = 0;
        if (D_800DE648 != 4 && (D_800DE974 == 0 || D_800DE654 != 0)) {
            return;
        }
    }
    if (grey == 0) {
        x = func_80037EBC(0x62);
    } else {
        x = func_80037AD8(0x58);
    }
    func_80037848(x + 8);
}
#endif

/* The buttons that a player has just pressed, as read for the fight. */
#define PRESSED_NOW(player) (D_800DDD00[player] & ~D_800DDD08[player])

/* Draws the message box, and closes it on a button. The pad moves between the two answers. */
void func_80081C60(void)
{
    s32 x;
    s32 y;
    s32 i;
    s32 shade;

    if (!(g_flags & 0x20000000) && !(g_flags2 & 2)) {
        return;
    }
    if (D_800E09A8.source == NULL) {
        if (D_800E09A8.answer != NULL) {
            *D_800E09A8.answer = D_800E09A8.choice;
        }
        g_flags &= ~0x20000000;
        g_flags2 &= ~2;
        return;
    }
    if (g_time > D_800E09A8.openTime) {
        if (g_flags & 0x20000000) {
            s32 pressed = PRESSED_NOW(D_800E09A8.player);

            if ((pressed & 0x9F0) && (D_800E09A8.kind != 2 || (pressed & PAD_CROSS))) {
                D_800E09A8.source = NULL;
                return;
            }
        } else if (D_800E09A8.openTime + 60 < g_time ||
                   (PRESSED_NOW(D_800E09A8.player) & ~0x800)) {
            D_800E09A8.source = NULL;
            return;
        }
    }
    x = D_800E09A8.x;
    y = D_800E09A8.y;
    x -= 2;
    y -= 2;
    func_80098B2C(POSITION(x, y),
                  POSITION((u16)(D_800E09A8.width + 4), D_800E09A8.height + 4), 0x1000, 0);
    x++;
    y++;
    func_80098B2C(POSITION(x, y),
                  POSITION((u16)(D_800E09A8.width + 2), D_800E09A8.height + 2), 0x1000,
                  D_800E09A8.player == 0 ? 0x803C3C : 0x3C3C80);
    x++;
    y++;
    func_80098B2C(POSITION(x, y), POSITION(D_800E09A8.width, D_800E09A8.height), 0x1000, 0);
    x += D_800E09A8.width >> 1;
    y += D_800E09A8.lineHeight >> 1;
    if (D_800E09A8.player == 0) {
        D_800DE994 = 0x80803C3C;
    } else {
        D_800DE994 = 0x803C3C80;
    }
    if (D_800E09A8.kind == 2) {
        if (PRESSED_NOW(D_800E09A8.player) & (PAD_UP | PAD_DOWN)) {
            func_8005CBDC(D_800DE8E4, 0);
            D_800E09A8.choice = 1 - D_800E09A8.choice;
        }
        for (i = 0; i < D_800E09A8.lineCount - 2; i++) {
            func_800986F0(POSITION(x, y), (s32)D_800E09A8.lines[i], 9, (s32)D_8011BF48);
            y += D_800E09A8.lineHeight;
        }
        D_800DE994 = 0;
        shade = func_8005EA70(&D_800E09A8.pulse);
        if (D_800E09A8.choice == 0) {
            D_800DE994 = GREY(shade);
        } else {
            D_800DE994 = 0x80404040;
        }
        func_800986F0(POSITION(x, y), (s32)D_800E09A8.lines[i], 9, (s32)D_8011BF48);
        i++;
        y += D_800E09A8.lineHeight;
        if (D_800E09A8.choice == 1) {
            D_800DE994 = GREY(shade);
        } else {
            D_800DE994 = 0x80404040;
        }
        func_800986F0(POSITION(x, y), (s32)D_800E09A8.lines[i], 9, (s32)D_8011BF48);
        D_800DE994 = 0;
        func_80037EBC(0x7C);
    } else {
        for (i = 0; i < D_800E09A8.lineCount; i++) {
            func_800986F0(POSITION(x, y), (s32)D_800E09A8.lines[i], 9, (s32)D_8011BF48);
            y += D_800E09A8.lineHeight;
        }
        D_800DE994 = 0;
    }
}
