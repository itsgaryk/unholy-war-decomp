/*
 * Movies (*.STR). DECOMP-305. This takes the place of PlayMovie in src/cerberus/movie.c, which waits
 * for the console's movie decoder.
 */
#include "port.h"
#include "sdk.h"
#include "movie.h"

/* index: the movie; color: 0 or 0xFFFFFF, of the screen before and after; skip: a button ends it. */
void PlayMovie(s32 index, s32 color, s8 skip)
{
    PORT_TODO();
}

/* A part of Sony's movie library that the game calls when it ends. */
void GsSetProjection_800C149C(void)
{
}
