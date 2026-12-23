/*
 * libsnd: music in Sony's SEQ format, played through voices 0 to 15 of mixer.c. DECOMP-304.
 *
 * It follows the original library step by step, with its rounding, so that the same notes get the
 * same voices, pitches and volumes at the same tick: tools/port/compare_sound.py checks that. Only
 * what the game's nine pieces of music use is here: notes, instruments, volume, balance, tempo and
 * loops. They have no pitch bend, expression, pedal or noise.
 */
#include <math.h>
#include <string.h>

#include "port.h"
#include "mixer.h"
#include "sdk.h"

#define MOST_SEQUENCES 32
#define MOST_BANKS 16
#define CHANNELS 16
#define TICK_RATE 60
#define FULL 127       /* volume and balance go up to this, */
#define PAN_MIDDLE 64  /* and a balance below this makes the right side quieter */
#define PAN_SCALE 63
#define VOLUME_MOST 0x3FFF /* of a voice */
#define FOR_EVER 127       /* times to play a loop */

#define READ_BIG16(p) ((p)[0] << 8 | (p)[1])
#define READ_BIG24(p) ((p)[0] << 16 | (p)[1] << 8 | (p)[2])

/* A sound bank: header, 128 programs, 16 tones for each that is used, and the samples' sizes. */

typedef struct {
    char magic[4]; /* "pBAV" */
    u32 version;
    u32 id;
    u32 size;
    u16 reserved;
    u16 programs;
    u16 tones;
    u16 samples;
    u8 volume;
    u8 pan;
    u8 attributes[2];
    u32 reserved2;
} BankHeader;

typedef struct {
    u8 tones;
    u8 volume;
    u8 priority;
    u8 mode;
    u8 pan;
    u8 reserved[11];
} Program;

#define TONES 16
#define TONE_REVERB 4 /* in mode */

typedef struct {
    u8 priority;
    u8 mode;
    u8 volume;
    u8 pan;
    u8 center; /* the note at which the sample was recorded */
    u8 shift;  /* and what to add to it, in 1/128 notes */
    u8 lowest; /* the notes for which it is */
    u8 highest;
    u8 reserved[8];
    u16 adsr1;
    u16 adsr2;
    s16 program;
    s16 sample; /* from 1 on */
    u8 reserved2[8];
} Tone;

#define PROGRAMS 128
#define MOST_SAMPLES 256

typedef struct {
    s32 isOpen;
    const BankHeader *header;
    const Program *programs;
    const Tone *tones;
    u8 toneSets[PROGRAMS]; /* which 16 tones each program has */
    u32 samples[MOST_SAMPLES + 1]; /* addresses in sound memory, from 1 on */
} Bank;

typedef enum {
    SEQUENCE_PLAYS = 1,
    SEQUENCE_PAUSES = 2,
    SEQUENCE_STOPS = 4,
    SEQUENCE_RESUMES = 8,
    SEQUENCE_ENDED = 0x200
} SequenceFlags;

typedef struct {
    s32 isOpen;
    s32 flags;
    s16 bank;
    const u8 *start;
    const u8 *next;
    const u8 *loop;
    u8 status; /* the kind of event, which following events may leave out */
    u8 channel;
    u8 programs[CHANNELS];
    u8 pans[CHANNELS];
    u8 volumes[CHANNELS];
    u16 left;
    u16 right;
    s8 timesToPlay; /* 0: for ever */
    s8 timesPlayed;
    s32 loopStarted;  /* its first event tells how often to play it */
    s32 loopInside;
    u8 loopsLeft;
    /* Time is counted in tenths of a beat's parts. */
    s32 resolution; /* parts of a beat */
    s32 untilNext;
    s16 step;     /* how much passes in a tick, */
    s16 ticksPer; /* or for slow music: ticks until the next part. -1: not slow */
    s32 firstUntilNext;
    s16 firstStep;
} Sequence;

