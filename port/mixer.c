/*
 * libspu: the 24 voices of the sound chip and its reverb. DECOMP-304 owns this file with
 * sequencer.c and xa.c.
 *
 * Everything runs in the main thread. Mixer_Update makes sound until enough of it waits in the
 * host's queue (Host_QueueSound), or with --headless as much as time has passed. For each
 * picture's time of sound it calls Sequencer_Tick, as the original's music ran on the vertical
 * blank.
 *
 * Not here, because the game doesn't use them: noise, pitch modulation, volume sweeps and the
 * interrupt of the sound chip.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "port.h"
#include "host.h"
#include "mixer.h"
#include "sdk.h"

#define SOUND_MEMORY_SIZE 0x80000
#define SPU_ADDRESS_FIRST 0x1010 /* before it is what the chip records itself */
#define SPU_ADDRESS_LAST 0x7FFF8
#define SPU_TRANSFER_MOST 0x7EFF0

#define SPU_OFF 0
/* SPU_ON 1 */
#define SPU_OFF_ENV_ON 2 /* let go, but still to be heard */
#define SPU_ON_ENV_OFF 3 /* held, but its sound is over */

#define CLAMP16(x) ((x) < -0x8000 ? -0x8000 : (x) > 0x7FFF ? 0x7FFF : (x))
#define SCALE(x, volume) (((x) * (volume)) >> 15)

/* Samples */

#define BLOCK_SIZE 16
#define BLOCK_SAMPLES 28
#define BLOCK_END 1    /* the last one, */
#define BLOCK_REPEAT 2 /* which goes on at the loop address */
#define BLOCK_LOOP 4   /* the loop address is here */
#define OLD_SAMPLES 3  /* the interpolation looks back at so many */
#define PITCH_ONE 0x1000
#define PITCH_MOST 0x4000

typedef enum { PHASE_OFF, PHASE_ATTACK, PHASE_DECAY, PHASE_SUSTAIN, PHASE_RELEASE } Phase;

typedef struct {
    s32 left; /* 0x8000 is full */
    s32 right;
    s32 pitch;
    u32 start; /* addresses in sound memory */
    u32 loop;
    u32 next;
    u16 adsr1; /* the envelope as the chip's registers hold it */
    u16 adsr2;
    Phase phase;
    s32 level;     /* of the envelope */
    s32 levelTime; /* goes up to 0x8000, then the level changes */
    s32 position;  /* in the block, in 1/0x1000 samples */
    s32 isNew;     /* started since the last sound was made */
    s16 samples[OLD_SAMPLES + BLOCK_SAMPLES];
} Voice;

/* A block may start 8 bytes before the end. */
static u8 g_soundMemory[SOUND_MEMORY_SIZE + BLOCK_SIZE];
static u32 g_transferAddress;
static Voice g_voices[VOICES];
static u32 g_heldVoices;
static u32 g_reverbVoices;

/* The weights for a place between four samples. The chip has them in a table. This formula gives
 * those of its values that were checked to within 1 of 32768. */
#define WEIGHTS 512
static s32 g_weights[WEIGHTS];

static void MakeWeights(void)
{
    const double pi = 3.14159265358979323846;
    double weights[WEIGHTS];
    s32 i;

    if (g_weights[WEIGHTS - 1] != 0) {
        return;
    }
    for (i = 0; i < WEIGHTS; i++) {
        double k = i + 0.5;
        double wave = sin(pi * k * 2.048 / 1024);
        double window = 1 + (cos(pi * k * 2 / 1023) - 1) * 0.5 +
                        (cos(pi * k * 4 / 1023) - 1) * 0.08;

        weights[WEIGHTS - 1 - i] = wave * window / k;
    }
    /* The four that are used together add up to a little less than 1. */
    for (i = 0; i < WEIGHTS / 4; i++) {
        s32 places[4] = {i, 255 - i, 256 + i, 511 - i};
        double sum = 0;
        s32 j;

        for (j = 0; j < 4; j++) {
            sum += weights[places[j]];
        }
        for (j = 0; j < 4; j++) {
            g_weights[places[j]] = floor(weights[places[j]] / sum * 0x7F80 + 0.5);
        }
    }
}

