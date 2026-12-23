#ifndef U_8009A3DC_H
#define U_8009A3DC_H

#include "types.h"

/* What there is to play: a sequence for the sound library, or a piece of the disc. */
typedef struct {
    s16 seq; /* a streamed track keeps its XA channel in the low byte */
    s16 vab;
    s32 start; /* first and last disc sector of a streamed track */
    s32 end;
    s32 position;
} MusicTrack;

/* A music track or sound bank that has been made ready to play. */
typedef struct {
    u16 flags; /* 1: play it only once */
    s16 type;  /* 0: a track streamed from the disc, 1: a sequence played by the sound library */
    MusicTrack track;
} MusicHandle;

typedef struct {
    u16 flags;
    s16 fadeVolume; /* moves towards volume */
    s16 lastVolume; /* fadeVolume as last passed on */
    s16 volume;
    u16 fullVolume;
    s16 unkA;
    MusicTrack track; /* what is playing */
} MusicPlayer;

extern MusicPlayer D_80117C44;
extern char D_801178D4[];

extern s16 D_800CA0E8[]; /* length in sectors of each channel of each XA file, four a file */

void func_8009A3DC(s32 header, s32 data, s32 channel, MusicHandle *music);
void func_8009A4CC(void);
void func_8009A4FC(void);
void func_8009A58C(void);
void func_8009A5B8(MusicHandle *music);
void func_8009A814(s32 seq);
void func_8009A884(void);
void func_8009A9D4(void);
void func_8009A92C(MusicHandle *music);
void func_8009A978(s16 volume);
s32 func_8009A9C4(void);
void func_8009ADD4(s32 stereo);
void func_8009AE1C(u8 voices);
void func_8009AE70(void);

#endif