/* What the library knows about a voice */
typedef struct {
    s32 plays;
    s32 level; /* of the envelope, at the last tick */
    s32 age;
    s32 sequence; /* -1: none yet */
    s16 bank;
    s16 program;
    s16 tone;
    s16 note;
    s16 channel;
    s16 pan;
    s16 priority;
    u8 velocity;
    /* To be passed on at the next tick */
    u32 changes;
    SpuVolume volume;
    u16 pitch;
    u32 address;
    u16 adsr1;
    u16 adsr2;
} MusicVoice;

/* Bits of SpuVoiceAttr.mask */
#define CHANGES_VOLUME 0x3
#define CHANGES_PITCH 0x10
#define CHANGES_ADDRESS 0x80
#define CHANGES_ENVELOPE 0x60000

static Bank g_banks[MOST_BANKS];
static Sequence g_sequences[MOST_SEQUENCES];
static MusicVoice g_musicVoices[VOICES];
static s32 g_voiceCount = VOICES; /* the first ones play music */
static s32 g_mono;
static s32 g_started;

static u32 g_keysOn; /* to be passed on, too */
static u32 g_keysOff;
static u32 g_voicesWithReverb;

/* A voice is free after it was silent for so many ticks. */
#define HISTORY 16
#define SILENT_TICKS 15 /* the library leaves the last one out */
static u32 g_silent[HISTORY];
static s32 g_historyAt;

/* Voices */

static void ApplyPan(u32 *left, u32 *right, u32 pan)
{
    if (pan < PAN_MIDDLE) {
        *right = *right * pan / PAN_SCALE;
    } else {
        *left = *left * (FULL - pan) / PAN_SCALE;
    }
}

static void SetVolume(MusicVoice *voice, u32 velocity, u32 pan)
{
    const Sequence *sequence = &g_sequences[voice->sequence];
    const Bank *bank = &g_banks[voice->bank];
    const Program *program = &bank->programs[voice->program];
    const Tone *tone = &bank->tones[bank->toneSets[voice->program] * TONES + voice->tone];
    u32 volume = velocity * (bank->header->volume * VOLUME_MOST) / (FULL * FULL);
    u32 left;
    u32 right;

    volume = volume * program->volume * tone->volume / (FULL * FULL);
    left = volume * sequence->left / FULL;
    right = volume * sequence->right / FULL;
    ApplyPan(&left, &right, tone->pan);
    ApplyPan(&left, &right, program->pan);
    ApplyPan(&left, &right, pan);
    if (g_mono) {
        left = right = left < right ? right : left;
    }
    voice->volume.left = left * left / VOLUME_MOST;
    voice->volume.right = right * right / VOLUME_MOST;
    voice->changes |= CHANGES_VOLUME;
}

static u16 GetPitch(s32 note, const Tone *tone)
{
    s32 fine = tone->shift >> 3;
    s32 semitones = note - (tone->center - 60);
    s32 octave = semitones / 12 - 5;
    u32 pitch;

    /* In steps of 1/16 note. The library has this in a table. */
    pitch = 0x1000 * pow(2, (semitones % 12 * 16 + (fine < 16 ? fine : 15)) / 192.0);
    return octave >= 0 ? pitch << octave : pitch >> -octave;
}

/* Finds a voice: a free one, or else the least important, then the quietest, then the oldest. */
static s32 AllocateVoice(s32 priority)
{
    s32 best = -1;
    s32 lowest = priority;
    s32 level = 0xFFFF;
    s32 age = 0;
    s32 i;

    for (i = 0; i < g_voiceCount; i++) {
        const MusicVoice *voice = &g_musicVoices[i];

        if (!voice->plays && voice->level == 0) {
            best = i;
            break;
        }
        if (voice->priority < lowest) {
            lowest = voice->priority;
        } else if (voice->priority > lowest ||
                   !(voice->level < level || (voice->level == level && voice->age > age))) {
            continue;
        }
        best = i;
        level = voice->level;
        age = voice->age;
    }
    if (best >= 0) {
        for (i = 0; i < g_voiceCount; i++) {
            g_musicVoices[i].age++;
        }
    }
    return best;
}

static void ReleaseVoice(s32 i)
{
    g_musicVoices[i].plays = 0;
    g_keysOff |= 1 << i;
    g_keysOn &= ~g_keysOff;
}