/* Decodes the next block behind the last samples of the one before. */
static void DecodeBlock(Voice *voice)
{
    static const s32 weights1[5] = {0, 60, 115, 98, 122};
    static const s32 weights2[5] = {0, 0, -52, -55, -60};
    const u8 *block = &g_soundMemory[voice->next & (SOUND_MEMORY_SIZE - BLOCK_SIZE / 2)];
    s16 *out = &voice->samples[OLD_SAMPLES];
    s32 shift = block[0] & 0xF;
    s32 filter = block[0] >> 4 & 7;
    s32 old1 = voice->samples[BLOCK_SAMPLES + OLD_SAMPLES - 1];
    s32 old2 = voice->samples[BLOCK_SAMPLES + OLD_SAMPLES - 2];
    s32 i;

    if (filter > 4) {
        filter = 4;
    }
    if (shift > 12) {
        shift = 9;
    }
    memmove(voice->samples, &voice->samples[BLOCK_SAMPLES], OLD_SAMPLES * sizeof(s16));
    for (i = 0; i < BLOCK_SAMPLES; i++) {
        s32 data = (block[2 + i / 2] >> (i & 1) * 4) & 0xF;
        s32 sample = (s16)(data << 12) >> shift;

        sample += (old1 * weights1[filter] + old2 * weights2[filter] + 32) >> 6;
        sample = CLAMP16(sample);
        out[i] = sample;
        old2 = old1;
        old1 = sample;
    }
    if (block[1] & BLOCK_LOOP) {
        voice->loop = voice->next;
    }
}

/* Goes to the block after the current one. A sound without a loop is over at its end. */
static void EnterNextBlock(Voice *voice)
{
    s32 flags = g_soundMemory[(voice->next + 1) & (SOUND_MEMORY_SIZE - 1)];

    voice->next += BLOCK_SIZE;
    if (flags & BLOCK_END) {
        voice->next = voice->loop;
        if (!(flags & BLOCK_REPEAT)) {
            voice->phase = PHASE_OFF;
            voice->level = 0;
        }
    }
    DecodeBlock(voice);
}

static void StartVoice(Voice *voice)
{
    memset(voice->samples, 0, sizeof(voice->samples));
    voice->next = voice->loop = voice->start;
    voice->position = 0;
    voice->phase = PHASE_ATTACK;
    voice->level = 0;
    voice->levelTime = 0;
    voice->isNew = 1;
    DecodeBlock(voice);
}

/*
 * Moves the envelope on by one sample. A rate has 7 bits: the upper 5 halve the speed with
 * each step, the lower 2 divide the steps further.
 */
static void MoveEnvelope(Voice *voice)
{
    s32 falling = 1;
    s32 exponential = 1;
    s32 rate;
    s32 shift;
    s32 step;
    s32 time;

    switch (voice->phase) {
    case PHASE_ATTACK:
        rate = voice->adsr1 >> 8 & 0x7F;
        falling = 0;
        exponential = voice->adsr1 >> 15;
        break;
    case PHASE_DECAY:
        rate = (voice->adsr1 >> 4 & 0xF) << 2;
        break;
    case PHASE_SUSTAIN:
        rate = voice->adsr2 >> 6 & 0x7F;
        falling = voice->adsr2 >> 14 & 1;
        exponential = voice->adsr2 >> 15;
        break;
    case PHASE_RELEASE:
        rate = (voice->adsr2 & 0x1F) << 2;
        exponential = voice->adsr2 >> 5 & 1;
        break;
    default:
        return;
    }
    shift = rate >> 2;
    step = falling ? (rate & 3) - 8 : 7 - (rate & 3);
    if (shift < 11) {
        step *= 1 << (11 - shift);
    }
    time = 0x8000 >> (shift > 11 ? shift - 11 : 0);
    if (exponential) {
        if (falling) {
            step = step * voice->level >> 15;
        } else if (voice->level > 0x6000) {
            time >>= 2;
        }
    }
    if (time == 0 && rate != 0x7F) {
        time = 1;
    }
    voice->levelTime += time;
    if (voice->levelTime >= 0x8000) {
        voice->levelTime = 0;
        voice->level += step;
        if (voice->level < 0) {
            voice->level = 0;
        } else if (voice->level > 0x7FFF) {
            voice->level = 0x7FFF;
        }
    }
    if (voice->phase == PHASE_ATTACK && voice->level == 0x7FFF) {
        voice->phase = PHASE_DECAY;
    } else if (voice->phase == PHASE_DECAY && voice->level <= ((voice->adsr1 & 0xF) + 1) * 0x800) {
        voice->phase = PHASE_SUSTAIN;
    } else if (voice->phase == PHASE_RELEASE && voice->level == 0) {
        voice->phase = PHASE_OFF;
    }
}

