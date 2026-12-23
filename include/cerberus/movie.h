#ifndef MOVIE_H
#define MOVIE_H

#include "sdk.h"
#include "types.h"

typedef struct {
    s16 x;
    s16 y;
} ScreenPoint;

typedef struct {
    char *name;
    s16 lastFrame; /* -1 to play on */
} Movie;

extern Movie g_movies[];
extern volatile s32 g_movieFrameDone; /* set by the interrupt when a frame is decoded */
extern u16 g_movieWidth;          /* size of the movie */
extern u16 g_movieHeight;
extern u16 g_movieX; /* where the movie is in the frame buffer; x in 16-bit pixels */
extern u16 g_movieY;
extern u8 g_movieBuffer;    /* the frame buffer being drawn, 0 or 1 */
extern u8 g_movieCodeBuffer;    /* the code buffer being decoded, 0 or 1 */
extern u32 *g_movieSlice;  /* the decoded slice */
extern u32 *g_movieFrameData;  /* the frame as read from the disc */
extern s32 g_cdInterruptDeferred;   /* the disc interrupt has been put off */


/* Sony's memory card library (libmcrd). */
void MemCardStop(void);
void GsSetProjection_800C149C(void);

void func_8009794C(void);
void OnCardCommandDone(u8 arg0, u8 arg1);
void OnMovieSliceDecoded(void);
void PlayMovie(s32 index, s32 color, s8 skip);

#endif