static void ReleaseSequence(s32 sequence)
{
    s32 i;

    for (i = 0; i < g_voiceCount; i++) {
        if (g_musicVoices[i].sequence == sequence) {
            ReleaseVoice(i);
        }
    }
}

/* Starts all tones of the instrument that are for this note. */
static void StartNote(s32 number, s32 note, s32 velocity)
{
    const Sequence *sequence = &g_sequences[number];
    s32 program = sequence->programs[sequence->channel];
    const Bank *bank;
    s32 t;

    if (sequence->bank < 0 || sequence->bank >= MOST_BANKS || !g_banks[sequence->bank].isOpen) {
        return;
    }
    bank = &g_banks[sequence->bank];
    if (bank->toneSets[program & (PROGRAMS - 1)] >= bank->header->programs) {
        return;
    }
    for (t = 0; t < bank->programs[program].tones; t++) {
        const Tone *tone = &bank->tones[bank->toneSets[program] * TONES + t];
        MusicVoice *voice;
        s32 i;
        s32 n;

        if (note < tone->lowest || note > tone->highest) {
            continue;
        }
        i = AllocateVoice(tone->priority);
        if (i < 0) {
            continue;
        }
        voice = &g_musicVoices[i];
        voice->plays = 1;
        voice->age = 0;
        voice->sequence = number;
        voice->bank = sequence->bank;
        voice->program = program;
        voice->tone = t;
        voice->note = note;
        voice->channel = sequence->channel;
        voice->velocity = velocity;
        voice->pan = sequence->pans[sequence->channel];
        voice->priority = tone->priority;

        voice->level = 0x7FFF;
        for (n = 0; n < HISTORY; n++) {
            g_silent[n] &= ~(1 << i);
        }
        voice->address = bank->samples[tone->sample & (MOST_SAMPLES - 1)];
        voice->adsr1 = tone->adsr1;
        voice->adsr2 = tone->adsr2;
        voice->pitch = GetPitch(note, tone);
        voice->changes |= CHANGES_ADDRESS | CHANGES_ENVELOPE | CHANGES_PITCH;
        SetVolume(voice, (u8)(velocity * sequence->volumes[sequence->channel] / FULL), voice->pan);

        if (tone->mode & TONE_REVERB) {
            g_voicesWithReverb |= 1 << i;
        } else {
            g_voicesWithReverb &= ~(1 << i);
        }
        g_keysOn |= 1 << i;
        g_keysOff &= ~g_keysOn;
    }
}

static void StopNote(s32 number, s32 note)
{
    const Sequence *sequence = &g_sequences[number];
    s32 i;

    for (i = 0; i < g_voiceCount; i++) {
        const MusicVoice *voice = &g_musicVoices[i];

        if (voice->note == note && voice->program == sequence->programs[sequence->channel] &&
            voice->sequence == number && voice->bank == sequence->bank) {
            ReleaseVoice(i);
        }
    }
}

/* Changes the notes of the channel's instrument that play. */
static void SetChannelVolume(s32 number, u32 volume, u32 pan)
{
    const Sequence *sequence = &g_sequences[number];
    s32 i;

    /* The library does this, maybe to keep a note from ending. */
    if (volume == 0) {
        volume = 1;
    }
    if (pan == 0) {
        pan = 1;
    }
    for (i = 0; i < g_voiceCount; i++) {
        MusicVoice *voice = &g_musicVoices[i];

        if (voice->sequence == number && voice->program == sequence->programs[sequence->channel] &&
            voice->bank == sequence->bank) {
            SetVolume(voice, voice->velocity * volume / FULL, pan);
        }
    }
}