/* The voice's next sample, before its volume. */
static s32 GetSample(Voice *voice)
{
    s32 between = voice->position >> 4 & 0xFF;
    const s16 *old = &voice->samples[voice->position >> 12];
    s32 sample = SCALE(old[0], g_weights[0xFF - between]) +
                 SCALE(old[1], g_weights[0x1FF - between]) +
                 SCALE(old[2], g_weights[0x100 + between]) + SCALE(old[3], g_weights[between]);

    sample = SCALE(sample, voice->level);
    MoveEnvelope(voice);
    voice->position += voice->pitch;
    if (voice->position >= BLOCK_SAMPLES * PITCH_ONE) {
        voice->position -= BLOCK_SAMPLES * PITCH_ONE;
        EnterNextBlock(voice);
    }
    return sample;
}

/*
 * Reverb. It runs at half the rate and keeps its echoes at the end of sound memory, in a ring that
 * moves on by one sample each time. Addresses and distances count in 8 bytes.
 */

#define REVERB_TYPES 10
#define REVERB_CLEAR 0x100 /* added to a type: clear its memory too */
#define REVERB_TYPE_CHANGES 1
#define REVERB_LEFT_CHANGES 2
#define REVERB_RIGHT_CHANGES 4

typedef struct {
    u16 allPass1, allPass2; /* distances */
    s16 iir;
    s16 comb[4];
    s16 wall;
    s16 allPassVolume1, allPassVolume2;
    u16 same[2]; /* pairs: left and right */
    u16 combFrom12[2][2];
    u16 sameFrom[2];
    u16 different[2];
    u16 combFrom34[2][2];
    u16 differentFrom[2];
    u16 allPassTo1[2];
    u16 allPassTo2[2];
    s16 in[2];
} ReverbSettings;

/* The library's settings for each type, which come with the game's data from the disc */
typedef struct {
    u32 mask;
    ReverbSettings settings;
} ReverbPreset;

extern ReverbPreset D_800CAA2C[REVERB_TYPES];
extern u32 D_800CA9FC[REVERB_TYPES]; /* where the memory of each type starts */

static ReverbSettings g_reverb;
static s32 g_reverbOn;
static s32 g_reverbVolume[2];
static u32 g_reverbStart; /* in bytes, as the next one */
static u32 g_reverbAt;

/* The low-pass filter between the two rates. Every other weight is 0, apart from the middle. */
#define FILTER_SIZE 39
#define FILTER_MIDDLE 0x4000
static const s16 g_filter[(FILTER_SIZE + 1) / 4] = {-1,  2,    -10,  35,    -103,
                                                    266, -616, 1332, -2960, 10246};

/* The last sound in and out of the reverb. Each is written twice, so that they can be read in a
 * row. */
static s16 g_reverbIn[2][2 * FILTER_SIZE];
static s16 g_reverbOut[2][2 * FILTER_SIZE];
static s32 g_filterAt;
static s32 g_reverbHalf;

static s32 Filter(const s16 *samples)
{
    s32 sum = samples[FILTER_SIZE / 2] * FILTER_MIDDLE;
    s32 i;

    for (i = 0; i < (FILTER_SIZE + 1) / 4; i++) {
        sum += g_filter[i] * (samples[i * 2] + samples[FILTER_SIZE - 1 - i * 2]);
    }
    return sum >> 15;
}

