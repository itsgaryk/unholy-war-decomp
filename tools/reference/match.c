/*
 * Follows strategy matches and fights, and can hand the player's side to the computer (--computer-plays),
 * which the game itself does only in its demo fights. A match then plays itself to its end.
 */
#include <stdio.h>

#include "reference.h"
#include "sdk.h"
#include "scratch.h"
#include "strategy.h"
#include "u_800539F8.h"
#include "question.h"
#include "character_select.h"
#include "message_screens.h"

#define COMPUTER_SIDES 0xC /* 4 << side for each side that the computer plays */
#define ON_MAP 0x2
#define FIGHT_OVER 0x200 /* on the map: the match is */
#define FROM_MAP 0x40000 /* a fight that began on the map */
#define IN_MENU 0x8000
#define LOADING 0x10000
#define DEMO 0x8000000

#define FIRST_MAP 200 /* g_levelId of the first map of the strategy mode */

s32 g_computerPlays;

static s32 g_sidesBefore; /* the computer's, before the change */
static s32 g_hasStarted; /* the match on the map is past the phases before its first turn */
static s32 g_wasOn;
static s32 g_wasOver;
static s32 g_fights;
static s32 g_wasFight;

/* Only the original says it, as both sides come here with the same memory. */
static void Say(const char *what, s32 showsTurn)
{
    if (g_isOriginal) {
        printf("tick %u: %s", Reference_GetTick(), what);
        if (showsTurn && (g_flags & (ON_MAP | FROM_MAP))) {
            printf("; turn %u, %d fights", g_match.state.turn, g_fights);
        }
        printf("\n");
    }
}

void Match_ShowEnd(void)
{
    if (g_wasOn) {
        Say("the run ends during it", 1);
    }
}

/* Both processes call this at each meeting, after the comparison, and so make the same change. */
void Match_Update(void)
{
    s32 isOn = ((g_flags & (ON_MAP | FROM_MAP)) != 0 || (g_sideCount != 0 && g_levelId < FIRST_MAP)) &&
               !(g_flags & (DEMO | IN_MENU));
    s32 isFight = isOn && (g_flags & FROM_MAP) != 0;
    s32 isOver = isOn && !isFight && (g_flags & FIGHT_OVER) != 0;

    if ((g_flags & LOADING) || Reference_GetTick() == 0) {
        return;
    }
    if (isFight && !g_wasFight) {
        g_fights++;
    }
    if (isOver && !g_wasOver) {
        Say(g_lastChoiceSide == 0 ? "side 1 has won" : "side 2 has won", 1);
        if (g_sidesBefore != 0) {
            /* The player's controller must work again, for the results */
            g_flags = (g_flags & ~COMPUTER_SIDES) | g_sidesBefore;
            g_sidesBefore = 0;
        }
    } else if (isOn && (!g_wasOn || (g_wasOver && !isOver))) {
        g_fights = 0;
        Say("a match or fight begins", 0);
    }
    /* Not before the first turn, which waits for a player's button. The phase is an old one at first. */
    if (!isOn || isOver) {
        g_hasStarted = 0;
    } else if (g_turn.phase < 0 || !(g_flags & ON_MAP)) {
        g_hasStarted = 1;
    }
    if (g_computerPlays && isOn && !isOver && !isFight && g_hasStarted &&
        (g_turn.phase == 0 || !(g_flags & ON_MAP)) && (g_flags & COMPUTER_SIDES) != 0 &&
        (g_flags & COMPUTER_SIDES) != COMPUTER_SIDES) {
        g_sidesBefore = g_flags & COMPUTER_SIDES;
        g_flags |= COMPUTER_SIDES;
    }
    g_wasOn = isOn;
    g_wasOver = isOver;
    g_wasFight = isFight;
}
