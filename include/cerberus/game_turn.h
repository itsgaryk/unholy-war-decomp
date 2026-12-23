#ifndef GAME_TURN_H
#define GAME_TURN_H

#include "object.h"

#include "sfx_queue.h"
#include "sound_memory.h"
#include "image_sheets.h"

#define FADE_STEPS 15

extern u8 g_fadeFrames; /* steps left of the fade */
extern s16 g_fadeLevel;
extern s32 g_fadeColor; /* colour faded to, 0 for none */
extern s32 g_events[];

/* Functions of other areas that no header declares yet. */
void UpdateFightFrame(void);
void UpdatePictureChoice(); /* gets a 2 that it does not read */
void UpdateFightTransition(void);
void UpdateFightIntro(void);
void UpdateBriefingScreen(void);
s8 UpdateDemo(void);
void UpdateCamera(void);
void DrawScene(void);
void UpdateLoadGameScreen(void);

void UpdatePickup(Object *object);
s32 FilterPickupHit(s32 unused, Object *object);
void PostEvent(s32 a, s32 b, s32 c);
s32 TwoCharId(u32 first, u32 second);
void UpdateEmitters(void);
void StartScreenFade(s32 colour);
void UpdateFade(void);
void DrawBackground(void);
void func_8005BAC0(void);

extern SfxBank *g_levelSounds;

/* A place in the scene that a sound comes from. It starts like an ObjectNode. */
typedef struct SoundEmitter {
    struct SoundEmitter *unk00; /* the next one of the same kind (World.places) */
    u8 unk04[0x1C];
    RotMatrix rotation;
    Vec3 position;
    Vec3 unk40; /* how far it moves, taken from that of another to test for a hit */
    s32 unk4C;
    u8 kind;
    u8 flags;
    u8 unk52;
    s8 unk53;
    s16 unk54; /* sizes of a box around position (PickEmitterPoint) */
    s16 unk56;
    s16 unk58;
    s16 unk5A; /* 5 bits below the unit of positions */
    u32 unk5C;
    u32 sound; /* 12 bits: index of the sample */
    s32 voice; /* the low byte: 0xFF for none */
    struct SoundEmitter *next; /* in g_activeEmitters, or NOT_LISTED */
} SoundEmitter;

#define NOT_LISTED ((SoundEmitter *)-1)

/* The sample of a sound id, the first one if the id is out of range. */
static __inline__ SfxSample *SoundSample(SoundEmitter *emitter)
{
    SfxBank *table = g_levelSounds;

    if (table != NULL) {
        u32 id = emitter->sound & 0xFFF;

        if (id < table->count) {
            return &table->samples[id];
        }
        return &table->samples[0];
    }
    return NULL;
}

extern u8 g_levelTitlePrefix[];
extern s16 g_levelId;
extern SfxBank *g_selectSounds;
extern s8 g_pendingEventCount;    /* entries in g_pendingEvents */
extern s32 g_pendingEvents[]; /* ids of sounds to play? (CollectPickup) */

void PlayEmitterSound(SoundEmitter *emitter);
void StopEmitterSound(SoundEmitter *emitter);
void func_8005A640(void);
void TriggerEmitter(SoundEmitter *emitter, s32 time);

void DrawLevelTitle(void);

extern u8 g_fadeState;

#endif