static s16 *GetReverbMemory(s32 distance, s32 samples)
{
    s32 size = SOUND_MEMORY_SIZE - g_reverbStart;
    s32 at = g_reverbAt - g_reverbStart + distance * 8 + samples * 2;

    at %= size;
    if (at < 0) {
        at += size;
    }
    return (s16 *)&g_soundMemory[g_reverbStart + at];
}

/* Sends sound along a wall: keeps some of what was there a sample ago, and of an echo. */
static void Reflect(s32 in, s32 to, s32 from)
{
    s32 last = *GetReverbMemory(to, -1);
    s32 sample = in + SCALE(*GetReverbMemory(from, 0), g_reverb.wall);

    sample = CLAMP16(sample) - last;
    sample = SCALE(CLAMP16(sample), g_reverb.iir) + last;
    *GetReverbMemory(to, 0) = CLAMP16(sample);
}

static s32 PassAll(s32 sample, s32 to, s32 distance, s32 volume)
{
    s32 old = *GetReverbMemory(to - distance, 0);

    sample -= SCALE(old, volume);
    sample = CLAMP16(sample);
    *GetReverbMemory(to, 0) = sample;
    sample = SCALE(sample, volume) + old;
    return CLAMP16(sample);
}

static void MoveReverb(const s32 in[2], s32 out[2])
{
    s32 side;

    for (side = 0; side < 2; side++) {
        s32 sample = SCALE(in[side], g_reverb.in[side]);

        Reflect(sample, g_reverb.same[side], g_reverb.sameFrom[side]);
        Reflect(sample, g_reverb.different[side], g_reverb.differentFrom[!side]);
    }
    for (side = 0; side < 2; side++) {
        s32 sample = SCALE(*GetReverbMemory(g_reverb.combFrom12[0][side], 0), g_reverb.comb[0]) +
                     SCALE(*GetReverbMemory(g_reverb.combFrom12[1][side], 0), g_reverb.comb[1]) +
                     SCALE(*GetReverbMemory(g_reverb.combFrom34[0][side], 0), g_reverb.comb[2]) +
                     SCALE(*GetReverbMemory(g_reverb.combFrom34[1][side], 0), g_reverb.comb[3]);

        sample = CLAMP16(sample);
        sample = PassAll(sample, g_reverb.allPassTo1[side], g_reverb.allPass1,
                         g_reverb.allPassVolume1);
        out[side] = PassAll(sample, g_reverb.allPassTo2[side], g_reverb.allPass2,
                            g_reverb.allPassVolume2);
    }
    g_reverbAt += 2;
    if (g_reverbAt >= SOUND_MEMORY_SIZE) {
        g_reverbAt = g_reverbStart;
    }
}

/* Takes a pair of samples and gives the reverb's own. */
static void AddReverb(const s32 in[2], s32 out[2])
{
    s32 wet[2] = {0, 0};
    s32 side;

    for (side = 0; side < 2; side++) {
        s32 sample = CLAMP16(in[side]);

        g_reverbIn[side][g_filterAt] = g_reverbIn[side][g_filterAt + FILTER_SIZE] = sample;
    }
    if (g_reverbHalf) {
        s32 half[2];

        for (side = 0; side < 2; side++) {
            half[side] = Filter(&g_reverbIn[side][g_filterAt + 1]);
        }
        MoveReverb(half, wet);
    }
    g_reverbHalf = !g_reverbHalf;
    for (side = 0; side < 2; side++) {
        s32 sample;

        g_reverbOut[side][g_filterAt] = g_reverbOut[side][g_filterAt + FILTER_SIZE] = wet[side];
        sample = Filter(&g_reverbOut[side][g_filterAt + 1]) * 2; /* every other one was 0 */
        out[side] = SCALE(CLAMP16(sample), g_reverbVolume[side]);
    }
    g_filterAt = (g_filterAt + 1) % FILTER_SIZE;
}

/* Sound for the host */

