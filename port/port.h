#ifndef PORT_H
#define PORT_H

/*
 * What the files of the port share. A file that includes system or SDL headers must not include
 * sdk.h, whose names (RECT, setjmp, printf) clash with theirs.
 */

#include "types.h"
#include "port_wait.h"

typedef unsigned long long u64;

/* The command line. */
typedef struct {
    const char *disc;  /* the .cue, .bin or .iso file */
    s32 headless;      /* no window and no sound */
    s32 fixedClock;    /* time moves by fixed steps, so that a run repeats exactly */
    u32 stopAfter;     /* end after this many ticks (128 a second); 0: never */
    const char *writeSound; /* a .wav file to write the sound to, or NULL */
    s32 noMovies;      /* go on as if each movie had ended */
    s32 showRate;      /* say each second how many pictures were shown */
    s32 verbose;       /* say which empty library functions the game calls */
} Options;

extern Options g_options;

/* main.c */

/* Shows a message to the player and ends the program. */
void Port_Fail(const char *format, ...) __attribute__((format(printf, 1, 2), noreturn));
void Port_Log(const char *format, ...) __attribute__((format(printf, 1, 2)));
void Port_Exit(void) __attribute__((noreturn));

/* Marks a library function that does nothing yet. Tells so once, with --verbose. */
#define PORT_TODO()                                          \
    do {                                                     \
        static s32 told_;                                    \
                                                             \
        if (!told_) {                                        \
            told_ = 1;                                       \
            if (g_options.verbose) {                         \
                Port_Log("not done yet: %s", __func__);      \
            }                                                \
        }                                                    \
    } while (0)

/* memory.c: the console's memory, at its original addresses. */
void Memory_Reserve(void);
void Memory_LoadGame(void); /* sets it to what it is when the game starts */

u32 Memory_GetChecksum(void); /* of all of it */
s32 Memory_IsGame(const void *address); /* or else it is the port's own */

/* function_table.c */
void Memory_ReplaceFunctions(void);

/* platform.c */
u64 Port_GetTime(void); /* microseconds since the start, or on the fixed clock */

/*
 * Each area does here what Sony's library did in interrupts. Port_Wait and Port_Update (platform.c)
 * call them; nothing else changes the game's memory behind its back.
 */
void Gpu_Update(void);   /* draw_list.c: tells the game when a frame has been drawn */
void Disc_Update(void);  /* disc.c: goes on with reading */
void Mixer_Update(void); /* mixer.c: makes sound up to the time it is now */

/* sequencer.c: moves the music on. The mixer calls it 60 times for each second of sound. */
void Sequencer_Tick(void);

/* xa.c: music from the disc. disc.c and movie.c start and stop it, the mixer adds its samples. */
void Xa_Play(s32 sector, s32 file, s32 channel, s32 speed); /* speed of the drive: 1 or 2 */
void Xa_Stop(void);
s32 Xa_IsPlaying(void);
s32 Xa_GetSector(void); /* the one that is playing, as the game asks for the position */
void Xa_Mix(s16 *samples, s32 count); /* adds count pairs of samples at 44.1 kHz */

#endif
