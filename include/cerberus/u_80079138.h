#ifndef U_80079138_H
#define U_80079138_H

#include "strategy.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_8005E2E4.h"
#include "u_8009A3DC.h"

extern Vec3 D_800E08EC;

/* The answer to event 0 of a power: what it does, with a number in the high half. */
enum {
    POWER_CHECK, /* can it be used there? */
    POWER_USE,
    POWER_SHOW /* 1 when it has been shown */
};

/* The special power of a character in strategy mode. */
typedef struct {
    s8 target; /* 1 an opponent, 2 one's own piece, 3 an empty cell */
    s32 (*handler)(s32 event, MapPos *pos);
} Power;

/* The power that is being used. */
typedef struct {
    s8 index; /* which of the three that a character has */
    s8 unit;
    s8 unk02;
    s8 step;
    s8 unk04;
    s16 text; /* the message that says what happened, or why it can't be used. NO_TEXT for none */
    s16 frame;
    u8 unk0A[6];
    s32 side;
    MapPos pos; /* of the unit */
    Power *power;
    PieceInfo *info;
    PowerCost *cost;
} PowerUse;

#define NO_TEXT 10000

#define SET_POWER_TEXT(number)                                                \
    do {                                                                      \
        D_800E090C.text = (number);                                           \
    } while (0)

/* The power can't be used on this cell, and the text says why. */
#define REFUSE_POWER(number)                                                  \
    do {                                                                      \
        D_800DE914 = 0;                                                       \
        D_800E090C.text = (number);                                           \
    } while (0)

/* What a slot of the memory card has in it. */
typedef struct {
    s16 unk00; /* -1 for nothing */
    s16 round;
    s16 unk04;
} SaveLabel;

/* The clock of an animation that shows a power. */
typedef struct {
    s16 time; /* -1 before it starts */
    Vec3 position;
} PowerClock;

/* The results at the end of a match. They come in one after another. */
typedef struct {
    char *titles[3];
    s16 starts[3]; /* when each one comes in, in frames */
    s16 largest[3];
    s32 totals[2][3];
    u16 step; /* added to time each frame: a button makes it faster */
    u16 time;
    s16 score; /* 300 at most */
    PingPong pulse; /* the colour of the last line */
} Results;

/* A piece that a side has at the start. */
typedef struct {
    s16 character; /* 1 more than that, 0 for none */
    MapPos pos;
} SetupPiece;

/* A match that a map file sets up. There is one for each kind of match (func_8003B394). */
typedef struct {
    struct {
        s32 unk00;
        MapPos pos;
    } sources[TEAM_UNITS];
    struct {
        SetupPiece pieces[10];
        MapPos home; /* x is -1 when the side has none */
        s32 characters; /* a bit for each one that the side can place */
        s32 aur; /* to start with */
    } sides[2];
} MapSetup;

extern Results D_800C91B0;
extern MapSetup *D_800DE990;
extern MusicHandle D_800E08F8;
extern char D_800DDE58[]; /* "%d/%d" */
extern char D_800DDE60[]; /* "%d" */
extern char D_800DDE64[]; /* "PYRRHIC" */
extern char D_800DDE6C[]; /* "SHODDY" */
extern char D_800DDE74[]; /* "MEAGER" */
extern char D_800DDE7C[]; /* "AUGUST" */
extern char D_800DDE84[]; /* "SUPERB" */
extern char D_800DDE8C[]; /* "EXALTED" */
extern Power D_800C96F0[][3]; /* by character */
extern PowerUse D_800E090C;
extern PowerClock D_8011DFB0;
extern s32 D_800C91F0[][20]; /* by character and number */
extern MapPos D_800DE924;

void func_80079138(s32 side);
s8 func_80079224(MapPos *pos, s32 side);
Vec3 *func_80079284(s32 side);
s32 func_80079318(MapPos *pos, s32 side, s32 character);
s8 func_8007992C(s32 side);
void func_80079D40(SavedMatch *slots, s32 index);
void func_80079E78(SaveLabel *labels, SavedMatch *slots);
s32 func_80079F08(s32 side);
void func_8007ACEC(ViewGoal *goal);
s8 func_8007B420(s32 side);
void func_8007B608(MapPos *pos, s32 amount, s32 around);
s32 func_8007B8B0(MapPos *pos);
s32 func_8007BB18(s32 event, MapPos *pos);
s32 func_8007C440(s32 event, MapPos *pos);
s32 func_8007C54C(s32 event, MapPos *pos);
s32 func_8007C740(s32 event, MapPos *pos);
s32 func_8007C858(s32 event, MapPos *pos);
s32 func_8007DB6C(s32 event, MapPos *pos);
s32 func_8007DD14(MapPos *from, MapPos *to, s32 range);
PowerCost *func_8007DE2C(s32 side, TeamUnit *unit);
s8 func_8007DEF4(MapPos *pos);
s32 func_8007E144(MapPos *pos, s32 *cost);

/* The use of a power, step by step. */
extern s8 D_800DE7C4;
extern TeamUnit *D_800DE98C;
extern char D_800DE62C[]; /* the format of the cost */
extern s32 D_800C983C[];  /* by Power.target: the text that says what to choose */
extern char D_800E0930[];
extern MapPos g_cursorCell; /* where the power is used */

s32 func_8007E290(s32 step);
s32 func_8007E9D8(s32 arg);
s32 func_8007E9B0(s32 *out);
s32 func_8007EBAC(s32 player);
void func_8007EBD4(s32 index);
void func_8007EC0C(s32 index);

/* Functions of other areas that no header declares yet. */
void func_80031220(View *view, s32 time);
void func_8003BCD0(s32 side);
void func_8003DF18(TeamUnit *unit, s32 side, s32 index, s8 taken);
Object *func_800449C8(Object *object, Object *owner, WeaponSlot *slot);

#endif
