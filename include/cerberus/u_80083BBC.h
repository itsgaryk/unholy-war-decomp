#ifndef U_80083BBC_H
#define U_80083BBC_H

#include "object.h"
#include "strategy.h"
#include "image_sheets.h"
#include "u_800634F0.h"
#include "message_screens.h"

/* WarriorData.unk4C0 of the character that can dive into the ground (ThinkBurrower). */
typedef struct {
    Chase chase;
    u8 timer; /* frames left of fading out or in */
    u8 hidden;
    u8 unk2E[2];
    Vec3 target;
    u8 unk3C[0x28];
    Vec3 unk64;
    u8 unk70[0x24];
    s32 unk94;
    u8 unk98[0x2A];
    u8 unkC2;
} Burrow;

/* The same for the character of HandleBarrierMakerEvent. */
typedef struct {
    Chase chase;
    NodeList others;
} NodeLists;

/* WarriorData.unk4C0 of the character that swallows others (ThinkSwallower)? */
typedef struct {
    Chase chase;
    NodeList others;
    u8 state;
    u8 swallowCooldown; /* frames until it can swallow again? */
    s16 soundTimer; /* frames until the next sound and effect while it holds one */
    s32 drainSpeed; /* how fast Object.unkC2 falls, 12 fraction bits */
    s8 times[2][16]; /* for each button of either side, from 0x8000 down. They count to 0 */
    HitLog log;
    Object *unkB8[1];
} Swallower;

extern void (*D_801246DC[])(); /* what moves the warrior of each side, and then the default */
extern MapPos g_neighbourSteps[6]; /* the steps to the cells around one */

void UpdateSwallower(Object *object); /* Name guessed. */
void MoveSwallower(Object *object);
s32 ThinkSwallower(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleSwallowerEvent(Object *object, s32 event, void *arg);
/* Maddener, Blaster, Overloader and BarrierMaker are named for the special power of the
 * character (g_powers). */
s32 ThinkMaddener(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleMaddenerEvent(Object *object, s32 event, void *arg);
s32 ThinkBarrierMaker(Object *object, WarriorData *data); /* Name guessed. */
s32 HandleBarrierMakerEvent(Object *object, s32 event, void *arg);

/* Functions of other areas that no header declares yet. */
void ProjectOntoFace(Ground *ground, s16 face, Vec3 *position, Vec3 *to);
Ground *MoveOverGround(Object *object, s16 *face);
void SnapToGround(Object *object);
s32 GetCellStanding(s32 side, MapPos *pos);
s32 SimulateCellFights(MapPos *pos, Mover *mover);
void AddPlan(Mover *mover, MapPos *pos, s32 a, s32 b, s32 score);

#endif
