#ifndef FRONTEND_IMPORTS_H
#define FRONTEND_IMPORTS_H

#include "types.h"
#include "object.h"
#include "strategy.h"
#include "u_8005CCB0.h"
#include "u_8009A3DC.h"
#include "u_80040028.h"

/* What the menu and text code uses from other areas and no header declares yet. Remove a line
 * once the owning unit's header has it. */

extern s32 D_800DE660;
extern s32 D_800DE9A8;
extern s32 D_800E0994[];
extern u8 D_8012487C[];
extern SfxBank *D_800DE8E0;

void func_8002F238(Object *object, u32 frame, s32 anim);
void func_800572F0(s32 side, s32 character);
s8 func_80058DD8(s32 side, s32 event);
void func_80098270(s32 xy, s32 a, s32 b, s32 c);
void func_800992E4(void);
void func_8009978C(s32 a);
void func_800993E4(void);
void func_80099834(s32 a);
s32 func_800986F0(s32 xy, s32 a, s32 b, s32 c);
u32 func_8005BAE0(void);
#include "u_8005C068.h"
void func_80034480(void);
void func_80031220(View *view, s32 time);
s8 func_8003D2F4(MapPos *pos);
s32 func_80082498(s32 a);
void func_8005AFEC(s32 a);
void func_8005CA00(void);
void func_8005D8DC(void);
void func_80095D20(void);
void func_800973F8(void);
void func_80097738(s8 merge);
void func_8003C778();
void func_8009A3DC(s32 header, s32 body, s32 a, MusicHandle *music);

#endif
