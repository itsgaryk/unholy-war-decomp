#ifndef U_8009794C_H
#define U_8009794C_H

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

extern Movie D_800CA0C0[];
extern volatile s32 D_800DE700; /* set by the interrupt when a frame is decoded */
extern u16 D_800DE81C;          /* size of the movie */
extern u16 D_800DE820;
extern u16 D_800DE824; /* where the movie is in the frame buffer; x in 16-bit pixels */
extern u16 D_800DE828;
extern u8 D_800DE82C;    /* the frame buffer being drawn, 0 or 1 */
extern u8 D_800DE830;    /* the code buffer being decoded, 0 or 1 */
extern u32 *D_800DE834;  /* the decoded slice */
extern u32 *D_800DE838;  /* the frame as read from the disc */
extern s32 D_8011BFC8;   /* the disc interrupt has been put off */

extern u16 D_800E0AF8[];
extern u8 D_800E0AFE;
extern u8 D_800E0AFF;

/* Unnamed library functions. */
void func_800C150C(void);
void GsSetProjection_800C149C(void);

void func_8009794C(void);
void func_80097974(u8 arg0, u8 arg1);
void func_8009799C(void);
void func_80097AD8(s32 index, s32 color, s8 skip);

#endif
