#ifndef FRONTEND_IMPORTS_H
#define FRONTEND_IMPORTS_H

#include "types.h"

/* What the menu and text code uses from other areas and no header declares yet. Remove a line
 * once the owning unit's header has it. */

/* Guess: a 3D model instance. Only the members this code uses are known. */
typedef struct {
    u8 unk00[0x34];
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    u8 unk40[0x11];
    u8 unk51;
    u8 unk52[0x12];
    u32 flags;
    u8 unk68[0x1C];
    s16 animSpeed;
} Model;

/* Guess: controller state for one player. */
typedef struct {
    u8 unk00[0x18];
    u16 buttons;
} PadState;

/* In the scratchpad (1F800000). */
#define SCRATCH_FLAGS (*(s32 *)0x1F8000B4)

extern PadState *D_800E092C;
extern u32 D_800DDD10; /* Guess: buttons held now */
extern u32 D_800DDD18; /* Guess: buttons held last frame */
extern s32 D_800DE660;
extern s32 D_800DE8E4;
extern s32 D_800DE9A8;
extern s32 D_800DE91C;
extern s32 D_800DE920;
extern s32 D_800DE9A4;
extern s32 D_800E0994[];
extern s32 D_800DE944;
extern u8 D_8012487C[];
extern s32 D_800DE8E0;
extern s32 D_800DE9C4;

void func_8002F238(Model *model, s32 a, s32 b);
void func_800572F0(s32 player, s32 character);
void func_80058DD8(s32 player, s32 a);
void func_80098270(s32 xy, s32 a, s32 b, s32 c);
void func_800986F0(s32 xy, s32 a, s32 b, s32 c);
void func_800401DC(void *sheet, s32 index);
s32 func_8005BAE0(void);
s32 func_8005BC24(s32 a);
void func_8005CBDC(s32 a, s32 b, void *c);
void func_8009A884(void);
void func_8009A92C(void *p);
void func_80034480(void);
void func_80040028(void *sheet, s32 a, s32 b);
void func_800401E4(s32 a, s32 b);
void func_80037710(s32 a);
void func_8005AFEC(s32 a);
void func_8005D8DC(void);
void func_8009A58C(void);
void func_8009A3DC(s32 header, s32 body, s32 a, void *bank);
void func_8009CC78(s32 a, s32 b, s32 c);
s32 func_8009CED0(s32 index);
void func_8009D0BC(s32 a);

#endif