#define MIX_MOST 1024
/* Pairs of samples that wait: long enough for a slow frame */
#define TARGET_QUEUE (HOST_SOUND_RATE / 20)
#define SECOND 1000000
/* The time of a picture in samples, as a fraction: 59.94 a second */
#define BLANK_SAMPLES (HOST_SOUND_RATE * 1001)
#define BLANK_DIVISOR 60000

static s32 g_untilBlank; /* in 1/BLANK_DIVISOR samples */

static void Mix(s16 *out, s32 count)
{
    s16 disc[MIX_MOST * 2];
    s32 i;

    memset(disc, 0, count * 2 * sizeof(s16));
    Xa_Mix(disc, count);
    for (i = 0; i < count; i++) {
        s32 dry[2] = {disc[i * 2], disc[i * 2 + 1]};
        s32 wet[2] = {0, 0};
        s32 side;
        s32 n;

        g_untilBlank -= BLANK_DIVISOR;
        if (g_untilBlank <= 0) {
            g_untilBlank += BLANK_SAMPLES;
            Sequencer_Tick();
        }
        for (n = 0; n < VOICES; n++) {
            Voice *voice = &g_voices[n];
            s32 sample;
            s32 left;
            s32 right;

            voice->isNew = 0;
            if (voice->phase == PHASE_OFF) {
                continue;
            }
            sample = GetSample(voice);
            left = SCALE(sample, voice->left);
            right = SCALE(sample, voice->right);
            dry[0] += left;
            dry[1] += right;
            if (g_reverbVoices >> n & 1) {
                wet[0] += left;
                wet[1] += right;
            }
        }
        if (g_reverbOn) {
            s32 echo[2];

            AddReverb(wet, echo);
            dry[0] += echo[0];
            dry[1] += echo[1];
        }
        for (side = 0; side < 2; side++) {
            out[i * 2 + side] = CLAMP16(dry[side]);
        }
    }
}

/* For --write-sound: a .wav file whose header is always right, however the program ends. */
static void WriteSound(const s16 *samples, s32 count)
{
    static FILE *file;
    static u32 size;
    u32 rate = HOST_SOUND_RATE;
    u32 header[11] = {0x46464952, 0,        0x45564157, 0x20746D66, 16,
                      0x20001,    rate,     rate * 4,   0x100004,   0x61746164};

    if (file == NULL && (file = fopen(g_options.writeSound, "wb")) == NULL) {
        Port_Fail("Can't write %s.", g_options.writeSound);
    }
    size += count * 4;
    header[1] = size + 36;
    header[10] = size;
    fseek(file, 0, SEEK_SET);
    fwrite(header, sizeof(header), 1, file);
    fseek(file, 0, SEEK_END);
    fwrite(samples, 4, count, file);
}

void Mixer_Update(void)
{
    static u64 lastTime;
    static u64 credit; /* time without sound yet, in 1/SECOND samples */
    s16 samples[MIX_MOST * 2];
    u64 now = Port_GetTime();
    s32 count;

    credit += (now - lastTime) * HOST_SOUND_RATE;
    lastTime = now;
    if (!g_options.headless) {
        /* The queue decides, because the sound card's clock is not quite the system's. The time
         * that has passed, and a bit more, is only the limit for a computer without sound. */
        credit += credit / 64;
        if (credit > (u64)TARGET_QUEUE * 2 * SECOND) {
            credit = (u64)TARGET_QUEUE * 2 * SECOND;
        }
    }
    while ((count = credit / SECOND) > 0) {
        if (!g_options.headless && count > TARGET_QUEUE - Host_GetQueuedSound()) {
            count = TARGET_QUEUE - Host_GetQueuedSound();
        }
        if (count <= 0) {
            break;
        }
        if (count > MIX_MOST) {
            count = MIX_MOST;
        }
        Mix(samples, count);
        Host_QueueSound(samples, count);
        if (g_options.writeSound != NULL) {
            WriteSound(samples, count);
        }
        credit -= (u64)count * SECOND;
    }
}