/* Passes on to the mixer what the last tick, and the game since then, have changed. */
static void UpdateVoices(void)
{
    u32 silent = -1;
    s32 i;

    g_historyAt = (g_historyAt + 1) % HISTORY;
    g_silent[g_historyAt] = 0;
    for (i = 0; i < g_voiceCount; i++) {
        g_musicVoices[i].level = Mixer_GetEnvelope(i);
        if (g_musicVoices[i].level == 0) {
            g_silent[g_historyAt] |= 1 << i;
        }
    }
    for (i = 0; i < SILENT_TICKS; i++) {
        silent &= g_silent[i];
    }
    for (i = 0; i < g_voiceCount; i++) {
        if (silent >> i & 1) {
            g_musicVoices[i].plays = 0;
        }
    }
    g_keysOn &= ~g_keysOff;
    for (i = 0; i < VOICES; i++) {
        MusicVoice *voice = &g_musicVoices[i];

        if (voice->changes != 0) {
            SpuVoiceAttr attr;

            attr.voice = 1 << i;
            attr.mask = voice->changes;
            attr.volume = voice->volume;
            attr.pitch = voice->pitch;
            attr.addr = voice->address;
            attr.adsr1 = voice->adsr1;
            attr.adsr2 = voice->adsr2;
            SpuSetVoiceAttr(&attr);
            voice->changes = 0;
        }
    }
    SpuSetKey(0, g_keysOff);
    SpuSetKey(1, g_keysOn);
    Mixer_SetReverbVoices(g_voicesWithReverb);
    g_keysOn = 0;
    g_keysOff = 0;
}

/* Sequences */

static s32 ReadTime(Sequence *sequence)
{
    s32 time = 0;
    u8 data;

    do {
        data = *sequence->next++;
        time = time << 7 | (data & 0x7F);
    } while (data & 0x80);
    return time * 10;
}

/* `tempo` is in beats a minute. */
static void SetTempo(Sequence *sequence, u32 tempo)
{
    u32 speed = sequence->resolution * tempo * 10;
    u32 perTick = TICK_RATE * 60;

    if (speed < perTick) {
        sequence->step = sequence->ticksPer = perTick * 10 / (sequence->resolution * tempo);
    } else {
        sequence->ticksPer = -1;
        sequence->step = speed / perTick + (speed % perTick > perTick / 2);
    }
}

static void ResetChannels(Sequence *sequence)
{
    s32 i;

    for (i = 0; i < CHANNELS; i++) {
        sequence->programs[i] = i;
        sequence->pans[i] = PAN_MIDDLE;
        sequence->volumes[i] = FULL;
    }
    sequence->channel = 0;
    sequence->status = 0;
    sequence->loopStarted = 0;
    sequence->loopInside = 0;
    sequence->loopsLeft = 0;
    sequence->timesPlayed = 0;
}

static void EndSequence(s32 number)
{
    Sequence *sequence = &g_sequences[number];

    sequence->timesPlayed++;
    if (sequence->timesToPlay == 0 || sequence->timesPlayed < sequence->timesToPlay) {
        sequence->next = sequence->start;
        sequence->loopStarted = 0;
        sequence->untilNext = 0;
        return;
    }
    sequence->flags &= ~(SEQUENCE_PLAYS | SEQUENCE_RESUMES | SEQUENCE_PAUSES);
    sequence->flags |= SEQUENCE_ENDED | SEQUENCE_STOPS;
    ReleaseSequence(number);
    sequence->untilNext = sequence->step;
}

/* Control changes, with their numbers in MIDI */
#define CONTROL_DATA 6
#define CONTROL_VOLUME 7
#define CONTROL_PAN 10
#define CONTROL_LOOP 99
#define LOOP_START 20
#define LOOP_END 30

static void ChangeControl(s32 number, u8 control)
{
    Sequence *sequence = &g_sequences[number];
    s32 channel = sequence->channel;
    u8 value = *sequence->next++;

    switch (control) {
    case CONTROL_VOLUME:
        SetChannelVolume(number, value, sequence->pans[channel]);
        sequence->volumes[channel] = value;
        break;
    case CONTROL_PAN:
        SetChannelVolume(number, sequence->volumes[channel], value);
        sequence->pans[channel] = value;
        break;
    case CONTROL_LOOP:
        if (value == LOOP_START) {
            sequence->loopStarted = 1;
            sequence->untilNext = ReadTime(sequence);
            sequence->loop = sequence->next;
            return;
        }
        if (value == LOOP_END) {
            if (sequence->loopsLeft >= FOR_EVER) {
                sequence->untilNext = 0;
                sequence->next = sequence->loop;
                return;
            }
            if (sequence->loopsLeft != 0 && --sequence->loopsLeft != 0) {
                sequence->untilNext = ReadTime(sequence);
                sequence->next = sequence->loop;
                return;
            }
            sequence->loopInside = 0;
        }
        break;
    case CONTROL_DATA:
        if (sequence->loopStarted && !sequence->loopInside) {
            sequence->loopsLeft = value;
            sequence->loopStarted = 0;
            sequence->loopInside = 1;
        }
        break;
    }
    sequence->untilNext = ReadTime(sequence);
}

