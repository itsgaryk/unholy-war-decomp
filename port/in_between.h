#ifndef IN_BETWEEN_H
#define IN_BETWEEN_H

/*
 * Pictures between those of the game. The game moves and draws everything 30 times a second, and its
 * speed and rules depend on that. For 60 pictures a second the port adds one halfway between each two.
 *
 * gte.c notes where each corner of a drawing packet comes from, and the game's drawing functions say
 * which thing they draw (MARK_THING in include/scratch.h). From this in_between.c knows where the corner
 * was a turn earlier, so draw_list.c can draw the list again with all corners halfway. Nothing here
 * changes the game's memory.
 */

#include "port.h"

extern s32 g_inBetween; /* pictures are added; or else nothing here is called */

/* A corner before the coprocessor projects it */
typedef struct {
    s32 matrix; /* from InBetween_GetMatrix */
    s16 vertex[3];
    const void *from; /* the address that it was loaded from */
} PointSource;

/* gte.c: the number of the matrix that is in use, and a corner that is stored on the screen */
s32 InBetween_GetMatrix(const s16 *rotation, const s32 *translation, s32 screenDistance,
                        const s32 *offset);
void InBetween_StorePoint(void *to, const PointSource *source);

/* draw_list.c, for the list that is about to be drawn: can a picture be put before it? */
s32 InBetween_Prepare(u32 *list);
/* How far the corner at an address is from where it is halfway. Returns 0 if it isn't one. */
s32 InBetween_GetShift(const u32 *corner, float *x, float *y);
/* While that list is drawn: the next packet of the last picture that belongs before `tag` and is no
 * longer in the list because it left the screen, or NULL. */
u32 *InBetween_GetLeaving(const u32 *tag);
void InBetween_Finish(void); /* the list has been drawn */

#endif