void Mixer_Reset(void)
{
    MakeWeights();
    memset(g_voices, 0, sizeof(g_voices));
    memset(g_soundMemory, 0, sizeof(g_soundMemory));
    memset(&g_reverb, 0, sizeof(g_reverb));
    g_heldVoices = 0;
    g_reverbVoices = 0;
    g_reverbOn = 0;
    g_reverbVolume[0] = g_reverbVolume[1] = 0;
    g_transferAddress = SPU_ADDRESS_FIRST;
    g_untilBlank = BLANK_SAMPLES;
}

s32 Mixer_GetEnvelope(s32 voice)
{
    /* On the console, a voice that was just started has sound before anyone can ask. */
    return g_voices[voice].isNew ? 1 : g_voices[voice].level;
}

void Mixer_SetReverbVoices(u32 voices)
{
    g_reverbVoices = voices;
}

/* libspu */

/* SpuInit calls it with 0, which clears everything. */
void _SpuInit(s32 hot)
{
    if (!hot) {
        Mixer_Reset();
    }
}

void SpuQuit(void)
{
}

u32 SpuWrite(u8 *addr, u32 size)
{
    u32 space = SOUND_MEMORY_SIZE - g_transferAddress;

    if (size > SPU_TRANSFER_MOST) {
        size = SPU_TRANSFER_MOST;
    }
    memcpy(&g_soundMemory[g_transferAddress], addr, size < space ? size : space);
    return size;
}

u32 SpuSetTransferStartAddr(u32 addr)
{
    if (addr < SPU_ADDRESS_FIRST || addr > SPU_ADDRESS_LAST) {
        return 0;
    }
    g_transferAddress = (addr + 7) & ~7;
    return g_transferAddress;
}

/* Uploads are done at once. */
s32 SpuIsTransferCompleted(s32 flag)
{
    Port_Update();
    return 1;
}

s32 SpuSetTransferMode(s32 mode)
{
    return mode;
}

void SpuSetKey(s32 on_off, u32 voice_bit)
{
    s32 i;

    for (i = 0; i < VOICES; i++) {
        if (!(voice_bit >> i & 1)) {
            continue;
        }
        if (on_off) {
            StartVoice(&g_voices[i]);
            g_heldVoices |= 1 << i;
        } else {
            if (g_voices[i].phase != PHASE_OFF) {
                g_voices[i].phase = PHASE_RELEASE;
            }
            g_heldVoices &= ~(1 << i);
        }
    }
}

/* Tells about the first of the voices. */
s32 SpuGetKeyStatus(u32 voice_bit)
{
    s32 i;

    for (i = 0; i < VOICES; i++) {
        if (voice_bit >> i & 1) {
            s32 sounds = Mixer_GetEnvelope(i) != 0;

            if (g_heldVoices >> i & 1) {
                return sounds ? SPU_ON : SPU_ON_ENV_OFF;
            }
            return sounds ? SPU_OFF_ENV_ON : SPU_OFF;
        }
    }
    return -1;
}

/* What SpuVoiceAttr.mask names. The game sets nothing else. */
#define VOICE_LEFT 0x1
#define VOICE_RIGHT 0x2
#define VOICE_PITCH 0x10
#define VOICE_START 0x80
#define VOICE_ATTACK_MODE 0x100
#define VOICE_SUSTAIN_MODE 0x200
#define VOICE_RELEASE_MODE 0x400
#define VOICE_ATTACK 0x800
#define VOICE_DECAY 0x1000
#define VOICE_SUSTAIN 0x2000
#define VOICE_RELEASE 0x4000
#define VOICE_SUSTAIN_LEVEL 0x8000
#define VOICE_ADSR1 0x20000
#define VOICE_ADSR2 0x40000

/* Modes of the envelope */
#define LINEAR_DOWN 3
#define EXPONENTIAL_UP 5
#define EXPONENTIAL_DOWN 7

#define SET_BITS(to, shift, bits, value) \
    ((to) = ((to) & ~((bits) << (shift))) | ((value) & (bits)) << (shift))