#define EVENT_NOTE 0x90
#define EVENT_CONTROL 0xB0
#define EVENT_PROGRAM 0xC0
#define EVENT_BEND 0xE0
#define EVENT_META 0xFF
#define META_END 0x2F

static void PlayEvent(s32 number)
{
    Sequence *sequence = &g_sequences[number];
    u8 data = *sequence->next++;

    if (data & 0x80) {
        sequence->channel = data & 0xF;
        sequence->status = data < 0xF0 ? data & 0xF0 : EVENT_META;
        data = *sequence->next++;
    }
    switch (sequence->status) {
    case EVENT_NOTE: {
        u8 velocity = *sequence->next++;

        sequence->untilNext = ReadTime(sequence);
        if (velocity != 0) {
            StartNote(number, data, velocity);
        } else {
            StopNote(number, data);
        }
        break;
    }
    case EVENT_CONTROL:
        ChangeControl(number, data);
        break;
    case EVENT_PROGRAM:
        sequence->programs[sequence->channel] = data;
        sequence->untilNext = ReadTime(sequence);
        break;
    case EVENT_BEND:
        sequence->untilNext = ReadTime(sequence);
        break;
    case EVENT_META:
        if (data == META_END) {
            EndSequence(number);
        } else {
            SetTempo(sequence, 60000000 / READ_BIG24(sequence->next));
            sequence->next += 3;
            sequence->untilNext = ReadTime(sequence);
        }
        break;
    default:
        /* Not a sequence. The original would try to go on for ever. */
        Port_Log("damaged music");
        EndSequence(number);
        sequence->flags = 0;
        sequence->untilNext = sequence->step;
        break;
    }
}

static void MoveSequence(s32 number)
{
    Sequence *sequence = &g_sequences[number];
    s32 passed;

    if (sequence->untilNext > sequence->step) {
        if (sequence->ticksPer > 0) {
            sequence->ticksPer--;
        } else if (sequence->ticksPer == 0) {
            sequence->ticksPer = sequence->step;
            sequence->untilNext--;
        } else {
            sequence->untilNext -= sequence->step;
        }
        return;
    }
    passed = sequence->untilNext;
    do {
        do {
            PlayEvent(number);
        } while (sequence->untilNext == 0);
        passed += sequence->untilNext;
    } while (passed < sequence->step);
    sequence->untilNext = passed - sequence->step;
}

static void StopSequence(s32 number)
{
    Sequence *sequence = &g_sequences[number];

    sequence->flags = SEQUENCE_STOPS | (sequence->flags & SEQUENCE_ENDED);
    ReleaseSequence(number);
    ResetChannels(sequence);
    sequence->untilNext = sequence->firstUntilNext;
    sequence->step = sequence->firstStep;
    sequence->next = sequence->loop = sequence->start;
}

void Sequencer_Tick(void)
{
    s32 i;

    if (!g_started) {
        return;
    }
    UpdateVoices();
    for (i = 0; i < MOST_SEQUENCES; i++) {
        Sequence *sequence = &g_sequences[i];

        if (!sequence->isOpen) {
            continue;
        }
        if (sequence->flags & SEQUENCE_PLAYS) {
            MoveSequence(i);
        }
        if (sequence->flags & SEQUENCE_PAUSES) {
            ReleaseSequence(i);
            sequence->flags &= ~SEQUENCE_PAUSES;
        }
        sequence->flags &= ~SEQUENCE_RESUMES;
        if (sequence->flags & SEQUENCE_STOPS) {
            StopSequence(i);
            sequence->flags = 0;
        }
    }
}

/* libsnd */

static Sequence *GetSequence(s16 number)
{
    if (number < 0 || number >= MOST_SEQUENCES || !g_sequences[number].isOpen) {
        return NULL;
    }
    return &g_sequences[number];
}

