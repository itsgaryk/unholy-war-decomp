/*
 * The memory card library. DECOMP-306. For now there is never a card.
 */
#include "port.h"
#include "sdk.h"
#include "card_menu.h"
#include "card_screens.h"
#include "movie.h"

#define CARD_NONE 1 /* the result of a command when no card is there */

/* The answer to the last command: always the same one, at once. */
s32 MemCardSync(s32 mode, s32 *command, s32 *result)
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

void MemCardInit(s32 arg0)
{
    PORT_TODO();
}

void MemCardStart(void)
{
    PORT_TODO();
}

void MemCardStop(void)
{
    PORT_TODO();
}

s32 MemCardExist(s32 port)
{
    PORT_TODO();
    return 0;
}

s32 MemCardAccept(s32 port)
{
    PORT_TODO();
    return 0;
}

s32 MemCardOpen(s32 port, char *file, s32 mode)
{
    PORT_TODO();
    return 0;
}

void MemCardClose(void)
{
    PORT_TODO();
}

s32 MemCardReadData(void *buffer, s32 offset, s32 size)
{
    PORT_TODO();
    return 0;
}

void MemCardWriteData(void *buffer, s32 offset, s32 size)
{
    PORT_TODO();
}

s32 MemCardGetDirentry(s32 port, char *name, CardFile *files, s32 *count, s32 skip, s32 max)
{
    PORT_TODO();
    return 0;
}

void MemCardCallback(void (*callback)(u8, u8))
{
    PORT_TODO();
}

s32 MemCardCreateFile(s32 port, char *name, s32 blocks)
{
    PORT_TODO();
    return 0;
}

s32 MemCardFormat(s32 port)
{
    PORT_TODO();
    return 0;
}