void SpuSetVoiceAttr(SpuVoiceAttr *attr)
{
    u32 mask = attr->mask;
    s32 i;

    for (i = 0; i < VOICES; i++) {
        Voice *voice = &g_voices[i];

        if (!(attr->voice >> i & 1)) {
            continue;
        }
        /* The register holds half the volume, with a sign. */
        if (mask & VOICE_LEFT) {
            voice->left = (s16)(attr->volume.left << 1);
        }
        if (mask & VOICE_RIGHT) {
            voice->right = (s16)(attr->volume.right << 1);
        }
        if (mask & VOICE_PITCH) {
            voice->pitch = attr->pitch < PITCH_MOST ? attr->pitch : PITCH_MOST;
        }
        if (mask & VOICE_START) {
            voice->start = (attr->addr + 7) & (SOUND_MEMORY_SIZE - 8);
        }
        if (mask & VOICE_ADSR1) {
            voice->adsr1 = attr->adsr1;
        }
        if (mask & VOICE_ADSR2) {
            voice->adsr2 = attr->adsr2;
        }
        if (mask & VOICE_ATTACK_MODE) {
            SET_BITS(voice->adsr1, 15, 1, attr->a_mode == EXPONENTIAL_UP);
        }
        if (mask & VOICE_ATTACK) {
            SET_BITS(voice->adsr1, 8, 0x7F, attr->ar);
        }
        if (mask & VOICE_DECAY) {
            SET_BITS(voice->adsr1, 4, 0xF, attr->dr);
        }
        if (mask & VOICE_SUSTAIN_LEVEL) {
            SET_BITS(voice->adsr1, 0, 0xF, attr->sl);
        }
        if (mask & VOICE_SUSTAIN_MODE) {
            SET_BITS(voice->adsr2, 14, 3,
                     (attr->s_mode == EXPONENTIAL_UP || attr->s_mode == EXPONENTIAL_DOWN) << 1 |
                         (attr->s_mode == LINEAR_DOWN || attr->s_mode == EXPONENTIAL_DOWN));
        }
        if (mask & VOICE_SUSTAIN) {
            SET_BITS(voice->adsr2, 6, 0x7F, attr->sr);
        }
        if (mask & VOICE_RELEASE_MODE) {
            SET_BITS(voice->adsr2, 5, 1, attr->r_mode == EXPONENTIAL_DOWN);
        }
        if (mask & VOICE_RELEASE) {
            SET_BITS(voice->adsr2, 0, 0x1F, attr->rr);
        }
    }
}

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr)
{
    SpuSetVoiceAttr(attr);
    SpuSetKey(1, attr->voice);
}

/* A new type starts without volume. */
s32 SpuSetReverbModeParam(SpuReverbAttr *attr)
{
    u32 mask = attr->mask != 0 ? attr->mask : (u32)-1;

    if (mask & REVERB_TYPE_CHANGES) {
        s32 type = attr->mode & ~REVERB_CLEAR;

        if (type < 0 || type >= REVERB_TYPES) {
            return -1;
        }
        g_reverb = D_800CAA2C[type].settings;
        g_reverbStart = g_reverbAt = D_800CA9FC[type] * 8;
        g_reverbVolume[0] = g_reverbVolume[1] = 0;
        if (attr->mode & REVERB_CLEAR) {
            SpuClearReverbWorkArea(type);
        }
        return 0;
    }
    if (mask & REVERB_LEFT_CHANGES) {
        g_reverbVolume[0] = attr->depth.left;
    }
    if (mask & REVERB_RIGHT_CHANGES) {
        g_reverbVolume[1] = attr->depth.right;
    }
    return 0;
}

s32 SpuClearReverbWorkArea(s32 type)
{
    u32 start;

    if (type < 0 || type >= REVERB_TYPES) {
        return -1;
    }
    start = D_800CA9FC[type] * 8;
    memset(&g_soundMemory[start], 0, SOUND_MEMORY_SIZE - start);
    return 0;
}

void SsUtReverbOff(void)
{
    g_reverbOn = 0;
}

void SsUtReverbOn(void)
{
    g_reverbOn = 1;
}