void SsInit(void)
{
    s32 i;

    memset(g_banks, 0, sizeof(g_banks));
    memset(g_sequences, 0, sizeof(g_sequences));
    memset(g_musicVoices, 0, sizeof(g_musicVoices));
    for (i = 0; i < VOICES; i++) {
        g_musicVoices[i].sequence = -1;
        g_musicVoices[i].age = VOICES;
    }
    memset(g_silent, 0, sizeof(g_silent));
    g_historyAt = 0;
    g_voiceCount = VOICES;
    g_mono = 0;
    g_keysOn = 0;
    g_keysOff = 0;
    g_voicesWithReverb = 0;
}

/* The game gives memory for the sequences. They are kept in this file instead. */
void SsSetTableSize(char *table, s16 s_max, s16 t_max)
{
    s32 i;

    for (i = 0; i < MOST_SEQUENCES; i++) {
        g_sequences[i].left = FULL;
        g_sequences[i].right = FULL;
        g_sequences[i].flags = i < s_max ? 0 : -1; /* not to be opened */
    }
}

/* The game wants 60 ticks a second, which on the console are the vertical blanks. */
void SsSetTickMode(s32 tick_mode)
{
}

char SsSetReservedVoice(unsigned char voices)
{
    if (voices == 0 || voices > VOICES) {
        return -1;
    }
    g_voiceCount = voices;
    return voices;
}

void SsStart(void)
{
    g_started = 1;
}

void SsEnd(void)
{
    g_started = 0;
}

void SsQuit(void)
{
    SpuQuit();
}

void SsSetMono(void)
{
    g_mono = 1;
}

void SsSetStereo(void)
{
    g_mono = 0;
}

/* Opens a bank whose samples are at `sbaddr` in sound memory. */
s16 SsVabFakeHead(u8 *addr, s16 vabid, u32 sbaddr)
{
    const BankHeader *header = (const BankHeader *)addr;
    const u16 *sizes;
    Bank *bank;
    s32 sets = 0;
    s32 i;

    if (vabid == -1) {
        for (vabid = 0; vabid < MOST_BANKS && g_banks[vabid].isOpen; vabid++) {
        }
    }
    if (vabid < 0 || vabid >= MOST_BANKS || g_banks[vabid].isOpen ||
        memcmp(header->magic, "pBAV", 4) != 0 || header->programs > PROGRAMS) {
        return -1;
    }
    bank = &g_banks[vabid];
    bank->header = header;
    bank->programs = (const Program *)(header + 1);
    bank->tones = (const Tone *)(bank->programs + PROGRAMS);
    for (i = 0; i < PROGRAMS; i++) {
        bank->toneSets[i] = sets;
        sets += bank->programs[i].tones != 0;
    }
    sizes = (const u16 *)(bank->tones + header->programs * TONES);
    bank->samples[0] = sbaddr;
    for (i = 0; i < MOST_SAMPLES; i++) {
        bank->samples[i + 1] = bank->samples[i] + sizes[i] * 8;
    }
    bank->isOpen = 1;
    return vabid;
}

s16 SsVabFakeBody(s16 vabid)
{
    return vabid >= 0 && vabid < MOST_BANKS && g_banks[vabid].isOpen ? vabid : -1;
}

void SsVabClose(s16 vabid)
{
    if (vabid >= 0 && vabid < MOST_BANKS) {
        g_banks[vabid].isOpen = 0;
    }
}

/* The start of a sequence: "pQES", version, parts of a beat, length of a beat, and its bar. */
#define SEQUENCE_RESOLUTION 8
#define SEQUENCE_BEAT 10
#define SEQUENCE_EVENTS 15

