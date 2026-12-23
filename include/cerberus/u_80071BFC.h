#ifndef U_80071BFC_H
#define U_80071BFC_H

#include "strategy.h"
#include "computer.h"
#include "u_80040028.h"
#include "u_80083BBC.h"
#include "u_8009D0BC.h"

/* WarriorData.unk4C0 of the character of func_800758C0. */
typedef struct {
    Chase chase;
    u8 state;
    u8 unk2D[7];
    Weapon *weapon;
} Diver;

/* True when the opponent is near enough for the character with a Diver. */
#define IS_DIVE_NEAR(data, own)                                                                    \
    ((data)->unk3FC <= 0x14000 || ((data)->mover.unk0A != 0 && D_800C9FA4.unk00 == 2) ||           \
     (own)->state == 2)

/* The same for the character of func_8007357C, who can leap up and come down on the others. */
typedef struct {
    Chase chase;
    s8 state; /* up to 4 during a leap, 6 on the ground? */
    s8 time;
    s16 tilt;
    s32 height; /* that the camera looks at, above the place of the leap */
} Leaper;

extern SheetRef D_8011CC6C[42]; /* four for each side first */

s32 func_80071BFC(void);
s32 func_80071C48(Object *object, WarriorData *data);
s32 func_800728D4(Object *object, s32 event, void *arg);
s32 func_8007357C(Object *object, WarriorData *data);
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

#endif
