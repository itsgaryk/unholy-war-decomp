#ifndef U_80071BFC_H
#define U_80071BFC_H

#include "strategy.h"
#include "computer.h"
#include "u_8003A648.h"
#include "image_sheets.h"
#include "u_80083BBC.h"
#include "sound_memory.h"

/* WarriorData.unk4C0 of the character of func_800758C0. */
typedef struct {
    Chase chase;
    u8 state; /* DIVER_ */
    u8 unk2D;
    u16 time;  /* frames left of DIVER_FIRING */
    u16 delay; /* frames until the next shot */
    Weapon *weapon; /* taken out of the third slot, so that only func_80075334 fires it */
    SheetRef sheet;
} Diver;

enum {
    DIVER_IDLE,
    DIVER_CHARGING, /* while its animation plays */
    DIVER_FIRING    /* shots come down around the opponent */
};

/* True when the opponent is near enough for the character with a Diver. */
#define IS_DIVE_NEAR(data, own)                                                                    \
    ((data)->opponentDistance <= 0x14000 || ((data)->mover.unk0A != 0 && g_settings.unk00 == 2) ||           \
     (own)->state == 2)

/* The same for the character of func_8007357C, who can leap up and come down on the others. */
typedef struct {
    Chase chase;
    s8 state; /* LEAP_ */
    s8 time;
    s16 tilt;
    s32 height; /* that the camera looks at, above the place of the leap */
    s16 voice;  /* of the sound that plays, -1 for none */
    s16 soundDelay;
    s16 pitch;
    s16 pitchStep;
    s16 volume;
    s16 volumeStep;
    Object *models[2]; /* what stays where the leap began, and the mark on a warrior */
    Object *mark;      /* on the opponent, */
    Object *ownMark;   /* and below the leaper */
    SheetRef sheet;
} Leaper;

enum {
    LEAP_START, /* off the ground */
    LEAP_RISE,
    LEAP_TOP,
    LEAP_AIM,
    LEAP_FALL,
    LEAP_LAND,
    LEAP_NONE
};

extern SheetRef g_hudSheets[42]; /* four for each side first */

s32 func_80071BFC(void);
s32 func_80071C48(Object *object, WarriorData *data);
s32 func_800728D4(Object *object, s32 event, void *arg);
void func_80072B54(Object *object);
s32 func_8007357C(Object *object, WarriorData *data);
void func_80075334(Object *object);
s32 func_800758C0(Object *object, WarriorData *data);
s32 func_80076C70(Object *object, WarriorData *data);
s32 func_80077BC0(Object *object, s32 event, void *arg);
void func_80077E70(TeamUnit *unit, s32 side, s32 index);
void func_80078000(Object *object, s32 side, s32 index);
void func_8007809C(TeamUnit *unit, s32 side, s32 index);
void func_800782DC(void);
s32 func_8007836C(s32 side);
void func_8007845C(s32 side);
void func_8007867C(MapPos *pos, s32 side);
void func_8007871C(void);
void func_800787D0(void);
void func_800788F4(void);
void func_80078AB0(void);
void func_80078B78(void);

/* Functions of other areas that no header declares yet. */
void func_8003DF18(TeamUnit *unit, s32 side, s32 index, s8 taken);
void func_80058194(Object **slots, s32 index);

/* func_800782DC and func_8007871C are these two. BeginTurn has copies of them, so its file may
 * be the same one. */

/* Puts the marker on each cell that gives income, where it is missing. */
static __inline__ void ShowSources(void)
{
    s32 i;

    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *pos = &g_match.state.aurSites[i];

        if (pos->x != -1 && g_aurSiteObjects[i] == NULL) {
            g_aurSiteObjects[i] = func_8003C678(pos, 0);
        }
    }
}

/* The same for the cells with an effect on them. */
static __inline__ void ShowEffects(void)
{
    s32 i;
    CellEffect *effect = g_match.state.effects;

    for (i = 0; i < 20; i++, effect++) {
        if (effect->turns != 0 && g_barrierObjects[i] == NULL) {
            g_barrierObjects[i] = func_8003C678(&effect->pos, effect->side == 5 ? 7 : 8);
        }
    }
}

#endif