s16 SsSeqOpen(u32 *addr, s16 vabid)
{
    const u8 *data = (const u8 *)addr;
    Sequence *sequence;
    u32 beat;
    s32 number;

    for (number = 0; number < MOST_SEQUENCES; number++) {
        if (!g_sequences[number].isOpen && g_sequences[number].flags != -1) {
            break;
        }
    }
    if (number == MOST_SEQUENCES) {
        return -1;
    }
    sequence = &g_sequences[number];
    sequence->isOpen = 1;
    sequence->bank = vabid;
    ResetChannels(sequence);
    sequence->timesToPlay = 1;
    sequence->resolution = READ_BIG16(data + SEQUENCE_RESOLUTION);
    beat = READ_BIG24(data + SEQUENCE_BEAT);
    SetTempo(sequence, 60000000 / beat + (60000000 % beat > beat / 2));
    sequence->next = data + SEQUENCE_EVENTS;
    sequence->untilNext = ReadTime(sequence);
    sequence->start = sequence->loop = sequence->next;
    sequence->firstUntilNext = sequence->untilNext;
    sequence->firstStep = sequence->step;
    return number;
}

static void SetSequenceVolume(s32 number, u16 left, u16 right)
{
    Sequence *sequence = &g_sequences[number];
    s32 i;

    sequence->left = left;
    sequence->right = right;
    if (sequence->flags != SEQUENCE_PLAYS) {
        return;
    }
    if (left > FULL) {
        sequence->left = FULL;
    }
    if (right > FULL) {
        sequence->right = FULL;
    }
    for (i = 0; i < g_voiceCount; i++) {
        MusicVoice *voice = &g_musicVoices[i];

        if (voice->sequence == number && voice->bank == sequence->bank) {
            SetVolume(voice, voice->velocity * sequence->volumes[voice->channel] / FULL,
                      voice->pan);
        }
    }
}

void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr)
{
    if (GetSequence(seq_access_num) != NULL) {
        SetSequenceVolume(seq_access_num, voll, volr);
    }
}

void SsSeqClose(s16 seq_access_num)
{
    Sequence *sequence = GetSequence(seq_access_num);

    if (sequence != NULL) {
        ReleaseSequence(seq_access_num);
        sequence->isOpen = 0;
        sequence->flags = 0;
        sequence->left = FULL;
        sequence->right = FULL;
    }
}

void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count)
{
    Sequence *sequence = GetSequence(seq_access_num);

    if (sequence == NULL) {
        return;
    }
    sequence->next = sequence->loop = sequence->start;
    sequence->flags &= ~(SEQUENCE_ENDED | SEQUENCE_STOPS);
    sequence->timesToPlay = l_count;
    if (play_mode == 1) {
        sequence->flags |= SEQUENCE_PLAYS;
        sequence->timesPlayed = 0;
        SetSequenceVolume(seq_access_num, sequence->left, sequence->right);
    } else if (play_mode == 0) {
        sequence->flags |= SEQUENCE_PAUSES;
    }
}

void SsSeqStop(s16 seq_access_num)
{
    if (GetSequence(seq_access_num) != NULL) {
        StopSequence(seq_access_num);
    }
}

void SsSeqPause(s16 seq_access_num)
{
    Sequence *sequence = GetSequence(seq_access_num);

    if (sequence != NULL) {
        sequence->flags = (sequence->flags & ~(SEQUENCE_PLAYS | SEQUENCE_RESUMES)) | SEQUENCE_PAUSES;
    }
}

void SsSeqReplay(s16 seq_access_num)
{
    Sequence *sequence = GetSequence(seq_access_num);

    if (sequence != NULL && !(sequence->flags & (SEQUENCE_ENDED | SEQUENCE_STOPS))) {
        sequence->flags = (sequence->flags & ~SEQUENCE_PAUSES) | SEQUENCE_RESUMES | SEQUENCE_PLAYS;
    }
}

/* Reverb: `type` as in libspu, depth up to 127. */

s16 SsUtSetReverbType(s16 type)
{
    SpuReverbAttr reverb;

    reverb.mask = 1;
    reverb.mode = type;
    if (type == 0) {
        SsUtReverbOff();
    }
    return SpuSetReverbModeParam(&reverb) == 0 ? type : -1;
}

void SsUtSetReverbDepth(s16 ldepth, s16 rdepth)
{
    SpuReverbAttr reverb;

    reverb.mask = 6;
    reverb.depth.left = ldepth * 0x7FFF / FULL;
    reverb.depth.right = rdepth * 0x7FFF / FULL;
    SpuSetReverbModeParam(&reverb);
}
