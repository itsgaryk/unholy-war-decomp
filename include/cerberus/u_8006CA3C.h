#ifndef U_8006CA3C_H
#define U_8006CA3C_H

#include "types.h"
#include "strategy.h"

/* What a button does at the moment. */
typedef struct {
    s16 icon; /* index into g_fontSheets, NO_ICON or END_OF_HINTS */
    s16 enabled;
    char *text;
} ButtonHint;

#define NO_ICON -2
#define END_OF_HINTS -1

/* The screen where a side picks the next piece to place: a count up to 20 while the panel comes in,
 * then the character shown for each side. */
extern s8 g_summonPick[];
extern Object *g_summonModel[]; /* the model of that character */
extern s8 g_hudFlashFrames;
extern s8 g_hudFadeFrames; /* frames until DrawMarkedPiecesHud has faded in or out */
extern char D_800DDDC8[];
extern char D_800DDDD0[];
extern char D_800DDDD8[];
extern char D_800DDDE0[];
extern char D_800DDDE4[];
extern char D_800DDDEC[];
extern char D_800DDDF4[];
extern char D_800DDDFC[];
extern char D_800DDE04[];
extern char D_800DDE0C[];
extern char D_800DDE14[];
extern char D_800DDE1C[];
extern char D_800DDE24[];
extern char D_800DDE2C[];
extern char D_800DDE34[];
extern char D_800DDE3C[];
extern char D_800DDE44[];

/* The next piece after current that can still do something: NO_UNIT if there is none, -1 if it is a
 * new piece's turn. */
static __inline__ s32 FindNextUnit(Team *team, s32 current, s32 done, s8 canPlace)
{
    s32 i;
    s32 count;
    TeamUnit *unit;

    if (current == NO_UNIT) {
        i = 0;
    } else {
        i = current + 1;
    }
    for (count = 0, unit = &team->units[i]; count < TEAM_UNITS; count++, i++, unit++) {
        if (i == NO_UNIT) {
            if (canPlace) {
                return -1;
            }
            i = 0;
            unit = team->units;
        }
        if (unit->health > 0) {
            s32 bit = 1 << i;

            if (!(done & bit)) {
                return i;
            }
        }
    }
    return NO_UNIT;
}

void DrawSummonPanel(s32 side, Team *team);
void UpdateSummonPick(s32 side, Team *team);
void DrawScenarioTip(void);
void StartWarriorAction(void);
s8 MoveInsaneUnit(Team *team, PieceInfo **info);
void RetireUnit(s32 side, s32 index);

/* Functions of other areas that no header declares yet. */
void MarkGroundCells(void);

#endif
