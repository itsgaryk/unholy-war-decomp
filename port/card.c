/*
 * The memory card library. DECOMP-306. Sony's names for these functions are not known, so they keep
 * their addresses. For now there is never a card.
 */
#include "port.h"
#include "sdk.h"
#include "card_menu.h"
#include "card_screens.h"
#include "movie.h"

#define CARD_NONE 1 /* the result of a command when no card is there */

enum { /* the commands, as the callback names them */
    CARD_EXIST = 1,
    CARD_ACCEPT = 2
};

static void (*g_whenDone)(u8 command, u8 result);

/* The library runs in the background and calls the game when a command has ended. Without a card
 * there is nothing to wait for. The callback only stores the answer, which the game looks at in the
 * next frame. */
static void EndCommand(u8 command)
{
    if (g_whenDone != NULL) {
        g_whenDone(command, CARD_NONE);
    }
}

/* The answer to the last command: always the same one, at once. */
s32 func_800C25B8(s32 mode, s32 *command, s32 *result)
{
    PORT_TODO();
    if (command != NULL) {
        *command = 0;
    }
    if (result != NULL) {
        *result = CARD_NONE;
    }
    return 1;
}

void func_800C1470(s32 arg0)
{
    PORT_TODO();
}

void func_800C14BC(void)
{
    PORT_TODO();
}

void func_800C150C(void)
{
    PORT_TODO();
}

s32 func_800C1554(s32 port)
{
    PORT_TODO();
    EndCommand(CARD_EXIST);
    return 0;
}

s32 func_800C1770(s32 port)
{
    PORT_TODO();
    EndCommand(CARD_ACCEPT);
    return 0;
}

s32 func_800C19F8(s32 port, char *file, s32 mode)
{
    PORT_TODO();
    return 0;
}

void func_800C1B28(void)
{
    PORT_TODO();
}

s32 func_800C1B70(void *buffer, s32 offset, s32 size)
{
    PORT_TODO();
    return 0;
}

void func_800C1D5C(void *buffer, s32 offset, s32 size)
{
    PORT_TODO();
}

s32 func_800C2398(s32 port, char *name, CardFile *files, s32 *count, s32 skip, s32 max)
{
    PORT_TODO();
    return 0;
}

void func_800C25A4(void (*callback)(u8, u8))
{
    g_whenDone = callback;
}

s32 func_800C26C8(s32 port, char *name, s32 blocks)
{
    PORT_TODO();
    return 0;
}

s32 func_800C2950(s32 port)
{
    PORT_TODO();
    return 0;
}
