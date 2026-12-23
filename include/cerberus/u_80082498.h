#ifndef U_80082498_H
#define U_80082498_H

#include "object.h"
#include "settings.h"
#include "u_8001D088.h"
#include "u_80040028.h"
#include "u_8005E2E4.h"
#include "character_select.h"
#include "u_8009A3DC.h"

/* The last eight hits of one side, shown as numbers that fly off its health bar? */
typedef struct {
    s8 side;
    u8 unk01;
    s16 x;
    s8 frame;
    u8 unk05;
} HitMark;

typedef struct {
    u8 next;
    u8 used; /* a bit for each of marks */
    s8 unk02;
    s8 unk03;
    HitMark marks[8];
    SheetRef sheets[5]; /* the bar's frame, the pieces that fill it, their end, the marks by side */
} HitLog;

/* The loading screen: which sheet it shows, -1 before it is loaded, and for how many frames. */
typedef struct {
    s8 current;
    s32 time;
    SheetRef sheets[2];
    Object *object; /* turns in front of the second sheet (func_8008310C) */
} LoadingScreen;

/* The buttons that a player has just pressed. */
#define PRESSED(player) (g_padButtons[player] & ~g_lastPadButtons[player])
/* The same, from the buttons as read for the fight. */
#define NEWLY_HELD(player) (g_playerButtons[player] & ~g_lastPlayerButtons[player])

/* Opaque, for g_drawColor. */
#define GREY(level) (((level) & 0xFF) << 16 | ((level) & 0xFF) << 8 | (level) | 0x80000000)
#define PICTURE_WIDTH(picture) \
    (((picture)->flags & 0x1F400) ? (picture)->right - (picture)->left + 1 : (picture)->width)
#define PICTURE_HEIGHT(picture) \
    (((picture)->flags & 0x1F400) ? (picture)->bottom - (picture)->top + 1 : (picture)->height)
/* The same where x can be negative. */
#define POSITION(x, y) (((x) & 0xFFFF) | ((y) << 16))
#define RGB(red, green, blue) (((red) & 0xFF) << 16 | ((green) & 0xFF) << 8 | (blue) | 0x80000000)

extern char *D_800C9DF0[];
extern LoadingScreen D_800C9F84;
extern MusicHandle D_8011B7A4;
extern s16 g_levelId;

s32 func_80082498(s32 index);
void func_80082510(s32 index, s32 kind, s8 *answer);
s32 func_80082598(void);
char *func_800825CC(s32 index);
void func_800825E8(void);
s8 func_80082624(s8 *timers, s32 side);
void func_80082724(HitLog *log, s32 value, s32 step);
void func_800829D8(HitLog *log, s32 side, s32 x);
void func_80082A88(Camera *unused);
void func_80082D90(void);
void func_80083788(void);

/* Functions of other areas that no header declares yet. */
void func_8003517C(Object **objects, s32 count, s32 flags);
void func_800351FC(Object **objects, s32 count);
void func_8005AFEC(s32 colour);
void func_8005B010(void);
void ReadControllers(s32 a);
void DrawImage(s32 xy, s32 a, s32 b, s32 c);
void EndFrame(void);

#endif
