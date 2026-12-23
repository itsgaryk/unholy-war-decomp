#ifndef U_8009A3DC_H
#define U_8009A3DC_H

#include "types.h"

/* A music track or sound bank that has been made ready to play. */
typedef struct {
    s16 unk0;
    s16 type; /* 0: a track streamed from the disc, 1: a sequence played by the sound library */
    s16 seq;
    s16 vab;
} MusicHandle;

extern u16 D_80117C44; /* flags of the music player */
extern s16 D_80117C46;
extern s16 D_80117C4A;
extern u16 D_80117C4C;
extern s16 D_80117C50;
extern s32 D_80117C5C;
extern char D_801178D4[];

void func_8009A4CC(void);
void func_8009A4FC(void);
void func_8009A58C(void);
void func_8009A814(s16 seq);
void func_8009A884(void);
void func_8009A92C(MusicHandle *music);
void func_8009A978(s16 volume);
s32 func_8009A9C4(void);
void func_8009ADD4(s32 stereo);
void func_8009AE1C(u8 voices);
void func_8009AE70(void);

#endif
