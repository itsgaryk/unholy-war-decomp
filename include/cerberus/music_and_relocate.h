#ifndef MUSIC_AND_RELOCATE_H
#define MUSIC_AND_RELOCATE_H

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

extern MusicPlayer g_music;
extern char g_sequenceTable[];

extern s16 g_xaTrackLengths[]; /* length in sectors of each channel of each XA file, four a file */

void OpenMusic(s32 header, s32 data, s32 channel, MusicHandle *music);
void PauseMusic(void);
void ResumeMusic(void);
void FadeOutMusic(void);
void StartMusic(MusicHandle *music);
void SwitchMusicSequence(s32 seq);
void StopMusic(void);
void UpdateMusic(void);
void CloseMusic(MusicHandle *music);
void SetMusicVolume(s16 volume);
s32 IsMusicStopped(void);
void SetStereo(s32 stereo);
void InitSequencer(u8 voices);
void ShutdownSequencer(void);

#endif
